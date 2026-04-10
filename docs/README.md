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

| Module         | File                           | Description                          |
|----------------|--------------------------------|--------------------------------------|
| Basic Types    | `include/core/type.h`          | Colors, directions, values           |
| Cards          | `include/core/card.h`          | Card representation                  |
| Player         | `include/core/player.h`        | Hand and player state                |
| Game Engine    | `include/core/game.h`          | Global state, tricks, turns          |
| Bidding        | `include/core/bidding.h`       | Validation and contract              |
| History        | `include/core/history.h`       | History writing                      |
| Save & Load    | `include/core/save.h`          | F25 file parsing and generation      |
| Formatting     | `include/core/format.h`        | Standard outputs (diagrams, strings) |
| Random         | `include/core/random.h`        | Card shuffling (Fisher-Yates)        |
| Sort           | `include/core/sort.h`          | Card sorting utilities               |
| AI             | `include/ai/`                  | Bots and solvers (see main_page.md)  |
| Network        | `include/network/`             | Multiplayer server and client        |
| Configuration  | `include/ui/utils/config.h`    | App settings and verbose modes       |
| CLI            | `include/ui/cli/cli.h`         | Command line interface               |
| CLI Commands   | `include/ui/cli/command.h`     | Command execution (new, play, ...)   |
| Utils          | `include/ui/utils/utils.h`     | Parsers and UI helpers               |
| GUI            | `include/ui/gui/gui.h`         | GTK4 graphical interface             |
