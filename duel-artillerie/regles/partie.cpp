// =====================================================================================
//  partie.cpp  --  LES RÈGLES DU JEU : terrain, tirs, explosions, dégâts, tours
// =====================================================================================
//
//  RAPPEL DU REPÈRE : l'origine est en haut à gauche, x vers la droite, y vers le BAS.
//  "Monter" veut donc dire "faire diminuer y".
//
//  FORMULES PHYSIQUES UTILISÉES DANS CE FICHIER
//  ---------------------------------------------
//  Vitesse de départ d'un obus (angle θ en degrés, puissance P) :
//        v  = P × VITESSE_PAR_PUISSANCE                (px/s)
//        θ' = θ × π / 180                              (conversion degrés → radians)
//        vx =  v × cos(θ')                             (composante horizontale)
//        vy = -v × sin(θ')                             (composante verticale ; le "−" car y descend)
//
//  Mouvement pas à pas ("Euler semi-implicite"), à chaque pas de durée dt = 1/60 s :
//        vx ← vx + vent      × dt                      (le vent accélère horizontalement)
//        vy ← vy + PESANTEUR × dt                      (la pesanteur accélère vers le bas)
//        x  ← x  + vx × dt                             (on déplace avec la NOUVELLE vitesse)
//        y  ← y  + vy × dt
//
//  Distance entre deux points (théorème de Pythagore) :
//        distance = racine( (x2-x1)² + (y2-y1)² )
// =====================================================================================

#include "partie.hpp"

#include <cmath>    // sqrt (racine carrée), cos, sin
#include <cstring>  // memcpy (copier les octets d'un float pour l'empreinte)

// -------------------------------------------------------------------------------------
//  LE GÉNÉRATEUR DE HASARD (xorshift 32 bits)
// -------------------------------------------------------------------------------------
//  Principe : à partir d'un nombre (l'état), on le "mélange" avec des décalages de bits
//  et des "ou exclusif" (^). Toujours la même suite pour le même départ.

Hasard::Hasard(unsigned int graine) {
    // L'état ne doit jamais valoir 0 (le générateur resterait bloqué à 0 pour toujours).
    etat = (graine != 0) ? graine : 0x9E3779B9u;
}

unsigned int Hasard::suivant() {
    etat ^= etat << 13;   // on mélange l'état avec lui-même décalé de 13 bits vers la gauche
    etat ^= etat >> 17;   // puis décalé de 17 bits vers la droite
    etat ^= etat << 5;    // puis décalé de 5 bits vers la gauche
    return etat;
}

int Hasard::entre(int mini, int maxi) {
    // Le reste de la division (%) ramène le grand nombre dans l'intervalle voulu.
    // Il y a (maxi - mini + 1) valeurs possibles, de mini à maxi inclus.
    return mini + (int)(suivant() % (unsigned int)(maxi - mini + 1));
}

// -------------------------------------------------------------------------------------
//  OUTIL : rayon du cratère (et de l'explosion) selon l'obus
// -------------------------------------------------------------------------------------
static int rayonObus(const Obus& o) {
    if (o.estEclat) return 11;                 // un éclat : petit cratère
    if (o.type == OBUS_SIMPLE)    return 26;
    if (o.type == OBUS_FRAGMENTS) return 16;   // l'obus principal d'un tir à fragments
    if (o.type == OBUS_FOREUR)    return 32;
    return 20;
}

// -------------------------------------------------------------------------------------
//  CRÉATION DE LA PARTIE : relief, canons, premier vent
// -------------------------------------------------------------------------------------
//  Le générateur de hasard est initialisé avec la graine MÉLANGÉE (multipliée par une grande
//  constante) pour que deux graines voisines (42 et 43) donnent des parties très différentes.
//  ATTENTION : l'ORDRE des tirages au hasard ci-dessous ne doit jamais changer, sinon la même
//  graine donnerait un autre relief.
Partie::Partie(unsigned int g) : hasard(g * 2654435761u + 0x9E3779B9u) {
    graine = g;

    // --- 1. Le relief -----------------------------------------------------------------
    // On place des "points de contrôle" tous les 64 pixels, puis on relie les points
    // par des courbes douces.
    const int ESPACEMENT = 64;                              // distance entre deux points de contrôle
    const int NB_POINTS = LARGEUR / ESPACEMENT + 2;         // 1280/64 + 2 = 22 points
    int hauteursControle[NB_POINTS];

    // Le premier point est tiré au hasard ; chaque suivant = le précédent + un écart aléatoire
    // entre -70 et +70 (c'est une "marche aléatoire"), borné pour rester entre 300 et 560.
    hauteursControle[0] = hasard.entre(380, 520);
    for (int i = 1; i < NB_POINTS; i++) {
        hauteursControle[i] = bornerEntier(hauteursControle[i - 1] + hasard.entre(-70, 70), 300, 560);
    }

    // Entre deux points de contrôle on interpole avec la fonction "smoothstep" :
    //        t' = t² × (3 - 2t)         avec t qui va de 0 à 1 dans le segment
    // Elle vaut 0 en t=0, 1 en t=1, et sa pente est nulle aux deux bouts : le raccord
    // entre deux segments est lisse (pas d'angle vif).
    //        hauteur = A × (1 - t') + B × t'     (A et B : les deux points de contrôle voisins)
    for (int x = 0; x < LARGEUR; x++) {
        int i = x / ESPACEMENT;                                          // numéro du segment
        float t = (float)(x % ESPACEMENT) / (float)ESPACEMENT;           // position dans le segment (0 à 1)
        t = t * t * (3.0f - 2.0f * t);                                   // smoothstep
        sol[x] = (int)(hauteursControle[i] * (1.0f - t) + hauteursControle[i + 1] * t);
    }

    // --- 2. Les canons : un près de chaque bord, chacun sur un replat ---------------------
    float posX[2];
    posX[0] = (float)hasard.entre(110, 190);               // canon de gauche
    posX[1] = (float)(LARGEUR - hasard.entre(110, 190));   // canon de droite
    for (int i = 0; i < 2; i++) {
        int xi = (int)posX[i];
        int hauteurSol = sol[xi];
        // On aplatit 69 colonnes (de xi-34 à xi+34) pour que le canon ne démarre pas de travers.
        for (int dx = -34; dx <= 34; dx++) {
            sol[xi + dx] = hauteurSol;
        }
        canons[i].x = posX[i];
        canons[i].y = (float)hauteurSol;
        canons[i].angle = (i == 0) ? 45 : 135;   // le canon 0 vise vers la droite, le 1 vers la gauche
    }

    // --- 3. Le premier vent : un multiple de 10 entre -60 et +60 px/s² --------------------
    vent = hasard.entre(-6, 6) * 10;

    versionSol = 1;
}

// -------------------------------------------------------------------------------------
//  PETITES QUESTIONS SUR L'ÉTAT
// -------------------------------------------------------------------------------------
int Partie::ySurface(int x) const {
    return sol[bornerEntier(x, 0, LARGEUR - 1)];
}

// Le pivot du tube : le canon du joueur 0 regarde à droite, celui du joueur 1 à gauche.
// La tourelle du dessin est un peu en arrière du centre, d'où le décalage de PIVOT_DECALAGE_X
// du côté opposé au sens du tir.
//        sens = +1 (joueur 0, vers la droite)  ou  -1 (joueur 1, vers la gauche)
//        pivot.x = x_canon - sens × PIVOT_DECALAGE_X
//        pivot.y = y_sol  - PIVOT_HAUTEUR           (on monte, donc on SOUSTRAIT)
Point Partie::pivot(int joueur) const {
    float sens = (joueur == 0) ? 1.0f : -1.0f;
    Point p;
    p.x = canons[joueur].x - sens * PIVOT_DECALAGE_X;
    p.y = canons[joueur].y - PIVOT_HAUTEUR;
    return p;
}

// La bouche du canon = le pivot + un déplacement de LONGUEUR_TUBE dans la direction du tube.
//        angleRad = angle × π / 180
//        bouche.x = pivot.x + LONGUEUR_TUBE × cos(angleRad)
//        bouche.y = pivot.y - LONGUEUR_TUBE × sin(angleRad)      (le "−" : y descend)
Point Partie::bouche(int joueur) const {
    Point p = pivot(joueur);
    float angleRad = canons[joueur].angle * PI / 180.0f;
    Point b;
    b.x = p.x + std::cos(angleRad) * LONGUEUR_TUBE;
    b.y = p.y - std::sin(angleRad) * LONGUEUR_TUBE;
    return b;
}

// Fabrique l'obus que tirerait le joueur avec ses réglages actuels (voir les formules en haut).
Obus Partie::creerObus(int joueur) const {
    const Canon& c = canons[joueur];
    float angleRad = c.angle * PI / 180.0f;
    float vitesse = c.puissance * VITESSE_PAR_PUISSANCE;     // v = P × 6,5
    Point b = bouche(joueur);

    Obus o;
    o.x = b.x;
    o.y = b.y;
    o.vx = std::cos(angleRad) * vitesse;        //  vx =  v × cos θ
    o.vy = -std::sin(angleRad) * vitesse;       //  vy = -v × sin θ
    o.type = c.obus;
    o.proprietaire = joueur;
    return o;
}

// Aperçu de la trajectoire : on fait voler un obus VIRTUEL avec EXACTEMENT les mêmes
// formules que le vrai tir, mais sans tester les collisions, et on note ses positions.
int Partie::apercu(Point points[], int nombre) const {
    Obus o = creerObus(joueurCourant);
    for (int k = 0; k < nombre; k++) {
        o.vx = o.vx + vent * PAS_DE_TEMPS;          // vx ← vx + vent × dt
        o.vy = o.vy + PESANTEUR * PAS_DE_TEMPS;     // vy ← vy + g × dt
        o.x = o.x + o.vx * PAS_DE_TEMPS;            // x  ← x + vx × dt
        o.y = o.y + o.vy * PAS_DE_TEMPS;            // y  ← y + vy × dt
        points[k].x = o.x;
        points[k].y = o.y;
    }
    return nombre;
}

// -------------------------------------------------------------------------------------
//  LE CŒUR : UN PAS DE TEMPS
// -------------------------------------------------------------------------------------
void Partie::avancer(const Commande& commande) {
    nbEvenements = 0;     // on vide la liste des messages du pas précédent
    nbPas++;

    if (phase == PHASE_VISER) {
        viser(commande);
    } else if (phase == PHASE_VOL) {
        avancerObus();
        if (nbObus == 0) {                      // plus aucun obus en l'air : on passe à la suite
            phase = PHASE_STABILISATION;
            pasStabilisation = 0;
        }
    } else if (phase == PHASE_STABILISATION) {
        pasStabilisation++;
        // stabiliser() renvoie "faux" quand plus rien ne bouge.
        // Le 600 est un garde-fou : au bout de 600 pas (10 s) on s'arrête de toute façon.
        if (!stabiliser() || pasStabilisation > 600) {
            finDeTour();
        }
    }
    // PHASE_FIN : la partie est terminée, il n'y a plus rien à faire.
}

// PHASE "VISER" : le joueur courant règle son tir.
// Les réglages ne s'appliquent que tous les 3 pas (angle) ou 2 pas (puissance) quand la touche
// est maintenue : c'est la partie qui décide du rythme (et non le clavier), ce qui garde la
// partie reproductible.
//        angle : +1 degré tous les 3 pas  =  20 degrés par seconde
//        puissance : +1 tous les 2 pas   =  30 points par seconde
void Partie::viser(const Commande& commande) {
    Canon& c = canons[joueurCourant];

    if (commande.choixObus >= 0 && commande.choixObus <= 2) {
        c.obus = commande.choixObus;
    }
    if (commande.changerAngle != 0 && nbPas % 3 == 0) {
        int sens = (commande.changerAngle > 0) ? 1 : -1;
        c.angle = bornerEntier(c.angle + sens, 0, 180);
    }
    if (commande.changerPuissance != 0 && nbPas % 2 == 0) {
        int sens = (commande.changerPuissance > 0) ? 1 : -1;
        c.puissance = bornerEntier(c.puissance + sens, PUISSANCE_MIN, PUISSANCE_MAX);
    }
    if (commande.tirer) {
        tirer();
    }
}

// Le tir : un obus naît à la bouche du canon.
void Partie::tirer() {
    const Canon& c = canons[joueurCourant];

    if (nbObus < MAX_OBUS) {
        obus[nbObus] = creerObus(joueurCourant);
        nbObus++;
    }

    // On mémorise tout ce dont l'ordinateur aura besoin pour apprendre de ce tir.
    dernierTir = DernierTir();
    dernierTir.joueur = joueurCourant;
    dernierTir.angle = c.angle;
    dernierTir.puissance = c.puissance;
    dernierTir.obus = c.obus;
    dernierTir.vent = (float)vent;
    dernierTir.xTireur = c.x;

    nbTirs++;
    dejaTouche[0] = false;      // nouveau tir : personne n'a encore été touché
    dejaTouche[1] = false;

    Point b = bouche(joueurCourant);
    ajouterEvenement(EV_TIR, b.x, b.y, (float)c.angle, joueurCourant, c.obus);

    phase = PHASE_VOL;
}

// Ajoute un message pour l'affichage (s'il reste de la place dans la liste).
void Partie::ajouterEvenement(int genre, float x, float y, float rayon, int joueur, int typeObus) {
    if (nbEvenements >= MAX_EVENEMENTS) return;
    Evenement& e = evenements[nbEvenements];
    e.genre = genre;
    e.x = x;
    e.y = y;
    e.rayon = rayon;
    e.joueur = joueur;
    e.obus = typeObus;
    nbEvenements++;
}

// -------------------------------------------------------------------------------------
//  LE VOL DES OBUS
// -------------------------------------------------------------------------------------
// On fait avancer chaque obus d'un pas. Les éclats créés pendant ce pas sont mis de côté
// dans "nouveaux" et ajoutés à la fin (on ne modifie pas la liste pendant qu'on la parcourt).
void Partie::avancerObus() {
    Obus nouveaux[MAX_OBUS];
    int nbNouveaux = 0;

    for (int i = 0; i < nbObus; i++) {
        avancerUnObus(obus[i], nouveaux, nbNouveaux);
    }

    // On "compacte" la liste : on ne garde que les obus encore vivants, en les tassant au début.
    int j = 0;
    for (int i = 0; i < nbObus; i++) {
        if (obus[i].vivant) {
            obus[j] = obus[i];
            j++;
        }
    }
    nbObus = j;

    // On ajoute les nouveaux obus (les éclats).
    for (int k = 0; k < nbNouveaux; k++) {
        if (nbObus < MAX_OBUS) {
            obus[nbObus] = nouveaux[k];
            nbObus++;
        }
    }
}

void Partie::avancerUnObus(Obus& o, Obus nouveaux[], int& nbNouveaux) {

    // ----- Cas 1 : le foreur est déjà dans la terre ---------------------------------------
    // Sous terre : ni pesanteur ni vent, il file en LIGNE DROITE à vitesse constante.
    //        distance parcourue à chaque pas = VITESSE_FOREUR × dt  (≈ 4,3 px)
    // Il explose quand : il a parcouru PROFONDEUR_FOREUR (70 px), ou il ressort à l'air libre,
    // ou il atteint un bord de l'écran.
    if (o.estSousTerre) {
        o.x = o.x + o.vx * PAS_DE_TEMPS;
        o.y = o.y + o.vy * PAS_DE_TEMPS;
        o.distanceSousTerre = o.distanceSousTerre + VITESSE_FOREUR * PAS_DE_TEMPS;

        bool horsLimites = (o.x < 1.0f) || (o.x > LARGEUR - 2) || (o.y >= HAUTEUR - 2);
        bool ressortiALAir = (o.distanceSousTerre > 10.0f) && (o.y < ySurface((int)o.x) - 1);

        if (horsLimites || ressortiALAir || o.distanceSousTerre >= PROFONDEUR_FOREUR) {
            o.x = bornerReel(o.x, 1.0f, (float)(LARGEUR - 2));
            o.y = minReel(o.y, (float)(HAUTEUR - 2));
            exploser(o.x, o.y, rayonObus(o), o.proprietaire);
            o.vivant = false;
        }
        return;
    }

    // ----- Cas 2 : l'obus vole dans l'air ----------------------------------------------------
    // Euler semi-implicite (voir les formules en haut du fichier).
    o.vx = o.vx + vent * PAS_DE_TEMPS;
    o.vy = o.vy + PESANTEUR * PAS_DE_TEMPS;
    o.x = o.x + o.vx * PAS_DE_TEMPS;
    o.y = o.y + o.vy * PAS_DE_TEMPS;

    // a) Sorti du terrain par un côté : l'obus est perdu.
    if (o.x < 0.0f || o.x >= LARGEUR) {
        if (!o.estEclat && !dernierTir.valide) {
            dernierTir.xImpact = o.x;
            dernierTir.valide = true;
        }
        ajouterEvenement(EV_RATE, bornerReel(o.x, 0.0f, (float)(LARGEUR - 1)), o.y, 0.0f, o.proprietaire, o.type);
        o.vivant = false;
        return;
    }

    // b) Coup direct sur un canon : distance entre l'obus et le "cœur" du canon.
    //        distance² = (x_obus - x_canon)² + (y_obus - y_coeur)²
    //    On compare les carrés (pas besoin de racine carrée) avec (rayon)².
    for (int i = 0; i < 2; i++) {
        float dx = o.x - canons[i].x;
        float dy = o.y - (canons[i].y - CIBLE_HAUTEUR);
        float rayonDirect = CIBLE_RAYON - 6.0f;
        if (dx * dx + dy * dy < rayonDirect * rayonDirect) {
            impact(o, nouveaux, nbNouveaux);
            return;
        }
    }

    // c) L'obus est entré dans la terre ? (y plus grand que la surface = plus BAS que la surface)
    if (o.y >= ySurface((int)o.x)) {
        impact(o, nouveaux, nbNouveaux);
    }
}

// -------------------------------------------------------------------------------------
//  L'IMPACT
// -------------------------------------------------------------------------------------
void Partie::impact(Obus& o, Obus nouveaux[], int& nbNouveaux) {

    // On mémorise où est tombé le premier obus principal (les éclats ne comptent pas).
    if (!o.estEclat && !dernierTir.valide) {
        dernierTir.xImpact = o.x;
        dernierTir.valide = true;
    }

    // ----- Le foreur ne explose pas tout de suite : il s'enfonce ---------------------------
    if (o.type == OBUS_FOREUR && !o.estEclat) {
        // On garde la DIRECTION de sa vitesse mais on impose la vitesse VITESSE_FOREUR :
        //        v = racine(vx² + vy²)            (vitesse actuelle)
        //        (vx, vy) ← (vx, vy) / v × VITESSE_FOREUR
        float vitesse = std::sqrt(o.vx * o.vx + o.vy * o.vy);
        if (vitesse < 0.001f) vitesse = 1.0f;      // sécurité : jamais de division par zéro
        o.vx = o.vx / vitesse * VITESSE_FOREUR;
        o.vy = o.vy / vitesse * VITESSE_FOREUR;
        o.estSousTerre = true;
        ajouterEvenement(EV_FORAGE, o.x, o.y, 0.0f, o.proprietaire, o.type);
        return;
    }

    // ----- Les autres obus explosent à la surface -----------------------------------------
    float yExplosion = minReel(o.y, (float)ySurface((int)o.x));
    exploser(o.x, yExplosion, rayonObus(o), o.proprietaire);

    // ----- L'obus à fragments libère sept éclats, en éventail -------------------------------
    // Les vitesses sont lues dans une table FIXE (pas de hasard) : c'est ce qui garde le jeu
    // reproductible.  Les éclats partent vers le haut (vy < 0) puis retombent.
    if (o.type == OBUS_FRAGMENTS && !o.estEclat) {
        static const float EVENTAIL_VX[7] = { -150.0f, -100.0f, -50.0f,    0.0f,   50.0f,  100.0f,  150.0f };
        static const float EVENTAIL_VY[7] = { -190.0f, -240.0f, -270.0f, -290.0f, -270.0f, -240.0f, -190.0f };
        for (int k = 0; k < 7; k++) {
            if (nbNouveaux >= MAX_OBUS) break;
            Obus eclat;
            eclat.x = o.x;
            eclat.y = yExplosion - 8.0f;          // un peu au-dessus du point d'impact
            eclat.vx = EVENTAIL_VX[k];
            eclat.vy = EVENTAIL_VY[k];
            eclat.type = OBUS_FRAGMENTS;
            eclat.estEclat = true;
            eclat.proprietaire = o.proprietaire;
            nouveaux[nbNouveaux] = eclat;
            nbNouveaux++;
        }
    }
    o.vivant = false;
}

// -------------------------------------------------------------------------------------
//  L'EXPLOSION : cratère + dégâts
// -------------------------------------------------------------------------------------
void Partie::exploser(float x, float y, int rayon, int proprietaire) {
    creuser(x, y, rayon);                                            // 1. le terrain
    ajouterEvenement(EV_EXPLOSION, x, y, (float)rayon, proprietaire, OBUS_SIMPLE);   // 2. l'affichage

    // 3. Les dégâts.  Un canon est touché si le centre de l'explosion est assez près de son "cœur" :
    //        distance(coeur, explosion) <= rayon_explosion + CIBLE_RAYON
    //    Règle de jeu : un canon perd AU PLUS 1 vie par tir (sinon un obus à fragments, avec ses
    //    huit explosions, pourrait en retirer plusieurs d'un coup).
    for (int i = 0; i < 2; i++) {
        float dx = canons[i].x - x;
        float dy = (canons[i].y - CIBLE_HAUTEUR) - y;
        float distance = std::sqrt(dx * dx + dy * dy);
        if (distance <= rayon + CIBLE_RAYON && !dejaTouche[i]) {
            dejaTouche[i] = true;
            canons[i].vies = canons[i].vies - 1;
            ajouterEvenement(EV_TOUCHE, canons[i].x, canons[i].y - CIBLE_HAUTEUR, 0.0f, i, OBUS_SIMPLE);
        }
    }
}

// -------------------------------------------------------------------------------------
//  LE CRATÈRE
// -------------------------------------------------------------------------------------
//  On retire un disque de terre de centre (cx, cy) et de rayon R.
//  Pour CHAQUE colonne xi du disque :
//     dx   = xi - cx                         (écart horizontal au centre)
//     d    = racine( R² - dx² )              (demi-hauteur du disque dans cette colonne)
//     Le disque occupe verticalement l'intervalle [ cy - d ; cy + d ].
//     La terre commence à la surface "yTerre" = sol[xi] et descend vers le bas.
//     La partie du disque qui contient VRAIMENT de la terre est [ haut ; bas ] avec
//        haut = le plus grand de ( yTerre ; cy - d )
//        bas  = cy + d
//     Si bas > haut : on a retiré (bas - haut) pixels de terre, et la surface DESCEND d'autant :
//        sol[xi] ← sol[xi] + (bas - haut)
//  Cas particulier : une explosion ENTERRÉE (disque entièrement sous la surface) retire 2d pixels :
//  la surface s'effondre de 2d, comme si le sable retombait dans la cavité.
void Partie::creuser(float cx, float cy, int rayon) {
    int gauche = maxEntier(0, (int)cx - rayon);
    int droite = minEntier(LARGEUR - 1, (int)cx + rayon);

    for (int xi = gauche; xi <= droite; xi++) {
        float dx = (float)xi - cx;
        float d2 = (float)(rayon * rayon) - dx * dx;      // R² - dx²
        if (d2 <= 0.0f) continue;                         // cette colonne est hors du disque

        float d = std::sqrt(d2);                          // demi-hauteur du disque
        float yTerre = (float)sol[xi];
        float haut = maxReel(yTerre, cy - d);
        float bas = cy + d;

        if (bas > haut) {
            // +0,5 : on arrondit au pixel le plus proche. Le plafond HAUTEUR-4 laisse
            // un "socle" de 4 pixels qu'on ne peut jamais creuser.
            sol[xi] = minEntier(HAUTEUR - 4, sol[xi] + (int)(bas - haut + 0.5f));
        }
    }
    versionSol++;     // prévient l'affichage qu'il doit redessiner le terrain
}

// -------------------------------------------------------------------------------------
//  LA STABILISATION : les canons tombent, puis glissent
// -------------------------------------------------------------------------------------
//  yAppui : le canon repose sur toutes les colonnes de (x - 22) à (x + 22).  Il est porté
//  par la surface la PLUS HAUTE, c'est-à-dire la plus PETITE valeur de sol[] (rappel : y vers le bas).
int Partie::yAppui(const Canon& c) const {
    int xi = (int)c.x;
    int appui = HAUTEUR;
    for (int dx = -DEMI_LARGEUR_APPUI; dx <= DEMI_LARGEUR_APPUI; dx++) {
        appui = minEntier(appui, ySurface(xi + dx));
    }
    return appui;
}

//  Renvoie "vrai" si quelque chose a bougé pendant ce pas.
//  Pour chaque canon :
//   1. s'il est AU-DESSUS de son appui (plus porté) : il tombe de 3 px par pas ;
//   2. s'il est EN DESSOUS de son appui (après un glissement vers un point plus haut) : il remonte ;
//   3. sinon il est posé. Si la pente est trop raide il glisse de 1 px par pas vers le bas de la pente :
//          pente = | sol(x-22) - sol(x+22) |   (écart de hauteur entre ses deux extrémités)
//          si pente > 14 px  →  il glisse du côté où le sol est le plus bas (plus grand y).
bool Partie::stabiliser() {
    bool aBouge = false;

    for (int i = 0; i < 2; i++) {
        Canon& c = canons[i];
        int appui = yAppui(c);

        if (c.y < (float)appui - 0.5f) {                       // 1. chute
            c.y = minReel(c.y + 3.0f, (float)appui);
            aBouge = true;
            continue;
        }
        if (c.y > (float)appui + 0.5f) {                       // 2. remontée
            c.y = maxReel(c.y - 3.0f, (float)appui);
            aBouge = true;
            continue;
        }
        c.y = (float)appui;                                    // 3. posé

        int xi = (int)c.x;
        int solGauche = ySurface(xi - DEMI_LARGEUR_APPUI);
        int solDroite = ySurface(xi + DEMI_LARGEUR_APPUI);
        if (absoluEntier(solGauche - solDroite) > 14) {
            // Si le sol de gauche est plus BAS (valeur plus grande), on glisse vers la gauche (-1).
            float nouveauX = c.x + ((solGauche > solDroite) ? -1.0f : 1.0f);
            if (nouveauX >= 40.0f && nouveauX <= (float)(LARGEUR - 40)) {   // on reste dans l'écran
                c.x = nouveauX;
                aBouge = true;
            }
        }
    }
    return aBouge;
}

// -------------------------------------------------------------------------------------
//  FIN DE TOUR : victoire, ou joueur suivant + nouveau vent
// -------------------------------------------------------------------------------------
void Partie::finDeTour() {
    bool mort0 = (canons[0].vies <= 0);
    bool mort1 = (canons[1].vies <= 0);

    if (mort0 || mort1) {
        phase = PHASE_FIN;
        if (mort0 && mort1) gagnant = -1;       // les deux détruits : égalité
        else if (mort0)     gagnant = 1;
        else                gagnant = 0;
        return;
    }

    joueurCourant = 1 - joueurCourant;          // 0 devient 1, et 1 devient 0
    vent = hasard.entre(-6, 6) * 10;            // un nouveau vent : -60, -50, ..., 0, ..., +60
    phase = PHASE_VISER;
}

// -------------------------------------------------------------------------------------
//  L'EMPREINTE : un nombre qui résume TOUT l'état de la partie
// -------------------------------------------------------------------------------------
//  Algorithme "FNV-1a" 32 bits : on part d'une valeur fixe ; pour chaque octet de l'état,
//        h ← h OU-EXCLUSIF octet
//        h ← h × 16777619
//  Si un seul détail de la partie change (même un centième de pixel), l'empreinte change.
static void melanger(unsigned int& h, unsigned int valeur) {
    for (int k = 0; k < 4; k++) {                          // un entier de 32 bits = 4 octets
        h = h ^ ((valeur >> (8 * k)) & 0xFF);              // on isole l'octet numéro k
        h = h * 16777619u;
    }
}
static void melangerEntier(unsigned int& h, int v) {
    melanger(h, (unsigned int)v);
}
static void melangerReel(unsigned int& h, float v) {
    // On copie les OCTETS du nombre à virgule : deux flottants presque égaux mais différents
    // donnent des empreintes différentes (on veut une identité parfaite).
    unsigned int octets;
    std::memcpy(&octets, &v, sizeof(octets));
    melanger(h, octets);
}

unsigned int Partie::empreinte() const {
    unsigned int h = 2166136261u;               // valeur de départ imposée par l'algorithme FNV-1a

    melangerEntier(h, nbPas);
    melangerEntier(h, (int)phase);
    melangerEntier(h, joueurCourant);
    melangerEntier(h, gagnant);
    melangerEntier(h, vent);
    melanger(h, hasard.etat);

    for (int x = 0; x < LARGEUR; x++) {
        melangerEntier(h, sol[x]);
    }
    for (int i = 0; i < 2; i++) {
        melangerReel(h, canons[i].x);
        melangerReel(h, canons[i].y);
        melangerEntier(h, canons[i].angle);
        melangerEntier(h, canons[i].puissance);
        melangerEntier(h, canons[i].vies);
        melangerEntier(h, canons[i].obus);
    }
    for (int i = 0; i < nbObus; i++) {
        melangerReel(h, obus[i].x);
        melangerReel(h, obus[i].y);
        melangerReel(h, obus[i].vx);
        melangerReel(h, obus[i].vy);
        melangerEntier(h, obus[i].type);
        melangerEntier(h, obus[i].estSousTerre ? 1 : 0);
    }
    return h;
}
