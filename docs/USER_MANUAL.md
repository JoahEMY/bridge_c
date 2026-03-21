# User Manual {#user_manual}

Welcome to the Bridge project! This document outlines how to use the various interfaces and features of the game.

## Command Line Interface (CLI)

The CLI can be launched by running the executable directly:
```bash
./bridge
```

### Launch Options
- `-h, --help` : Show help message and exit.
- `-V, --version` : Show version information.
- `-v, --verbose` : Enable verbose mode for more detailed output.
- `-d, --debug` : Show debug messages.
- `-s, --seed` : Provide a random seed for reproducible deals (F6).
- `--open-game` : Start the game in open-game mode (cards are visible) (F8).
- `--max-games N` : Set a maximum number of games to play in this session (F9).
- `-a, --ai MODE` : Set the AI mode (e.g., minimax, random) (F10).
- `--ai-time SECONDS` : Set AI maximum thinking time.
- `--ai-expecti-depth DEPTH` : Set ExpectiMinimax search depth.

## Graphical User Interface (GTK4) (F5)

*(To be implemented/detailed)* 
- Drag & Drop features for playing cards (F28).
- Visual representation of the trick and auction table.

## Network Play (F38)

*(To be implemented/detailed)* 
- Instructions for hosting a server.
- Instructions for joining as a client.
