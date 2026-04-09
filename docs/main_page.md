# Bridge in C {#mainpage}

**Institution:** University of Bordeaux (Master 1 Informatique)  
**Year:** 2025-2026  

Implementation of the Bridge card game in C11 for the PDP 2025-2026 project.

## Requirements

- GCC (C11 standard)
- CMake 3.10+
- GTK4 (for the graphical interface)
- libreadline (for the CLI)

## Build and Execution

```bash
cmake -B build && cmake --build build
./build/bridge
```

## Tests

```bash
cmake --build build && ctest --test-dir build
```

## Documentation

```bash
cmake --build build --target docs
# Open build/docs/html/index.html
```

## Architecture

The project is organized around a central library `bridge_core`, along with user interface (`ui`), artificial intelligence (`ai`) and network components.

### Core

| Module        | File              | Description                                   |
|---------------|-------------------|-----------------------------------------------|
| Basic Types   | @ref type.h       | Colors, directions, values, enumerations      |
| Cards         | @ref card.h       | Card representation and hand bitboards        |
| Player        | @ref player.h     | Hand and player state                         |
| Game Engine   | @ref game.h       | Global state, tricks, turns, undo/redo        |
| Bidding       | @ref bidding.h    | Bid validation and contract extraction        |
| History       | @ref history.h    | Deal history output (F25)                     |
| Save & Load   | @ref save.h       | Game persistence — save/load files (F21–F25)  |
| Formatting    | @ref format.h     | Standard outputs (diagrams, strings)          |
| Random        | @ref random.h     | Card shuffling (Fisher-Yates, F7)             |
| Sort          | @ref sort.h       | Card sorting utilities                        |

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

| Module        | File                    | Description                           |
|---------------|-------------------------|---------------------------------------|
| Configuration | @ref config.h           | App settings and verbose modes        |
| Utils         | @ref utils.h            | Parsers and UI helpers                |
| CLI Shell     | @ref cli.h              | Command line interface launcher       |
| CLI Commands  | @ref command.h          | Commands execution (new, play, ...)   |
| GUI Window    | @ref window.h           | Main GTK4 window                      |
| GUI           | @ref gui.h              | Graphical interface entry point       |
| Game Area     | @ref game_area.h        | Card play area widget                 |
| Bidding Table | @ref bidding_table.h    | Bidding phase widget                  |
| Info Area     | @ref info_area.h        | Score and status panel                |
| Network GUI   | @ref network_gui.h      | Network connection dialog             |

## User Guide

See the full @ref user_manual for detailed usage. Quick reference below.

### Command Line Interface

Run `./build/bridge` to enter the interactive shell. During a game, actions are typed directly at the `>>` prompt — no command prefix needed.

**Bidding phase:**
- `1H`, `2NT`, `3S` … — make a call (level 1–7, suit: `C` `D` `H` `S` `NT`)
- `P` or `PASS` — pass
- `X` — double
- `XX` — redouble

**Play phase:**
- `AS`, `10H`, `KD`, `2C` … — play a card (value then suit, case-insensitive)

**Shell commands:**
- `new` — start a new game
- `undo` / `redo` — cancel or restore the last action (F13)
- `save FILE` / `load FILE` — export or import a game state (F21)
- `hint` — ask the AI for a suggestion
- `show hand` / `show score` / `show history` / `show config`
- `set PARAM=VALUE` — change a setting at runtime
- `help` — list all available commands
