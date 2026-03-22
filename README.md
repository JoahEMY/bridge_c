# Bridge C Implementation

A complete text-based application of the game of Bridge in C. 
Developed as part of the "PdP" (Projet de Programmation) university module.

## Quick Start

```bash
# 1. Setup build directory
mkdir build && cd build

# 2. Configure build system
cmake ..

# 3. Source formatting (Run this if you edit the code)
make format

# 4. Compile the project
make

# 5. Run automated tests
ctest
```

## Running the Game

After compiling, you can start the interactive Bridge shell:

```bash
./bridge
```

Once inside the shell, you can type `help` for a list of commands. To see the advanced launch arguments (like AI time limits or skipping the welcome menu), you can run `./bridge -h`.

## Documentation

The project includes professional-grade documentation generated via Doxygen. It contains both a **User Manual** and a full **API Reference** for the source code.

To build the documentation locally:

```bash
cd build
make docs
```

Once generated, open `docs/html/index.html` in any web browser.

## References & State of the Art

* [PDP Course Projects Catalog](https://pdp-projects-20f056.pages.emi.u-bordeaux.fr/)
* [Labri PDP Course Materials](https://dept-info.labri.fr/~narbel/PdP/)
* [The αμ Search Algorithm for the Game of Bridge](https://www.lamsade.dauphine.fr/~cazenave/papers/AlphaMu.pdf)
* [A simulated Bridge Card Game using Python (by jyang001)](https://github.com/jyang001/Bridge-Card-Game)
* [Bridge Engine (by lorserker/ben)](https://github.com/lorserker/ben)
