# Bridge in C {#mainpage}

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

### Core

| Module        | File              | Description                          |
|---------------|-------------------|--------------------------------------|
| Basic Types   | @ref type.h       | Colors, directions, values           |
| Cards         | @ref card.h       | Card representation                  |
| Player        | @ref player.h     | Hand and player state                |
| Game Engine   | @ref game.h       | Global state, tricks, turns          |
| Bidding       | @ref bidding.h    | Validation and contract              |
| History       | @ref history.h    | History writing                      |
| Save & Load   | @ref save.h       | F25 File parsing and generation      |
| Formatting    | @ref format.h     | Standard outputs (diagrams, strings) |
| Random        | @ref random.h     | Card shuffling (Fisher-Yates)        |
| Sort          | @ref sort.h       | Card sorting utilities               |

### AI

| Module              | File                    | Description                                 |
|---------------------|-------------------------|---------------------------------------------|
| AI Interface        | @ref ai.h               | Main AI entry point                         |
| AI View             | @ref ai_view.h          | Read-only game view for AI modules          |
| Auction             | @ref auction.h          | Bidding phase AI                            |
| Bid Evaluation      | @ref bid_eval.h         | Bid scoring and evaluation                  |
| Bid Strategy        | @ref bid_strategy.h     | High-level bidding strategy                 |
| Defensive Play      | @ref defensive.h        | Defensive card play                         |
| Determinization     | @ref determinization.h  | Hand sampling for imperfect-information AI  |
| ExpectiMinimax      | @ref expectiminimax.h   | ExpectiMinimax search algorithm             |
| Heuristic           | @ref heuristic.h        | Card-play heuristics                        |
| ISMCTS              | @ref ismcts.h           | Information Set Monte Carlo Tree Search     |
| Iterative Search    | @ref iterative.h        | Iterative deepening search                  |
| Opportunist         | @ref opportunist.h      | Opportunistic play strategy                 |
| PIMC                | @ref pimc.h             | Partial Information Monte Carlo             |
| Search Config       | @ref search_config.h    | Search algorithm parameters                 |
| Strategist          | @ref strategist.h       | High-level play strategy selector           |

### Network

| Module   | File           | Description                  |
|----------|----------------|------------------------------|
| Server   | @ref server.h  | Game server (multiplayer)    |
| Client   | @ref client.h  | Game client (multiplayer)    |

### UI

| Module        | File              | Description                           |
|---------------|-------------------|---------------------------------------|
| Configuration | @ref config.h     | App settings and verbose modes        |
| Utils         | @ref utils.h      | Parsers and UI helpers                |
| CLI Shell     | @ref cli.h        | Command line interface launcher       |
| CLI Commands  | @ref command.h    | Commands execution (new, play, ...)   |
| GUI Window    | @ref window.h     | Main GTK4 window                      |
| GUI           | @ref gui.h        | Graphical interface entry point       |
| Game Area     | @ref game_area.h  | Card play area widget                 |
| Bidding Table | @ref bidding_table.h | Bidding phase widget               |
| Info Area     | @ref info_area.h  | Score and status panel                |
| Network GUI   | @ref network_gui.h | Network connection dialog            |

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
