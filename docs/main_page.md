# Bridge in C {#mainpage}

Implementation of the Bridge game in C11 for the PDP 2025-2026 project at the University of Bordeaux.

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

The project is organized around a central library `bridge_core`:

| Module          | File                       | Description                          |
|-----------------|----------------------------|--------------------------------------|
| Basic Types     | `include/core/type.h`      | Colors, directions, values           |
| Cards           | `include/core/card.h`      | Card representation                  |
| Player          | `include/core/player.h`    | Hand and player state                |
| Game Engine     | `include/core/game.h`      | Global state, tricks, turns          |
| Bidding         | `include/core/bidding.h`   | Validation and contract              |
| History         | `include/core/history.h`   | History writing                      |
| Configuration   | `include/core/config.h`    | `.bridgerc` file                     |
| CLI             | `include/ui/cli/cli.h`     | Command line interface               |
