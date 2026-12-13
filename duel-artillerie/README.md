# Duel d'artillerie

Deux canons s'affrontent tour à tour sur un relief fait de colonnes de terre, et chaque tir creuse un cratère là où il tombe.
Chaque joueur règle l'angle, la puissance et l'obus (simple, à fragments ou foreur), pendant qu'un vent change à chaque tour.
Le premier qui perd ses trois points de vie a perdu ; l'adversaire peut être tenu par l'ordinateur.

## Construire

Il faut Jenga et un compilateur C++ (g++, clang ou Visual Studio). À la racine du dépôt :

    jenga build

## Lancer

    jenga run Tests & jenga run

Cela lance le programme console qui vérifie la logique (terrain, tirs, ordinateur) et affiche `TOUT PASSE`.

L'écran (la fenêtre du jeu) arrive en semaine 2 dans `ecran/`.

## Où est quoi

- `regles/` : la logique du jeu, sans fenêtre
- `test/` : le programme console qui vérifie la logique
- `ecran/` : la fenêtre (semaine 3)
- `docs/FICHE.md` : le projet en une page
- `EQUIPE.md` : qui s'occupe de quoi
- `journal/` : le journal de bord
