// Dependency-free tests: exits with 1 if any check fails.
#include <chrono>
#include <cstdio>
#include "Board.hpp"
#include "HardAI.hpp"

static int failures = 0;
#define CHECK(cond, name) do { const bool ok_ = (cond); \
    std::printf("%s %s\n", ok_ ? "ok  " : "FAIL", name); if (!ok_) ++failures; } while (0)

static void winGrid(Board& b, int g, Cell p) {
    for (int c = 0; c < 3; ++c) b.applyMove({(g / 3) * 3, (g % 3) * 3 + c}, p);
}

int main() {
    {
        Board b;
        CHECK(b.getLegalMoves().size() == 81, "empty board has 81 legal moves");
        b.applyMove({0, 4}, Cell::ME); // local cell 1 -> grid 1
        CHECK(b.getForcedGrid() == 1, "the cell played forces the matching grid");
        CHECK(b.getLegalMoves().size() == 8, "forced grid limits the legal moves");
    }
    {
        Board b;
        winGrid(b, 0, Cell::ME);
        CHECK(b.getLocalStatus(0) == GridStatus::WON_ME, "three in a row wins a local grid");
        b.applyMove({3, 3}, Cell::OPP); // local cell 0 -> grid 0, already won
        CHECK(b.getForcedGrid() == -1, "being sent to a finished grid gives a free move");
        CHECK(b.getLegalMoves().size() == 81 - 9 - 1, "a free move excludes finished grids");
    }
    {
        Board b;
        for (int g : {0, 1, 2}) winGrid(b, g, Cell::OPP);
        CHECK(b.getGlobalStatus() == GridStatus::WON_OPP, "three aligned grids win the game");
    }
    {
        Board a, b;
        a.applyMove({0, 0}, Cell::ME); a.applyMove({4, 4}, Cell::OPP); a.applyMove({8, 8}, Cell::ME);
        b.applyMove({4, 4}, Cell::OPP); b.applyMove({0, 0}, Cell::ME); b.applyMove({8, 8}, Cell::ME);
        CHECK(a.getHash() == b.getHash(), "same position reached in another order has the same hash");
        b.applyMove({7, 7}, Cell::OPP);
        CHECK(a.getHash() != b.getHash(), "a different position has a different hash");
    }
    {
        Board b;
        winGrid(b, 0, Cell::ME); winGrid(b, 1, Cell::ME);
        b.applyMove({0, 6}, Cell::ME); b.applyMove({0, 7}, Cell::ME);
        b.applyMove({3, 5}, Cell::OPP); // local cell 2 -> grid 2
        HardAI ai(0, 50, 50);
        const GameMove m = ai.chooseMove(b);
        CHECK(m.row == 0 && m.col == 8, "HardAI plays an immediate winning move");
    }
    {
        Board b;
        HardAI ai(0, 50, 50);
        bool legal = true;
        double worst = 0;
        Cell side = Cell::ME;
        while (!b.isFinished()) {
            const auto moves = b.getLegalMoves();
            GameMove m = moves.front();
            if (side == Cell::ME) {
                const auto t0 = std::chrono::steady_clock::now();
                m = ai.chooseMove(b);
                const double ms = std::chrono::duration<double, std::milli>(
                    std::chrono::steady_clock::now() - t0).count();
                if (ms > worst) worst = ms;
                bool found = false;
                for (const auto& l : moves) found |= l.row == m.row && l.col == m.col;
                legal &= found;
            }
            b.applyMove(m, side);
            side = opponent(side);
        }
        CHECK(legal, "HardAI only plays legal moves over a full game");
        CHECK(worst < 100, "HardAI stays close to its 50 ms budget");
    }
    std::printf("%s\n", failures ? "SOME TESTS FAILED" : "all tests passed");
    return failures ? 1 : 0;
}
