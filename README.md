# Ultimate Tic-Tac-Toe AI

A C++17 AI that plays Ultimate Tic-Tac-Toe under a strict time limit, using minimax search with alpha-beta pruning.

## The problem

Ultimate Tic-Tac-Toe is played on nine small grids arranged in a larger one. The cell you choose decides which grid your opponent must play in next, so a move that wins a small grid can lose the game. There are up to 81 possible moves in a turn: searching everything is impossible, and the AI has to answer within a fixed budget.

## Three levels of play

| AI | Approach |
|---|---|
| `EasyAI` | Wins or blocks a small grid if it can, otherwise plays at random |
| `MediumAI` | Scores every move with a set of heuristics, without searching ahead |
| `HardAI` | Searches ahead with minimax and alpha-beta pruning |

`HardAI` relies on:

- **Iterative deepening:** it searches depth 1, then 2, then 3, until time runs out, and keeps the best move of the last completed depth.
- **Move ordering:** promising moves are explored first, so more branches can be pruned.
- **Position evaluation:** grids won, open threats, double threats, and the quality of the grid the next player is sent to.

## Results

60 games per match, 75 ms per move. Players take turns starting, and the first two moves are random so that games differ.

| Match | Wins | Losses | Draws |
|---|---|---|---|
| Hard vs Medium | 53 | 4 | 3 |
| Hard vs Easy | 59 | 1 | 0 |
| Medium vs Easy | 37 | 14 | 9 |

`HardAI` took 66 to 69 ms per move on average, and 92 ms at worst. Exact results vary with the machine, because a faster one searches deeper.

## Build and run

Requires CMake 3.16+ and a C++17 compiler.

```bash
cmake -B build
cmake --build build --config Release
ctest --test-dir build -C Release
./build/arena 60 75     # games per match, milliseconds per move
```

## Limits and next steps

- The time limit is checked between positions, so a move can slightly exceed its budget.
- `Board` already maintains a Zobrist hash of each position. The next step is a transposition table, to avoid searching the same position twice.
- The evaluation weights were set by hand. They could be tuned through self-play.

## Context

Built in 2026 for the object-oriented programming and algorithms course at ESILV. The original version plugged into a game engine supplied by the school, which is not included. The arena and the tests here replace it. Code comments are in French.
