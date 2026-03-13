# Documentation — Bridge in C

This directory contains the Doxygen configuration to generate the project's API documentation.

## Generating Documentation

The documentation is integrated with the CMake build system.

```bash
cd build
cmake ..
make docs
```

The HTML documentation is generated in `build/docs/html/`.
Open `build/docs/html/index.html` in a web browser.

## Module Structure

| Module | File | Description |
|---|---|---|
| Basic Types | `include/core/type.h` | Colors, directions, values |
| Cards | `include/core/card.h` | Card representation |
| Player | `include/core/player.h` | Hand and player state |
| Game Engine | `include/core/game.h` | Global state, tricks, turns |
| Bidding | `include/core/bidding.h` | Validation and contract |
| History | `include/core/history.h` | History writing |
| Configuration | `include/core/config.h` | `.bridgerc` file |
| CLI | `include/ui/cli/cli.h` | Command line interface |
