# User Manual {#user_manual}

Welcome to the Bridge project! This document covers how to launch the game and use its interfaces.

---

## Building & Running

```bash
cmake -B build && cmake --build build
./build/bridge [options]
```

---

## Launch Options

| Flag | Long form | Description |
|------|-----------|-------------|
| `-h` | `--help` | Show help message and exit |
| `-V` | `--version` | Show version information |
| `-v` | `--verbose` | Enable verbose mode (extra info messages) |
| `-d` | `--debug` | Enable debug messages |
| `-s N` | `--seed N` | Set random seed for reproducible deals (F6) |
| `-o` | `--open-game` | Show all players' cards (requires `--debug`) |
| `-m N` | `--max-games N` | Limit session to N games (F9) |
| `-a PLAYERS` | `--ai-player PLAYERS` | Set AI players: letters from `N`, `S`, `E`, `W`, or `A` for all (e.g. `-a NE`) |
| `-x ALGO` | `--shuffle ALGO` | Shuffle algorithm: `fisher-yates` (default) or `naive` (F7) |
| `-g` | `--gui` | Launch the GTK4 graphical interface (F5) |
| | `--ai-time SEC` | AI maximum thinking time in seconds (F29) |
| | `--ai-mode MODE` | AI algorithm: `expectiminimax` (default), `pimc`, or `random` |
| | `--ai-expecti-depth N` | ExpectiMinimax search depth (F32) |
| | `--ai-pimc-samples N` | Number of PIMC samples (F35) |
| | `--ai-expecti-scoring SCORING` | ExpectiMinimax scoring function (F31) |
| `-S PORT` | `--server PORT` | Start a server on the given port (F38) |
| `-D` | `--daemon` | Run server in daemon mode (F39) |
| `-j ADDR:PORT` | `--join ADDR:PORT` | Connect to a server (F39) |

**Example — play against the AI as North:**
```bash
./bridge --ai-player SEW --ai-mode pimc --ai-time 3
```

---

## Command Line Interface (CLI)

The CLI launches automatically (without `-g`). It presents a `>>` prompt.
Tab completion is available for all commands and `show` sub-commands.

### Commands

| Command | Description |
|---------|-------------|
| `new` | Start a new game (carries over cumulative scores within a session) |
| `help [CMD]` | List all commands, or show help for a specific command |
| `quit` | Quit the program (prompts to save first) |
| `load FILE` | Load a saved game from FILE (F21) |
| `save FILE` | Save the current game to FILE (F21) |
| `shuffle` | Re-deal the cards |
| `hint` | Ask the AI for a suggested bid or card |
| `undo [N]` | Undo the last move, or the last N moves (F13) |
| `redo [N]` | Redo the last undone move, or the last N (F13) |
| `show hand` | Display the current player's hand |
| `show score` | Display trick counts and, when finished, full score breakdown |
| `show history` | Display the full history of the current deal (F25) |
| `show config` | Display current session and game settings |
| `set PARAM=VALUE` | Change a setting (see below) |

### Playing the game

During the **bidding phase**, type the bid directly at the prompt:

| Input | Meaning |
|-------|---------|
| `P` or `PASS` | Pass |
| `X` | Double |
| `XX` | Redouble |
| `1C`, `2H`, `3NT` … | Bid at level 1–7, suit: `C` `D` `H` `S` or `NT` |

During the **play phase**, type the card:

| Input | Meaning |
|-------|---------|
| `AS` | Ace of Spades |
| `10H` | Ten of Hearts |
| `2C` | Two of Clubs |
| `KD` | King of Diamonds |

Values: `2`–`9`, `10`, `J`, `Q`, `K`, `A` — case-insensitive.  
Suits: `C` (Clubs), `D` (Diamonds), `H` (Hearts), `S` (Spades).

### `set` parameters

```
set debug=true|false
set verbose=true|false
set seed=N
set ai-time=N
set ai-mode=expectiminimax|pimc|random
set ai-player=NESWA...
set shuffle=fisher-yates|naive
set ai-expecti-depth=N
set ai-pimc-samples=N
set ai-expecti-scoring=SCORING
```

Settings take effect immediately for the current game.

### History search

Prefix any string with `+` to search the command history:
```
+sa    →  finds the last command starting with "sa" (e.g. "save game.txt")
```

---

## Graphical User Interface (GTK4) (F5)

Launch with `./bridge --gui`.

- Drag & drop cards to play them (F28).
- Visual bidding table and trick display.

---

## Network Play (F38)

Start a server:
```bash
./bridge --server 5000
```

Join as client:
```bash
./bridge --join 192.168.1.10:5000
```

---

## Configuration file

On startup the game reads `~/.bridgerc` (F2). You can preset any of the `set`
parameters there to avoid re-typing them each session.
