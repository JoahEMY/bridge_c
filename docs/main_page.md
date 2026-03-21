# Bridge in C {#mainpage}

**Authors:** Mathieu MOSCHETTO, Gregory SOLA, Kyrian BALAVOINE, Joah EMY  
**Institution:** University of Bordeaux (Master 1 Informatique)  
**Year:** 2025-2026  

Implementation of the Bridge game in C11 for the PDP 2025-2026 project.

## Requirements

- GCC (C11 standard)
- CMake 3.10+
- GTK4 (for the graphical interface)

## Build and Execution

```bash
mkdir build && cd build
cmake ..
make
./bridge
```

## Tests

```bash
cd build
ctest
```

## Documentation

```bash
cd build
make docs
# Open build/docs/html/index.html
```

## Architecture

The project is organized around a central library `bridge_core`, along with user interface (`ui`), artificial intelligence (`ai`) and network components.

| Module          | File                       | Description                          |
|-----------------|----------------------------|--------------------------------------|
| **Core**        |                            |                                      |
| Basic Types     | @ref type.h                | Colors, directions, values           |
| Cards           | @ref card.h                | Card representation                  |
| Player          | @ref player.h              | Hand and player state                |
| Game Engine     | @ref game.h                | Global state, tricks, turns          |
| Bidding         | @ref bidding.h             | Validation and contract              |
| History         | @ref history.h             | History writing                      |
| Save & Load     | @ref save.h                | F25 File parsing and generation      |
| Formatting      | @ref format.h              | Standard outputs (diagrams, strings) |
| Random & Sort   | @ref random.h              | Card shuffling (Fisher-Yates)        |
| **AI**          |                            |                                      |
| Artificial Int. | `include/ai/...`           | Bots and solvers                     |
| **Network**     |                            |                                      |
| Networking      | `src/network/...`          | Multiplayer and hosting              |
| **UI**          |                            |                                      |
| Configuration   | @ref config.h              | App settings and verbose modes       |
| CLI             | @ref cli.h                 | Command line interface launcher      |
| Commands        | @ref command.h             | Commands executions (new, play...)   |
| Utils           | @ref utils.h               | Parsers and UI helpers               |

## User Guide

### Command Line Interface

When executing `./bridge`, an interactive shell is launched. Some common commands are:

- `new` : Starts a new game and deals hands.
- `b <bid>` : Make a bid (e.g. `b 1H`, `b P`, `b X`).
- `p <card>` : Play a card (e.g. `p 2H`, `p AS`).
- `undo` / `redo` : Cancel or repeat the last action in the UI.
- `save <file>` / `load <file>` : Export or import a game state.
- `help` : List all available commands.

### F21 Save format

The save files follows the F21 guidelines standard. 
It contains 3 sections:
- `[settings]` : Technical settings like AI mode, debug flags or random seed (F23).
- `[game]` : Game state including Dealer, Vulnerability, and complete hands diagram (F24).
- `[history]` : Bidding sequence followed by trick variations (F25).
