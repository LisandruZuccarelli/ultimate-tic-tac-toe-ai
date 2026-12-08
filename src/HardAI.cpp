#include "HardAI.hpp"
#include <algorithm>
#include <climits>

namespace {
    constexpr int SCORE_WIN  =  1'000'000;
    constexpr int SCORE_LOSE = -1'000'000;

    // Nombre d'alignements macro auxquels appartient chaque mini-grille
    constexpr int MACRO_VAL[9] = { 3,2,3, 2,4,2, 3,2,3 };
}

// ============================================================
// Constructeur
// ============================================================
HardAI::HardAI(unsigned int /*seed*/, int budgetFirstMs, int budgetMs)
    : budgetFirstMs_(budgetFirstMs)
    , budgetMs_(budgetMs)
{}

// ============================================================
// Point d'entree public
// ============================================================
GameMove HardAI::chooseMove(const Board& board) {
    // On accorde plus de temps au premier coup (plateau vide = plus de choix)
    int mePieces = 0;
    for (int r = 0; r < 9; ++r)
        for (int c = 0; c < 9; ++c)
            if (board.getCell(r, c) == Cell::ME) ++mePieces;

    const int budget = (mePieces == 0) ? budgetFirstMs_ : budgetMs_;
    const TimePt deadline = Clock::now() + std::chrono::milliseconds(budget);
    return findBestMove(board, deadline);
}

// ============================================================
// Iterative Deepening
// On augmente la profondeur 1, 2, 3, ... jusqu'a l'expiration du temps.
// On garde le meilleur coup de la derniere iteration COMPLETE.
// ============================================================
GameMove HardAI::findBestMove(const Board& board, TimePt deadline) {
    const std::vector<GameMove> moves = board.getLegalMoves();
    if (moves.empty()) return GameMove{0, 0};
    if (moves.size() == 1) return moves.front();

    // Coup gagnant immediat : pas besoin de chercher
    for (const auto& m : moves) {
        Board child = board;
        child.applyMove(m, Cell::ME);
        if (child.getGlobalStatus() == GridStatus::WON_ME) return m;
    }

    // Tri initial des coups
    std::vector<ScoredMove> scored;
    scored.reserve(moves.size());
    for (const auto& m : moves)
        scored.push_back({orderingScore(board, m, Cell::ME), m});
    std::sort(scored.begin(), scored.end(),
              [](const ScoredMove& a, const ScoredMove& b) { return a.first > b.first; });

    GameMove bestMove = scored.front().second;

    for (int depth = 1; !timeExceeded(deadline); ++depth) {
        bool timeUp = false;
        int  bestScore = SCORE_LOSE - 1;
        GameMove bestAtDepth = bestMove;

        // Le meilleur coup de l'iteration precedente passe en tete
        for (auto& [s, m] : scored)
            s = (m.row == bestMove.row && m.col == bestMove.col)
                ? 2'000'000
                : orderingScore(board, m, Cell::ME);
        std::sort(scored.begin(), scored.end(),
                  [](const ScoredMove& a, const ScoredMove& b) { return a.first > b.first; });

        int alpha = SCORE_LOSE - 1;
        int beta  = SCORE_WIN  + 1;

        for (auto& [s, move] : scored) {
            Board child = board;
            child.applyMove(move, Cell::ME);
            const int val = alphaBeta(child, depth - 1, alpha, beta, false, deadline, timeUp);
            if (timeUp) break;

            if (val > bestScore) {
                bestScore   = val;
                bestAtDepth = move;
            }
            if (val > alpha) alpha = val;
        }

        if (!timeUp) {
            bestMove = bestAtDepth;
            if (bestScore >= SCORE_WIN) break; // victoire garantie trouvee
        } else {
            break; // iteration incomplete : on garde le meilleur coup precedent
        }
    }

    return bestMove;
}

// ============================================================
// Minimax avec Alpha-Beta
//
// alpha : meilleur score que ME peut garantir (on maximise)
// beta  : meilleur score que OPP peut garantir (on minimise)
// Une branche est coupee des que alpha >= beta (inutile d'explorer).
// ============================================================
int HardAI::alphaBeta(Board& board, int depth, int alpha, int beta,
                      bool maximizing, TimePt deadline, bool& timeUp)
{
    if (timeExceeded(deadline)) { timeUp = true; return 0; }
    if (board.isFinished() || depth == 0) return evaluate(board, !maximizing);

    const std::vector<GameMove> moves = board.getLegalMoves();
    const Cell player = maximizing ? Cell::ME : Cell::OPP;

    // Tri des coups pour ameliorer l'elagage
    std::vector<ScoredMove> scored;
    scored.reserve(moves.size());
    for (const auto& m : moves)
        scored.push_back({orderingScore(board, m, player), m});
    std::sort(scored.begin(), scored.end(),
              [](const ScoredMove& a, const ScoredMove& b) { return a.first > b.first; });

    if (maximizing) {
        int val = SCORE_LOSE - 1;
        for (auto& [s, move] : scored) {
            Board child = board;
            child.applyMove(move, Cell::ME);
            val = std::max(val, alphaBeta(child, depth - 1, alpha, beta, false, deadline, timeUp));
            if (timeUp) return 0;
            alpha = std::max(alpha, val);
            if (alpha >= beta) break; // coupure beta : OPP n'ira pas dans cette branche
        }
        return val;
    } else {
        int val = SCORE_WIN + 1;
        for (auto& [s, move] : scored) {
            Board child = board;
            child.applyMove(move, Cell::OPP);
            val = std::min(val, alphaBeta(child, depth - 1, alpha, beta, true, deadline, timeUp));
            if (timeUp) return 0;
            beta = std::min(beta, val);
            if (alpha >= beta) break; // coupure alpha : ME n'ira pas dans cette branche
        }
        return val;
    }
}

// ============================================================
// OPP a-t-il un coup qui gagne la grande grille immediatement ?
// ============================================================
bool HardAI::oppCanWinGameNext(const Board& board) const {
    const int forced = board.getForcedGrid();
    auto winsGame = [&](int g) {
        if (board.getLocalStatus(g) != GridStatus::ONGOING) return false;
        if (!board.canWinInGrid(g, Cell::OPP))              return false;
        return board.wouldCompleteMacroAlign(g, Cell::OPP);
    };
    if (forced != -1) return winsGame(forced);
    for (int g = 0; g < 9; ++g)
        if (winsGame(g)) return true;
    return false;
}

// ============================================================
// Evaluation statique de la position (positif = avantage ME)
// oppToMove : qui va jouer depuis cette position ?
// ============================================================
int HardAI::evaluate(const Board& board, bool oppToMove) const {
    const GridStatus gs = board.getGlobalStatus();
    if (gs == GridStatus::WON_ME)  return SCORE_WIN;
    if (gs == GridStatus::WON_OPP) return SCORE_LOSE;
    if (gs == GridStatus::DRAW)    return 0;

    int score = 0;

    // Mini-grilles gagnees : valeur proportionnelle au nombre d'alignements macro
    for (int g = 0; g < 9; ++g) {
        const GridStatus ls = board.getLocalStatus(g);
        if      (ls == GridStatus::WON_ME)  score += MACRO_VAL[g] * 10;
        else if (ls == GridStatus::WON_OPP) score -= MACRO_VAL[g] * 10;
    }

    // Alignements macro ouverts (2 mini-grilles gagnees + 1 libre)
    const int macroMe  = board.countMacroOpenTwos(Cell::ME);
    const int macroOpp = board.countMacroOpenTwos(Cell::OPP);
    score += macroMe  * 15;
    score -= macroOpp * 15;

    // Fork macro : deux menaces simultanees = tres difficile a contrer
    if (macroMe  >= 2) score += 40;
    if (macroOpp >= 2) score -= 40;

    // Menaces et forks locaux dans chaque mini-grille en cours
    for (int g = 0; g < 9; ++g) {
        if (board.getLocalStatus(g) != GridStatus::ONGOING) continue;
        const int meT  = board.countOpenTwos(g, Cell::ME);
        const int oppT = board.countOpenTwos(g, Cell::OPP);
        score += meT  * 3;
        score -= oppT * 3;
        if (meT  >= 2) score += 20; // fork local
        if (oppT >= 2) score -= 20;
    }

    // Penalite critique : OPP peut gagner la partie au prochain coup
    if (oppToMove && oppCanWinGameNext(board)) score -= 80000;

    // Qualite de la grille forcee pour le joueur qui va jouer
    const int forced = board.getForcedGrid();
    if (forced != -1 && board.getLocalStatus(forced) == GridStatus::ONGOING) {
        if (oppToMove) {
            if (board.canWinInGrid(forced, Cell::OPP)) score -= 12;
            if (board.canWinInGrid(forced, Cell::ME))  score +=  6;
        } else {
            if (board.canWinInGrid(forced, Cell::ME))  score += 12;
            if (board.canWinInGrid(forced, Cell::OPP)) score -=  6;
        }
    } else if (forced == -1) {
        // Coup libre : avantage pour le joueur qui va jouer
        score += oppToMove ? -10 : +10;
    }

    return score;
}

// ============================================================
// Score d'ordering : estime la qualite d'un coup AVANT de l'explorer
// Ordre : victoire de partie > gain local + aligne macro > blocage > positif
// ============================================================
int HardAI::orderingScore(const Board& board, const GameMove& move, Cell player) const {
    Board sim = board;
    sim.applyMove(move, player);

    const GridStatus target = (player == Cell::ME) ? GridStatus::WON_ME : GridStatus::WON_OPP;
    if (sim.getGlobalStatus() == target) return 2'000'000;

    int score = 0;
    const int gridIdx  = Board::gridIndexOf(move);
    const int localPos = Board::cellIndexOf(move);

    if (board.isLocalWinningMove(move, player)) {
        score += 60;
        if (board.wouldCompleteMacroAlign(gridIdx, player)) score += 900;
    }
    if (board.isLocalWinningMove(move, opponent(player))) score += 45;

    const int forced = sim.getForcedGrid();
    if (forced == -1)                                         score -= 20;
    else {
        if (sim.canWinInGrid(forced, opponent(player))) score -= 15;
        if (sim.canWinInGrid(forced, player))           score +=  5;
    }

    if      (localPos == 4)                                        score += 5;
    else if (localPos==0||localPos==2||localPos==6||localPos==8)   score += 2;

    score += MACRO_VAL[gridIdx];
    return score;
}

// ============================================================
bool HardAI::timeExceeded(TimePt deadline) {
    return Clock::now() >= deadline;
}
