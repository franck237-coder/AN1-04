# Duel d'artillerie sur terrain creusable

## Le but

Deux amis, assis devant le même ordinateur, dirigent chacun un canon posé sur un relief de terre. À tour de rôle, chacun règle l'angle et la puissance de son tir, puis envoie un obus sur le canon de l'autre. Chaque obus creuse le terrain là où il tombe. Le but : toucher l'adversaire avant qu'il ne nous touche.

## Les règles

- Chaque canon a **3 points de vie**.
- On joue **chacun son tour**. À chaque tour, on choisit un obus (simple, à fragments ou foreur), un angle et une puissance.
- L'obus vole en suivant la **pesanteur** et un **vent qui change à chaque tour** : il faut viser en en tenant compte.
- Le terrain est fait de colonnes de terre. Là où l'obus explose, il creuse un **cratère** et rejette de la terre sur les bords.
- Un canon touché par une explosion perd **1 point de vie** (même si c'est son propre tir qui l'a touché).
- Si le sol s'effondre sous un canon, il **glisse** jusqu'à une place stable.
- Un obus qui sort du terrain est perdu : il ne creuse rien.
- Les trois obus : le **simple** fait un cratère ; celui **à fragments** fait un cratère et quatre petits éclats autour ; le **foreur** traverse le sol et éclate sous la surface.
- La partie est **toujours rejouable à l'identique** : avec la même graine et les mêmes tirs, on obtient exactement la même partie.

## La victoire

On gagne quand l'autre canon n'a plus de points de vie. Dès que la partie est finie, les tirs suivants sont ignorés : rien ne change.

## La défaite

On perd quand nos 3 points de vie sont partis. Si un tir fait tomber les deux canons à zéro en même temps, c'est le joueur qui a tiré qui perd.

## Le score

Chaque joueur a un score, qui part de 0. Il ne descend jamais sous 0. Il augmente et diminue ainsi :

- **Toucher le canon adverse : +10 points** (à chaque tir qui touche).
- **Se toucher soi-même : -5 points** (un tir trop court qui retombe sur son propre canon).
- **Gagner la partie : +20 points** de bonus pour le gagnant. Le perdant n'a pas de bonus, même s'il a le meilleur score.

Dans un même tir, on compte d'abord les gains, ensuite les pénalités, puis le bonus de victoire. Un tir qui touche les deux canons rapporte donc +10 puis -5, soit +5 au tireur.

Exemple : un joueur qui touche trois fois son adversaire et gagne la partie finit avec 3 × 10 + 20 = 50 points.

## La contrainte : « les obstacles sont posés par le joueur précédent »

Comment mon jeu la respecte :

Dans mon jeu, les obstacles sont les **reliefs** : les cratères et les petits tas de terre (les bourrelets) qui entourent chaque cratère. La seule façon de modifier le relief est de **tirer**. Donc, quand c'est mon tour, le terrain que je dois traverser avec mon obus est celui que l'adversaire m'a laissé avec son dernier tir. Et ce que je creuse et empile avec mon tir devient l'obstacle de mon adversaire.

Concrètement, dans le code :
- après chaque tir, la partie retient qui vient de tirer (`joueurQuiAPoseLesObstacles()`) ;
- rien d'autre ne change le relief : voir l'aperçu de la trajectoire ne le modifie pas, et le glissement d'un canon non plus ;
- le test vérifie ces trois points à chacune des dix étapes (seul exception : au tout premier tour, le relief de départ vient de la graine, donc personne ne l'a posé).
