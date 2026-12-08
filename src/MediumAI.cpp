#include "MediumAI.hpp"
#include <climits>

namespace {
    // ----- Bornes decisives (gain / perte de partie) -----
    constexpr int W_WIN_GAME          = +100000;
    constexpr int W_LOSE_GAME         = -100000;

    // ----- Bonus tactiques principaux -----
    constexpr int W_WIN_LOCAL         =     +30; // B1
    constexpr int W_BLOCK_LOCAL       =     +25; // B2
    constexpr int W_CREATE_MACRO_TWO  =     +15; // B3
    constexpr int W_BREAK_MACRO_TWO   =     +20; // B4

    // ----- Penalites d'envoi a l'adversaire -----
    constexpr int W_FREE_MOVE_PEN     =     -30; // P1
    constexpr int W_OPP_CAN_WIN_PEN   =     -25; // P2
    constexpr int W_ME_CAN_WIN_BONUS  =      +5; // B5

    // ----- Heuristiques de position et de menace mini -----
    constexpr int W_LOCAL_CENTER      =      +5; // B6
    constexpr int W_LOCAL_CORNER      =      +2; // B7
    constexpr int W_CREATE_TWO        =      +3; // B8
    constexpr int W_BREAK_OPP_TWO     =      +2; // B9

    /**
     * Valeur macro pre-calculee de chaque mini-grille (idx 0..8).
     * Egal au nombre d'alignements macro auxquels elle appartient :
     *    coin (0,2,6,8) -> 3, bord (1,3,5,7) -> 2, centre (4) -> 4.
     */
    constexpr int MACRO_VALUE[9] = {
        3, 2, 3,
        2, 4, 2,
        3, 2, 3
    };
}

// ============================================================
// Constructeur
// ============================================================
MediumAI::MediumAI(unsigned int seed)
    : rng_(seed)
{}

int MediumAI::macroValue(int gridIdx) {
    return MACRO_VALUE[gridIdx];
}

// ============================================================
// Detection : OPP a-t-il un coup qui gagne la GRANDE grille ?
// ============================================================
bool MediumAI::oppCanWinGameNext(const Board& sim) const {
    const int forced = sim.getForcedGrid();

    auto winsGameInGrid = [&](int g) {
        if (sim.getLocalStatus(g) != GridStatus::ONGOING) return false;
        if (!sim.canWinInGrid(g, Cell::OPP))             return false;
        return sim.wouldCompleteMacroAlign(g, Cell::OPP);
    };

    if (forced != -1) {
        // OPP est contraint dans la mini-grille 'forced'.
        return winsGameInGrid(forced);
    }
    // Coup libre : OPP choisit la pire mini-grille pour nous.
    for (int g = 0; g < 9; ++g) {
        if (winsGameInGrid(g)) return true;
    }
    return false;
}

// ============================================================
// Score additif d'un coup
// ============================================================
int MediumAI::scoreMove(const Board& board, const GameMove& move) const {
    // Simulation : on travaille sur une copie pour pouvoir lire l'etat
    // post-coup (forcedGrid, localStatus, alignements macro...).
    Board sim = board;
    sim.applyMove(move, Cell::ME);

    // ---------- Bornes decisives ----------
    // Notre coup gagne la grande grille -> on le joue, point.
    if (sim.getGlobalStatus() == GridStatus::WON_ME) return W_WIN_GAME;

    // Notre coup permet a OPP de gagner la grande grille au prochain tour
    // (soit dans la grille forcee, soit n'importe ou en cas de coup libre).
    if (oppCanWinGameNext(sim)) return W_LOSE_GAME;

    int score = 0;
    const int gridIdx  = Board::gridIndexOf(move);
    const int localPos = Board::cellIndexOf(move);

    // ---------- B1 : gain d'une mini-grille ----------
    const bool weWin = board.isLocalWinningMove(move, Cell::ME);
    if (weWin) {
        score += W_WIN_LOCAL;
        // B3 : ce gain cree-t-il un alignement macro de 2 pour nous ?
        const int macroBefore = board.countMacroOpenTwos(Cell::ME);
        const int macroAfter  = sim.countMacroOpenTwos(Cell::ME);
        if (macroAfter > macroBefore) {
            score += W_CREATE_MACRO_TWO * (macroAfter - macroBefore);
        }
    }

    // ---------- B2 : blocage d'un gain OPP ----------
    // On joue sur une case qui aurait gagne la mini-grille pour OPP.
    if (board.isLocalWinningMove(move, Cell::OPP)) {
        score += W_BLOCK_LOCAL;
        // B4 : ce blocage casse-t-il un alignement macro de 2 que OPP
        //      aurait obtenu en gagnant cette mini-grille ?
        Board oppSim = board;
        oppSim.applyMove(move, Cell::OPP); // hypothese : OPP joue ici
        const int oppMacroBefore = board.countMacroOpenTwos(Cell::OPP);
        const int oppMacroAfter  = oppSim.countMacroOpenTwos(Cell::OPP);
        if (oppMacroAfter > oppMacroBefore) {
            score += W_BREAK_MACRO_TWO * (oppMacroAfter - oppMacroBefore);
        }
    }

    // ---------- P1 / P2 / B5 : situation envoyee a OPP ----------
    const int forced = sim.getForcedGrid();
    if (forced == -1) {
        // OPP gagne un coup libre (mini-grille cible terminee).
        score += W_FREE_MOVE_PEN;
    } else {
        if (sim.canWinInGrid(forced, Cell::OPP)) score += W_OPP_CAN_WIN_PEN;
        if (sim.canWinInGrid(forced, Cell::ME))  score += W_ME_CAN_WIN_BONUS;
    }

    // ---------- B6 / B7 : valeur positionnelle locale ----------
    if (localPos == 4) {
        score += W_LOCAL_CENTER;
    } else if (localPos == 0 || localPos == 2 || localPos == 6 || localPos == 8) {
        score += W_LOCAL_CORNER;
    }

    // ---------- M : valeur macro de la mini-grille jouee ----------
    score += macroValue(gridIdx);

    // ---------- B8 / B9 : creation / cassage de menace mini ----------
    const int meTwoBefore  = board.countOpenTwos(gridIdx, Cell::ME);
    const int meTwoAfter   = sim.countOpenTwos(gridIdx, Cell::ME);
    if (meTwoAfter > meTwoBefore) {
        score += W_CREATE_TWO * (meTwoAfter - meTwoBefore);
    }

    const int oppTwoBefore = board.countOpenTwos(gridIdx, Cell::OPP);
    const int oppTwoAfter  = sim.countOpenTwos(gridIdx, Cell::OPP);
    if (oppTwoBefore > oppTwoAfter) {
        score += W_BREAK_OPP_TWO * (oppTwoBefore - oppTwoAfter);
    }

    return score;
}

// ============================================================
// Decision principale : pure maximisation du score
// ============================================================
GameMove MediumAI::chooseMove(const Board& board) {
    const std::vector<GameMove> moves = board.getLegalMoves();
    if (moves.empty()) return GameMove{0, 0};

    int bestScore = INT_MIN;
    std::vector<GameMove> bestMoves;
    bestMoves.reserve(moves.size());

    for (const auto& m : moves) {
        const int s = scoreMove(board, m);
        if (s > bestScore) {
            bestScore = s;
            bestMoves.clear();
            bestMoves.push_back(m);
        } else if (s == bestScore) {
            bestMoves.push_back(m);
        }
    }

    if (bestMoves.size() == 1) return bestMoves.front();

    // Tirage aleatoire parmi les ex-aequo : evite tout biais de parcours
    // et empeche notre IA d'etre predictible.
    std::uniform_int_distribution<std::size_t> dist(0, bestMoves.size() - 1);
    return bestMoves[dist(rng_)];
}
