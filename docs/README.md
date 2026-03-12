# Documentation — Bridge en C

Ce répertoire contient la configuration Doxygen pour générer la documentation
de l'API du projet.

## Générer la documentation

```bash
# Depuis la racine du projet
doxygen docs/Doxyfile
```

La documentation HTML est générée dans `docs/generated/html/`.
Ouvrir `docs/generated/html/index.html` dans un navigateur.

## Structure des modules

| Module | Fichier | Description |
|---|---|---|
| Types de base | `include/core/type.h` | Couleurs, directions, valeurs |
| Cartes | `include/core/card.h` | Représentation d'une carte |
| Joueur | `include/core/player.h` | Main et état d'un joueur |
| Moteur de jeu | `include/core/game.h` | État global, pli, tour |
| Enchères | `include/core/bidding.h` | Validation et contrat (F37) |
| Historique | `include/core/history.h` | Écriture F25 |
| Config | `include/core/config.h` | Fichier `.bridgerc` |
| CLI | `include/ui/cli/cli.h` | Interface ligne de commande |
