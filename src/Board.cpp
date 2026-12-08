#include "Board.hpp"
#include <random>

namespace {
    constexpr int LINES[8][3] = {
        {0,1,2}, {3,4,5}, {6,7,8},
        {0,3,6}, {1,4,7}, {2,5,8},
        {0,4,8}, {2,4,6}
    };

    // Tables Zobrist : PIECES[row][col][0=ME/1=OPP], FORCED[0..8 = grille, 9 = libre]
    static uint64_t ZOBRIST_PIECES[9][9][2];
    static uint64_t ZOBRIST_FORCED[10];

    static void initZobrist() {
        static bool done = false;
        if (done) return;
        done = true;
        std::mt19937_64 rng(0x123456789ABCDEFULL);
        for (int r = 0; r < 9; ++r)
            for (int c = 0; c < 9; ++c) {
                ZOBRIST_PIECES[r][c][0] = rng();
                ZOBRIST_PIECES[r][c][1] = rng();
            }
        for (int i = 0; i < 10; ++i)
            ZOBRIST_FORCED[i] = rng();
    }
}

// ============================================================
// Constructeur
// ============================================================
Board::Board()
    : forcedGrid_(-1), hash_(0)
{
    initZobrist();
    for (auto& row : cells_) row.fill(Cell::EMPTY);
    localStatus_.fill(GridStatus::ONGOING);
    hash_ ^= ZOBRIST_FORCED[9]; // forcedGrid_ = -1 -> index 9
}

// ============================================================
// Helpers statiques d'indexation
// ============================================================
int Board::gridIndexOf(const GameMove& m) {
    return 3 * (m.row / 3) + (m.col / 3);
}

int Board::cellIndexOf(const GameMove& m) {
    return 3 * (m.row % 3) + (m.col % 3);
}

// ============================================================
// Lecture simple
// ============================================================
Cell Board::getCell(int row, int col) const        { return cells_[row][col]; }
GridStatus Board::getLocalStatus(int gridIdx) const { return localStatus_[gridIdx]; }
int Board::getForcedGrid() const                    { return forcedGrid_; }
uint64_t Board::getHash() const                     { return hash_; }

// ============================================================
// Application d'un coup
// ============================================================
void Board::applyMove(const GameMove& move, Cell player) {
    // Zobrist : XOR out l'ancienne grille forcee
    hash_ ^= ZOBRIST_FORCED[(forcedGrid_ == -1) ? 9 : forcedGrid_];

    // Placement de la piece
    cells_[move.row][move.col] = player;
    hash_ ^= ZOBRIST_PIECES[move.row][move.col][(player == Cell::ME) ? 0 : 1];

    const int playedGrid = gridIndexOf(move);
    recomputeLocalStatus(playedGrid);

    const int nextGrid = cellIndexOf(move);
    if (localStatus_[nextGrid] == GridStatus::ONGOING) {
        forcedGrid_ = nextGrid;
    } else {
        forcedGrid_ = -1;
    }

    // Zobrist : XOR in la nouvelle grille forcee
    hash_ ^= ZOBRIST_FORCED[(forcedGrid_ == -1) ? 9 : forcedGrid_];
}

// ============================================================
// Detection d'alignement local pour un joueur donne
// ============================================================
bool Board::checkLocalWin(int gridIdx, Cell player) const {
    const int baseR = (gridIdx / 3) * 3;
    const int baseC = (gridIdx % 3) * 3;
    for (auto& line : LINES) {
        bool ok = true;
        for (int idx : line) {
            const int r = baseR + idx / 3;
            const int c = baseC + idx % 3;
            if (cells_[r][c] != player) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

// ============================================================
// Recalcul du statut d'une mini-grille
// ============================================================
void Board::recomputeLocalStatus(int gridIdx) {
    if (checkLocalWin(gridIdx, Cell::ME))  { localStatus_[gridIdx] = GridStatus::WON_ME;  return; }
    if (checkLocalWin(gridIdx, Cell::OPP)) { localStatus_[gridIdx] = GridStatus::WON_OPP; return; }

    // Pas de gagnant : la grille est ONGOING s'il reste une case vide,
    // sinon DRAW.
    const int baseR = (gridIdx / 3) * 3;
    const int baseC = (gridIdx % 3) * 3;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (cells_[baseR + r][baseC + c] == Cell::EMPTY) {
                localStatus_[gridIdx] = GridStatus::ONGOING;
                return;
            }
        }
    }
    localStatus_[gridIdx] = GridStatus::DRAW;
}

// ============================================================
// Verification d'un alignement macro pour un statut donne
// ============================================================
bool Board::checkGlobalAlign(GridStatus s) const {
    for (auto& line : LINES) {
        if (localStatus_[line[0]] == s &&
            localStatus_[line[1]] == s &&
            localStatus_[line[2]] == s) return true;
    }
    return false;
}

// ============================================================
// Statut global (alignement macro OU comptage si toutes terminees)
// ============================================================
GridStatus Board::getGlobalStatus() const {
    // 1) Alignement macro de 3 mini-grilles gagnees.
    if (checkGlobalAlign(GridStatus::WON_ME))  return GridStatus::WON_ME;
    if (checkGlobalAlign(GridStatus::WON_OPP)) return GridStatus::WON_OPP;

    // 2) Sinon : il reste-t-il au moins une mini-grille en cours ?
    int meCount = 0, oppCount = 0;
    bool anyOngoing = false;
    for (auto status : localStatus_) {
        if      (status == GridStatus::ONGOING) anyOngoing = true;
        else if (status == GridStatus::WON_ME)  ++meCount;
        else if (status == GridStatus::WON_OPP) ++oppCount;
    }
    if (anyOngoing) return GridStatus::ONGOING;

    // 3) Plus aucune mini-grille jouable : regle de bris d'egalite
    //    explicite du cahier des charges = celui qui a gagne le plus
    //    de petites grilles l'emporte.
    if (meCount  > oppCount) return GridStatus::WON_ME;
    if (oppCount > meCount)  return GridStatus::WON_OPP;
    return GridStatus::DRAW;
}

bool Board::isFinished() const {
    return getGlobalStatus() != GridStatus::ONGOING;
}

// ============================================================
// Generation des coups legaux
// ============================================================
std::vector<GameMove> Board::getLegalMoves() const {
    std::vector<GameMove> moves;
    moves.reserve(20); // borne realiste : <= 9 si grille forcee, ~80 max sinon

    // Helper local : ajoute toutes les cases vides d'une mini-grille.
    auto addMovesInGrid = [&](int gridIdx) {
        const int baseR = (gridIdx / 3) * 3;
        const int baseC = (gridIdx % 3) * 3;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                if (cells_[baseR + r][baseC + c] == Cell::EMPTY) {
                    moves.push_back({baseR + r, baseC + c});
                }
            }
        }
    };

    // Si une mini-grille est imposee ET encore jouable, on s'y restreint.
    if (forcedGrid_ != -1 && localStatus_[forcedGrid_] == GridStatus::ONGOING) {
        addMovesInGrid(forcedGrid_);
    } else {
        // Coup libre : on enumere les cases vides de toutes les mini-grilles ONGOING.
        for (int g = 0; g < 9; ++g) {
            if (localStatus_[g] == GridStatus::ONGOING) {
                addMovesInGrid(g);
            }
        }
    }
    return moves;
}

// ============================================================
// Test "ce coup gagne-t-il la mini-grille ?" sans mutation
// ============================================================
// ============================================================
// Existe-t-il une case vide gagnante pour 'player' dans la mini-grille ?
// ============================================================
bool Board::canWinInGrid(int gridIdx, Cell player) const {
    if (localStatus_[gridIdx] != GridStatus::ONGOING) return false;
    const int baseR = (gridIdx / 3) * 3;
    const int baseC = (gridIdx % 3) * 3;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (cells_[baseR + r][baseC + c] != Cell::EMPTY) continue;
            if (isLocalWinningMove({baseR + r, baseC + c}, player)) return true;
        }
    }
    return false;
}

// ============================================================
// Comptage des alignements "2 + 1 vide" pour 'player' dans la mini-grille
// ============================================================
int Board::countOpenTwos(int gridIdx, Cell player) const {
    const int baseR = (gridIdx / 3) * 3;
    const int baseC = (gridIdx % 3) * 3;
    int count = 0;
    for (auto& line : LINES) {
        int countPlayer = 0, countEmpty = 0;
        for (int idx : line) {
            const int r = baseR + idx / 3;
            const int c = baseC + idx % 3;
            const Cell cv = cells_[r][c];
            if      (cv == player)      ++countPlayer;
            else if (cv == Cell::EMPTY) ++countEmpty;
        }
        if (countPlayer == 2 && countEmpty == 1) ++count;
    }
    return count;
}

// ============================================================
// Aurait-on un alignement macro de 3 si 'player' gagnait gridIdx ?
// ============================================================
bool Board::wouldCompleteMacroAlign(int gridIdx, Cell player) const {
    const GridStatus target =
        (player == Cell::ME) ? GridStatus::WON_ME : GridStatus::WON_OPP;

    for (auto& line : LINES) {
        bool includes = false;
        for (int idx : line) if (idx == gridIdx) { includes = true; break; }
        if (!includes) continue;

        // Les 2 autres mini-grilles de l'alignement doivent deja etre
        // gagnees par 'player'.
        bool ok = true;
        for (int idx : line) {
            if (idx == gridIdx) continue;
            if (localStatus_[idx] != target) { ok = false; break; }
        }
        if (ok) return true;
    }
    return false;
}

// ============================================================
// Compte des alignements macro "2 mini-grilles + 1 ONGOING"
// ============================================================
int Board::countMacroOpenTwos(Cell player) const {
    const GridStatus target =
        (player == Cell::ME) ? GridStatus::WON_ME : GridStatus::WON_OPP;

    int count = 0;
    for (auto& line : LINES) {
        int countPlayer = 0, countOngoing = 0;
        for (int idx : line) {
            const GridStatus s = localStatus_[idx];
            if      (s == target)               ++countPlayer;
            else if (s == GridStatus::ONGOING)  ++countOngoing;
        }
        if (countPlayer == 2 && countOngoing == 1) ++count;
    }
    return count;
}

bool Board::isLocalWinningMove(const GameMove& move, Cell player) const {
    // Sanity check : on ne peut pas "gagner" sur une case occupee.
    if (cells_[move.row][move.col] != Cell::EMPTY) return false;

    const int gridIdx = gridIndexOf(move);
    const int baseR   = (gridIdx / 3) * 3;
    const int baseC   = (gridIdx % 3) * 3;

    // Position locale du coup, dans le repere 0..8 de la mini-grille.
    const int localPos = 3 * (move.row % 3) + (move.col % 3);

    // On ne teste que les alignements qui PASSENT par la case du coup.
    for (auto& line : LINES) {
        bool includesMove = false;
        for (int idx : line) if (idx == localPos) { includesMove = true; break; }
        if (!includesMove) continue;

        // Les 2 autres cases de l'alignement doivent deja appartenir a 'player'.
        bool win = true;
        for (int idx : line) {
            if (idx == localPos) continue; // case future, hypothetiquement notre
            const int r = baseR + idx / 3;
            const int c = baseC + idx % 3;
            if (cells_[r][c] != player) { win = false; break; }
        }
        if (win) return true;
    }
    return false;
}
