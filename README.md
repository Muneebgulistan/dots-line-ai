# Dots and Lines AI

A C++ AI engine for **Dots and Lines** (also known as **Dots and Boxes**), built as a semester project.

> **Team & Contributors:** See [COLLABORATION.md](COLLABORATION.md) for the 3-person task breakdown, Git workflow, coding standards, and documentation/report guidelines.

## Overview

Dots and Lines is a two-player turn-based strategy game played on a grid of dots. Players take turns drawing horizontal or vertical lines between adjacent dots. Completing the fourth side of a $1 \times 1$ box captures that box, awards 1 point, and grants the player an extra turn. The player with the most captured boxes when all lines are drawn wins.

## Architecture & Board Representation (v1: Matrix)

For v1, we use a **matrix-based board representation** for clarity, ease of debugging, and fast $O(1)$ move/undo operations.

For a board with $R \times C$ boxes (i.e., $(R + 1) \times (C + 1)$ dots):

- **Horizontal edges (`H`)**: $(R + 1) \times C$ matrix
- **Vertical edges (`V`)**: $R \times (C + 1)$ matrix
- **Boxes (`B`)**: $R \times C$ matrix (`0` = unclaimed, `1` = Player 1, `2` = Player 2)

> **Future Optimization (v2):** Once the search algorithms (Minimax / Alpha-Beta / MCTS) and evaluation heuristics are working, we plan to benchmark and optionally migrate the board state to a **bitboard representation** for faster state copying and symmetry/transposition table hashing.

## Folder Structure

```text
dots-line-ai/
├── include/
│   ├── move.h          # Move and UndoInfo data structures
│   ├── board.h         # Matrix-based Board class & move generation
│   ├── evaluator.h     # Heuristic evaluation & chain detection
│   └── protocol.h      # Text protocol for the GUI and terminal users
├── src/
│   ├── board.cpp       # Board implementation (makeMove, undoMove, generateMoves, print)
│   ├── evaluator.cpp   # Evaluation implementation
│   ├── protocol.cpp    # Protocol implementation
│   └── main.cpp        # Demo, or engine protocol with --protocol
├── tests/
│   ├── test_board.cpp  # Unit tests for board state, extra turns, undo, and move gen
│   ├── test_evaluator.cpp
│   └── test_protocol.cpp
├── docs/
│   └── evaluation_and_protocol.md
├── CMakeLists.txt      # CMake build configuration (C++17)
├── .gitignore
└── README.md
```

## Build & Run

### Using CMake (Recommended)

```bash
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the demo executable:

```bash
./build/dots_line_ai
```

Run the engine protocol (see [docs/evaluation_and_protocol.md](docs/evaluation_and_protocol.md)):

```bash
./build/dots_line_ai --protocol
```

### Using `g++` Directly

```bash
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/board.cpp src/evaluator.cpp src/protocol.cpp src/main.cpp -o build/dots_line_ai.exe
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/board.cpp tests/test_board.cpp -o build/test_board.exe
```

## Roadmap

- [x] Project setup & CMake configuration
- [x] Matrix-based board representation (`H`, `V`, `B` matrices)
- [x] Legal move generation & $O(1)$ `makeMove` / `undoMove`
- [x] Unit tests for board rules, extra turns, and move counts
- [x] Heuristic evaluation function (3-sided boxes, chains)
- [x] Engine protocol over stdin/stdout
- [ ] Double-cross handling in the evaluation
- [ ] Minimax with Alpha-Beta pruning & iterative deepening
- [ ] Bitboard representation (v2) & transposition tables
