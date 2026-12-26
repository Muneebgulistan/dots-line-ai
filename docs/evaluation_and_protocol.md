# Heuristic Evaluation & Engine Protocol

Member 2's module: how a position is scored, and how other programs talk to the engine.

| File | Purpose |
|---|---|
| `include/evaluator.h`, `src/evaluator.cpp` | Static evaluation and chain detection |
| `include/protocol.h`, `src/protocol.cpp` | Text commands over stdin/stdout |
| `tests/test_evaluator.cpp`, `tests/test_protocol.cpp` | Unit tests |

## 1. Evaluation

`int evaluate(const Board& board, int ai_player)` returns a number from `ai_player`'s point of view. Positive is good for `ai_player`, negative is good for the opponent.

```text
value = 100 * (my boxes - opponent boxes)
      +  50 * pending boxes      (if ai_player moves next)
      -  50 * pending boxes      (if the opponent moves next)
```

`pending boxes` describes what is about to happen to the player who moves next:

| Situation | Pending boxes |
|---|---|
| Some box has 3 sides | `+` all boxes that can be captured in a row |
| No capture, but a safe move exists | `0` |
| No capture and no safe move | `-` length of the shortest chain |

- A **chain** is a group of unclaimed boxes with 2 or 3 sides drawn, connected through undrawn edges. If one of them has 3 sides, the player to move can take the whole group, because every capture gives an extra turn.
- A **safe move** neither captures a box nor gives any box its third side. Without one, the player must open a chain for the opponent, and the shortest chain costs the least.
- A pending box is worth less (50) than a captured one (100), so taking a box always beats only being able to take it.
- The turn does not strictly alternate, so the sign comes from `board.currentPlayer()`, not from the search depth.

When the game is over, only the score difference remains.

**Example.** On a 2x2 board after `H 0 0`, `H 1 0`, `V 0 0`, box (0, 0) has 3 sides and Player 2 moves next. `evaluate(board, 2)` is `50` and `evaluate(board, 1)` is `-50`. After Player 2 plays `V 0 1`, `evaluate(board, 2)` is `100`.

**Limits.** The function does not know about double-crossing (giving up two boxes to keep control of the long chains). The weights are first estimates and have not been tuned by playing games.

Each call looks at every box and edge a fixed number of times, so the cost grows linearly with the board size.

## 2. Protocol

Start the engine in protocol mode:

```bash
./build/dots_line_ai --protocol
```

Without `--protocol` the program runs the demo.

- One command per line. Every command except `QUIT` gets exactly one line back. Blank lines are ignored.
- Commands are case-insensitive. Rows and columns start at 0.
- The game starts as an empty 3x3 board, with Player 1 to move.
- After an `ERROR` the game is unchanged.

| Command | Answer | Meaning |
|---|---|---|
| `NEW <rows> <cols>` | `OK` | Start a new game with 1 to 20 box rows and columns |
| `MOVE <H\|V> <row> <col>` | `OK` | Draw a line for the player whose turn it is |
| `GO depth <d>` | `BESTMOVE <H\|V> <row> <col>` | Suggest a move for the player whose turn it is |
| `STATE` | see below | Scores, turn and result |
| `QUIT` | none | Exit |

If a command is wrong, the answer is `ERROR <reason>`.

`GO` only **suggests** a move. Send it back with `MOVE` to play it. After a capture the same player moves again, so check `turn` in `STATE` before deciding who plays next.

`STATE` answers with one line:

```text
STATE score1 <n> score2 <n> turn <1|2> gameover <0|1> winner <0|1|2>
```

`winner` is `0` while the game is running and when it ends in a tie.

### Example session

Lines starting with `>` are sent to the engine.

```text
> NEW 1 1
OK
> MOVE H 0 0
OK
> MOVE H 1 0
OK
> MOVE V 0 0
OK
> GO depth 1
BESTMOVE V 0 1
> MOVE V 0 1
OK
> STATE
STATE score1 0 score2 1 turn 2 gameover 1 winner 2
> MOVE V 0 1
ERROR illegal move
> QUIT
```

### Connecting the real search

`GO` currently uses `chooseGreedyMove`, which looks one move ahead with `evaluate` and ignores the depth. When the Alpha-Beta search is ready, pass it to the constructor in `src/main.cpp`:

```cpp
dots_line::Protocol protocol(search_function);  // Move(Board& board, int depth)
```

The search gets a copy of the board, so it cannot change the real game.

## 3. Testing

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

- **Evaluator**: empty board, invalid player, 3-sided boxes, open chains, forced chain openings, and a check of every move sequence on a 1x2 board that both players' values are exact opposites.
- **Protocol**: every command, wrong input, Windows line endings, `QUIT` and end of input, a replaceable search, and full games from 1x1 to 4x4.
