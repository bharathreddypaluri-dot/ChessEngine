# ChessEngine

Play White against a C++17 chess engine in an SFML desktop window. The engine
plays Black using alpha-beta search, MVV-LVA move ordering and quiescence search.

The standalone [benchmark](#benchmarking) runs without opening a window. It
checks legal move counts, compares search algorithms and tests basic tactics.

## Performance highlights

- **92.19% fewer searched nodes** than Minimax across three depth-3 positions.
- **12.06× aggregate search speedup** over Minimax across the same positions.
- **11/11** Perft checks and **3/3** basic tactical tests passed.

See [benchmark results](#search-optimization-results) for the measured conditions
and limitations.

![ChessEngine gameplay](docs/gameplay.png)

## Features

- Array-based 8×8 board representation with reversible make/undo operations.
- Legal move generation, check detection, checkmate and stalemate.
- Castling, en passant and promotion with a graphical promotion menu.
- FEN position loading and export, repetition detection and insufficient-material draws.
- Material evaluation and piece-square tables.
- Minimax, negamax and negamax-based alpha-beta pruning.
- MVV-LVA (Most Valuable Victim–Least Valuable Attacker) move ordering.
- Quiescence search to extend tactical positions beyond the nominal search depth.
- SFML board rendering, legal-move highlights, undo and restart.
- Independent benchmark executable for perft, search performance and basic tactics.

## Build and run

### Requirements

- Ubuntu/Linux.
- C++17 compiler, CMake 3.16 or later, and SFML 2.x (2.5 or later).
- Chess piece PNG assets in `assets/pieces/`.

On Ubuntu releases that package SFML 2.x, install the dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake libsfml-dev
```

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/chess
```

Run the executable from the repository root so the relative asset paths resolve.
The project builds the GUI (`chess`), benchmark (`benchmark`), and the shared
static library (`chess_core`).

### Controls

| Action | Control |
|---|---|
| Select and move a piece | Left-click a white piece, then a highlighted destination |
| Choose a promotion piece | Click the desired piece in the promotion menu |
| Undo the previous player turn | U |
| Restart | R |
| Cancel selection or promotion | Esc |

### Adjust the playing depth

The GUI searches four plies (four individual moves) before quiescence search.
To change the depth, edit `SEARCH_DEPTH` in [ChessGUI.h](include/ChessGUI.h)
and rebuild:

```bash
cmake --build build --target chess
```

Lower depths generally shorten the wait for Black's reply. More complex
positions can still require significantly longer searches.


## Architecture

```text
ChessEngine/
├── assets/                  Chess piece textures
├── include/                 Engine and GUI declarations
├── src/
│   ├── Board.cpp            Board state, FEN, make and undo
│   ├── MoveGenerator.cpp    Legal moves, attacks and game status
│   ├── Evaluator.cpp        Material and piece-square scoring
│   ├── MoveOrdering.cpp     MVV-LVA ordering
│   ├── Search.cpp           Minimax, negamax, alpha-beta, quiescence
│   ├── Perft.cpp            Move generation validation
│   ├── ChessGUI.cpp         SFML rendering and user input
│   └── main.cpp             GUI entry point
├── tests/
│   └── benchmark_main.cpp   Benchmark entry point
├── CMakeLists.txt
└── README.md
```

```mermaid
flowchart TD
    GUI["SFML GUI (chess)"]
    Tests["Benchmark (benchmark)"]
    Core["chess_core (static library)"]
    GUI --> Core
    Tests --> Core
    Core --> Search["Search"]
    Core --> Perft["Perft"]
    Search --> Ordering["Move ordering"]
    Search --> Evaluation["Evaluation"]
    Search --> Moves["Legal move generation"]
    Perft --> Moves
    Moves --> Board["Board state"]
    Evaluation --> Board
    Ordering --> Board
```

## Benchmarking

After configuring the CMake Release build, run the independent executable
from the repository root:

```bash
cmake --build build --target benchmark -j
./build/benchmark 4
```

The optional argument sets the maximum search depth (1–5) and defaults to 3.
It does not affect the GUI. The benchmark first validates perft counts and
stops if a reference count does not match. A successful run exits with status 0.
The benchmark reports the median of three timed runs, searched nodes, nodes per
second, score and best move. Minimax and negamax are limited to depth 3 to avoid
expensive exhaustive searches. The optimized search can run to the requested
depth. Quiescence nodes are included in the optimized node count.

### Search optimization results

Measured on the development laptop, comparing Minimax with the combined
alpha-beta + MVV-LVA + quiescence implementation at fixed depth 3.

| Position | Minimax nodes | Optimized nodes | Node reduction | Minimax time | Optimized time | Speedup |
|---|---:|---:|---:|---:|---:|---:|
| Starting position | 9,323 | 904 | 90.30% | 149.436 ms | 17.529 ms | 8.53× |
| Middlegame | 24,865 | 1,399 | 94.37% | 520.115 ms | 31.990 ms | 16.26× |
| Rook and pawn endgame | 3,018 | 604 | 79.99% | 47.319 ms | 9.935 ms | 4.76× |
| **Total** | **37,206** | **2,907** | **92.19%** | **716.870 ms** | **59.454 ms** | **12.06×** |

The total time is the sum of each position's median time, rather than the median
of an entire benchmark suite. These results measure the combined optimizations;
they do not isolate the effect of each algorithm. Quiescence search may change
the evaluation and increase node count at some shallow depths.

### Fixed-depth optimized search

| Depth | Opening nodes / time | Middlegame nodes / time | Endgame nodes / time |
|---:|---:|---:|---:|
| 1 | 21 / 0.291 ms | 83 / 2.180 ms | 19 / 0.317 ms |
| 2 | 117 / 2.707 ms | 306 / 8.350 ms | 220 / 3.478 ms |
| 3 | 904 / 17.529 ms | 1,399 / 31.990 ms | 604 / 9.935 ms |
| 4 | 4,710 / 97.510 ms | 8,357 / 186.664 ms | 3,175 / 44.153 ms |

Timings depend on the hardware, build options and position; they do not guarantee
a particular response time in every game.

### Move generation validation (perft)

All 11 tested position/depth combinations matched the reference counts.

| Position | Depth 1 | Depth 2 | Depth 3 | Depth 4 |
|---|---:|---:|---:|---:|
| Starting position | 20 | 400 | 8,902 | 197,281 |
| Kiwipete | 48 | 2,039 | 97,862 | Not tested |
| Rook and pawn endgame | 14 | 191 | 2,812 | 43,238 |

### Tactical checks

All three basic tactical checks also passed:

| Test | Selected move | Result |
|---|---|---|
| White mate in one | g6g7 | PASS |
| Black mate in one | g3g2 | PASS |
| Capture undefended queen | a2a7 | PASS |

Perft validates move generation for the tested positions, not overall playing
strength. These tests are not a proof of complete correctness, and no Elo
rating is claimed.

## Limitations and future improvements

- Fixed-depth, single-threaded search; complicated positions can take longer,
  and synchronous search can temporarily block the GUI.
- No iterative deepening, time management or search cancellation.
- No Zobrist hashing, transposition tables or UCI interface.
- Evaluation uses material and piece-square tables, not advanced positional
  evaluation or a neural network.
- Threefold repetition is treated as an automatic draw by the application.
  The 50-move and 75-move draw rules are not implemented.
- The GUI targets Linux/SFML 2.x; other platforms may require asset/font path
  and build configuration changes.

Possible future improvements include time-controlled search, position caching,
an asynchronous GUI search, broader tactical testing and UCI compatibility.

## Credits

- Chess piece artwork by [Cburnett](https://en.wikipedia.org/wiki/User:Cburnett).
  The individual 60×60 transparent PNGs are sourced from
  [Wikimedia Commons — Standard Transparent Chess Pieces](https://commons.wikimedia.org/wiki/Category:PNG_chess_pieces/Standard_transparent)
  under the [CC BY-SA 3.0 license](https://creativecommons.org/licenses/by-sa/3.0/).
  Files renamed to match the project's asset naming convention; artwork unchanged.
- [SFML](https://www.sfml-dev.org/) — graphics and window management.

The chess piece artwork retains its original license and is not covered by any
separate license applied to the engine's source code.