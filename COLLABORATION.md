# Team Collaboration Guide & Project Plan

Welcome to the **Dots and Lines AI** semester project! This document explains what is already built, how we are dividing the remaining work across our 3-person team, and the coding, Git, and documentation standards we will follow.

---

## 1. What Is Already Built (v1 Foundation)

The core C++17 board representation and move generation are complete and tested:

- **`include/move.h`**: Defines `Orientation` (`Horizontal`, `Vertical`), `Move`, and `UndoInfo` for $O(1)$ move reversion during tree search.
- **`include/board.h` & `src/board.cpp`**: Matrix-based `Board` class for an $R \times C$ box grid ($(R+1) \times (C+1)$ dots):
  - `horizontal_` $(R+1) \times C$, `vertical_` $R \times (C+1)$, and `boxes_` $R \times C$.
  - `generateMoves()`, `isLegalMove()`, `makeMove()`, `undoMove()`, `countBoxEdges()`, and ASCII `print()`.
  - Handles single-box and double-box captures, including **extra turns** when a player completes a box.
- **`tests/test_board.cpp`**: Unit tests covering dimensions, move uniqueness, extra turns, double-box captures, `undoMove`, and an exhaustive 5,040-leaf perft on a `2x1` board.
- **`src/main.cpp`**: Demo executable showing gameplay and depth-4 perft on a `2x2` board (`11,880` nodes).

### Quick Start (Build & Test)

```bash
cmake -B build -G "MinGW Makefiles"   # On Linux/macOS omit -G "MinGW Makefiles"
cmake --build build
ctest --test-dir build --output-on-failure
```

Run the demo:

```bash
./build/dots_line_ai
```

---

## 2. Team Division of Work (3 Members)

We split the project into three clear tracks so everyone owns a concrete piece of the system without stepping on each other's files.

### Member 1 (Engine Lead): AI Search & Core Architecture
> *Best suited for the member with prior game-engine experience.*

- **Owned Files**:
  - `include/search.h`, `src/search.cpp`
  - `include/transposition.h` (optional v2 optimization)
- **Responsibilities**:
  1. Implement **Minimax with Alpha-Beta Pruning** adapted for Dots and Lines (remember: when a player captures a box, `board.currentPlayer()` does **not** switch, so the maximizing/minimizing turn does not strictly alternate!).
  2. Add **Iterative Deepening** with time/depth limits so the AI responds predictably.
  3. Implement **Move Ordering** (e.g., search box-completing moves first, and deprioritize moves that create 3-sided boxes for the opponent).
  4. *(Optional v2)* Add **Zobrist Hashing / Transposition Tables** or benchmark a **Bitboard** representation against the matrix board.
  5. Review teammates' Pull Requests and keep shared C++ interfaces clean.
- **Documentation Deliverable**:
  - `docs/search_architecture.md` (how Alpha-Beta handles extra turns, move ordering, and node/time benchmarks).
  - Report & PPTX section: *AI Search Algorithms & Optimizations*.

---

### Member 2 (C++ & Protocol Developer): Heuristic Evaluation, Engine Protocol & Tests
> *Great for learning C++ engine design with well-defined, modular functions.*

- **Owned Files**:
  - `include/evaluator.h`, `src/evaluator.cpp`
  - `include/protocol.h`, `src/protocol.cpp` (stdin/stdout text interface)
  - `tests/test_evaluator.cpp`, `tests/test_search.cpp`
- **Responsibilities**:
  1. Implement the **Static Evaluation Function** (`int evaluate(const Board& board, int ai_player)`) using `Board::score()` and `Board::countBoxEdges(r, c)`:
     - Score difference (`score(AI) - score(Opponent)`).
     - Penalty/bonus for **3-sided boxes** (boxes with `countBoxEdges == 3` are immediate captures for whoever moves next).
     - *(Stretch)* Basic **chain detection** (counting connected 2-sided boxes).
  2. Build a simple **stdin/stdout Engine Protocol** (similar to UCI in chess) so both terminal users and the Python GUI can drive the C++ binary:
     - Example commands:
       - `NEW <rows> <cols>` — start a new game
       - `MOVE <H|V> <row> <col>` — apply a move
       - `GO depth <d>` — ask the AI to compute and return `BESTMOVE <H|V> <row> <col>`
       - `STATE` — print current scores, turn, and game-over status
       - `QUIT` — exit cleanly
  3. Write unit tests for the evaluator and protocol parsing.
- **Documentation Deliverable**:
  - `docs/evaluation_and_protocol.md` (heuristic formula/weights and full protocol command reference with examples).
  - Report & PPTX section: *Board Representation, Heuristics & Engine-GUI Protocol*.

---

### Member 3 (GUI, Integration & Presentation Lead): Python GUI, Report (PDF) & PPTX
> *Great for building the user-facing app and leading the final deliverables.*

- **Owned Files**:
  - `gui/` (`gui/app.py`, `gui/engine_client.py`, `gui/requirements.txt`)
  - `docs/gui_guide.md`
  - `docs/report/` (Project Report PDF) & `docs/presentation/` (PPTX slides)
- **Responsibilities**:
  1. Build a **Python GUI** (recommended: `tkinter`, which comes built into Python, or `pygame`):
     - Draw the dot grid, clickable horizontal/vertical lines, and shaded/labeled captured boxes.
     - Launch the compiled C++ `dots_line_ai` executable via Python's `subprocess.Popen` and send/receive commands using Member 2's stdin/stdout protocol.
     - Support **Human vs. AI**, **Human vs. Human**, board size selection (`2x2`, `3x3`, `4x4`), New Game button, and live score/turn indicator.
  2. Coordinate and assemble the **Project Report (PDF)** and **Presentation (PPTX)** by combining everyone's `docs/*.md` sections, diagrams, and GUI screenshots.
- **Documentation Deliverable**:
  - `docs/gui_guide.md` (setup instructions, screenshots, architecture diagram of Python $\leftrightarrow$ C++ communication).
  - Final **Project Report PDF** and **PPTX Slide Deck** (with technical sections contributed by Members 1 & 2).

---

## 3. Git & GitHub Collaboration Workflow

To avoid merge conflicts and broken builds on `main`:

1. **Pull latest `main` before starting**:
   ```bash
   git checkout main
   git pull origin main
   ```
2. **Create a feature branch** for your task:
   ```bash
   git checkout -b feat/evaluator        # Member 2 example
   git checkout -b feat/alpha-beta       # Member 1 example
   git checkout -b feat/python-gui       # Member 3 example
   ```
3. **Make small, focused commits** with clear prefixes:
   - `feat: add alpha-beta search with extra-turn support`
   - `fix: handle out-of-bounds move in protocol parser`
   - `test: add unit tests for 3-sided box evaluation`
   - `docs: document stdin/stdout protocol commands`
4. **Always test before pushing**:
   ```bash
   cmake --build build
   ctest --test-dir build --output-on-failure
   ```
5. **Push your branch & open a Pull Request (PR)** on GitHub:
   ```bash
   git push -u origin feat/your-branch-name
   ```
   Ask Member 1 (or another teammate) to review before merging into `main`.

---

## 4. Coding Guidelines

### C++17 Guidelines (Members 1 & 2)
- **Compiler Warnings**: Code must compile cleanly under `-Wall -Wextra -Wpedantic` with zero warnings.
- **Memory & Safety**: Use standard containers (`std::vector`, `std::array`, `std::string`) — no raw `new`/`delete`.
- **Fast Search**: Inside `search.cpp`, always use `board.makeMove(move, undo)` and `board.undoMove(undo)` instead of copying the `Board` object on every node.
- **Naming**:
  - Classes/Structs: `PascalCase` (`Board`, `UndoInfo`)
  - Functions/Methods: `camelCase` (`generateMoves`, `countBoxEdges`)
  - Member variables: `snake_case_` with trailing underscore (`edges_remaining_`)
  - Local variables: `snake_case` (`best_move`)
- **Tests**: Every new C++ feature should have a matching test in `tests/` registered in `CMakeLists.txt`.

### Python Guidelines (Member 3)
- Follow **PEP 8** naming (`snake_case` for functions/variables, `PascalCase` for classes).
- Keep the GUI logic (`app.py`) separate from the C++ subprocess communication (`engine_client.py`).
- If you use any third-party packages (e.g., `pygame`), list them in `gui/requirements.txt`. If using `tkinter`, note that no `pip install` is needed.

---

## 5. Documentation, Report (PDF) & PPTX Guidelines

Writing documentation as we build makes the final PDF report and PPTX effortless:

1. **Inline Code Docs**:
   - Use Doxygen-style comments (`/** @brief ... */`) above every public C++ class, struct, and method in `include/*.h`.
   - Use Python docstrings (`"""..."""`) on classes and public methods in `gui/*.py`.
   - Comment *why* a non-obvious trick is used (e.g., why extra turns affect Alpha-Beta), not *what* `i++` does.
2. **Per-Module Markdown Docs (`docs/`)**:
   Each member maintains a markdown file for their module covering:
   - Purpose & Responsibilities
   - Key Data Structures / Algorithms
   - Interface / Usage Examples
   - Testing & Benchmark Results
3. **Final Report (PDF) Outline**:
   1. Introduction & Game Rules (Dots and Lines)
   2. System Architecture (C++ Engine + Python GUI)
   3. Board Representation & Move Generation (Matrix vs. Bitboard comparison)
   4. AI Search (Minimax, Alpha-Beta, Extra-Turn Handling, Move Ordering)
   5. Heuristic Evaluation Function
   6. Python GUI & Engine Protocol
   7. Testing, Benchmarks & Results
   8. Conclusion & Future Work
4. **Presentation (PPTX) Outline** (10–12 slides):
   - Keep slides visual: board diagrams, search tree illustration, architecture block diagram, live demo or GUI screenshots, and a benchmark table (e.g., Minimax vs. Alpha-Beta nodes searched).

---

## 6. Milestone Roadmap

- **Phase 1 — Onboarding & Setup**: Everyone clones the repo, builds with CMake, runs `ctest`, and reads `include/board.h` & `src/board.cpp`.
- **Phase 2 — Core Components (Parallel)**:
  - Member 1: Alpha-Beta search
  - Member 2: Evaluation function + stdin/stdout protocol
  - Member 3: Basic Python GUI grid + subprocess client
- **Phase 3 — Integration**: Connect Python GUI to C++ engine; playtest Human vs. AI on `2x2`, `3x3`, and `4x4` boards.
- **Phase 4 — Polish & Deliverables**: Tune heuristics, run benchmarks, finalize `docs/` markdown files, and produce the **Project Report PDF** and **PPTX**.
