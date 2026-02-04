# LE BRIDGE EN C

## infos utiles

lien du site de pdp :
https://pdp-projects-20f056.pages.emi.u-bordeaux.fr/

lien du cours ( name : pdp / password : pdp):
https://dept-info.labri.fr/~narbel/PdP/

### État de l'art
The αμ Search Algorithm for the Game of Bridge
https://www.lamsade.dauphine.fr/~cazenave/papers/AlphaMu.pdf

A simulated Bridge Card Game using Python
https://github.com/jyang001/Bridge-Card-Game

Bridge Engine
https://github.com/lorserker/ben

## Lancement du projet

```bash
# 1. Création du dossier
mkdir build && cd build

# 2. Configuration (génère les Makefiles dans build/)
cmake ..

# 2.5 Formatage si il y a eu des modifications
make format

# 3. Compilation 
make

# 4. Lancement des tests (F6)
ctest
```