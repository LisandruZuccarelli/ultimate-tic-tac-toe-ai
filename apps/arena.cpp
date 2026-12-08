// Plays the three AIs against each other and prints win rates and thinking times.
// Usage: arena [games_per_match] [budget_ms] [random_opening_plies]
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <random>
#include <string>
#include "EasyAI.hpp"
#include "HardAI.hpp"
#include "MediumAI.hpp"

namespace {
struct Player {
    std::string name;
    std::unique_ptr<IBaseAI> ai;
    double totalMs = 0, maxMs = 0;
    long moves = 0;
};

std::unique_ptr<IBaseAI> make(const std::string& name, unsigned seed, int budget) {
    if (name == "Easy")   return std::make_unique<EasyAI>(seed);
    if (name == "Medium") return std::make_unique<MediumAI>(seed);
    return std::make_unique<HardAI>(seed, budget, budget);
}

// Each AI sees itself as ME, so every player keeps its own mirrored board.
// Returns 0 or 1 for the winner, -1 for a draw.
int playGame(Player (&p)[2], int first, int openingPlies, std::mt19937& rng) {
    Board view[2];
    int turn = first;
    for (int ply = 0; !view[0].isFinished(); ++ply, turn = 1 - turn) {
        GameMove m;
        if (ply < openingPlies) {
            const auto legal = view[turn].getLegalMoves();
            m = legal[std::uniform_int_distribution<size_t>(0, legal.size() - 1)(rng)];
        } else {
            const auto t0 = std::chrono::steady_clock::now();
            m = p[turn].ai->chooseMove(view[turn]);
            const double ms = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - t0).count();
            p[turn].totalMs += ms;
            p[turn].maxMs = std::max(p[turn].maxMs, ms);
            ++p[turn].moves;
        }
        view[turn].applyMove(m, Cell::ME);
        view[1 - turn].applyMove(m, Cell::OPP);
    }
    const GridStatus s = view[0].getGlobalStatus();
    return s == GridStatus::WON_ME ? 0 : s == GridStatus::WON_OPP ? 1 : -1;
}

void match(const std::string& a, const std::string& b, int games, int budget, int opening) {
    Player p[2];
    p[0].name = a; p[0].ai = make(a, 1, budget);
    p[1].name = b; p[1].ai = make(b, 2, budget);
    std::mt19937 rng(42);
    int wins[2] = {0, 0}, draws = 0;
    for (int g = 0; g < games; ++g) {
        const int w = playGame(p, g % 2, opening, rng);
        if (w < 0) ++draws; else ++wins[w];
    }
    std::printf("%-6s vs %-6s  %3d wins  %3d losses  %3d draws", a.c_str(), b.c_str(),
                wins[0], wins[1], draws);
    for (const Player& q : p)
        std::printf("  | %s: avg %.2f ms, max %.2f ms", q.name.c_str(),
                    q.totalMs / std::max(1L, q.moves), q.maxMs);
    std::printf("\n");
    std::fflush(stdout);
}
} // namespace

int main(int argc, char** argv) {
    const int games   = argc > 1 ? std::atoi(argv[1]) : 20;
    const int budget  = argc > 2 ? std::atoi(argv[2]) : 75;
    const int opening = argc > 3 ? std::atoi(argv[3]) : 2;
    if (games < 1 || budget < 1 || opening < 0 || opening > 8) {
        std::fprintf(stderr, "usage: arena [games >= 1] [budget_ms >= 1] [opening_plies 0..8]\n");
        return 1;
    }
    std::printf("%d games per match, %d ms per move, %d random opening plies\n", games, budget, opening);
    match("Medium", "Easy", games, budget, opening);
    match("Hard", "Easy", games, budget, opening);
    match("Hard", "Medium", games, budget, opening);
    return 0;
}
