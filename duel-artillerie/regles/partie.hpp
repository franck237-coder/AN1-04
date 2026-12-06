// =====================================================================================
//  partie.hpp  --  LES RÈGLES DU JEU (sans aucune dépendance à SFML)
// =====================================================================================
//
//  Ce fichier décrit TOUT ce qui compose une partie : le terrain, les deux canons,
//  les obus en vol, le vent, etc.  Il ne dessine rien et ne joue aucun son.
//
//  IDÉE CLÉ : la partie avance par petits "pas de temps" identiques de 1/60 seconde.
//  À chaque pas, on appelle  partie.avancer(commande).  Avec la même graine et les mêmes
//  commandes, on obtient TOUJOURS exactement la même partie (c'est le "déterminisme").
//
//  TYPES UTILISÉS (volontairement très simples) :
//     int           : nombre entier             (ex. 42, -3)
//     float         : nombre à virgule          (ex. 3.14f)
//     bool          : vrai (true) ou faux (false)
//     unsigned int  : entier positif sur 32 bits (sert au hasard et à l'empreinte)
//     tableau[N]    : N cases de même type      (ex. int sol[1280])
//
//  REPÈRE DE L'ÉCRAN :
//     - l'origine (0,0) est EN HAUT À GAUCHE ;
//     - x augmente vers la DROITE ;
//     - y augmente vers le BAS   (donc "monter" = faire DIMINUER y !).
//
//  UNITÉS : distances en pixels, vitesses en pixels par seconde (px/s),
//           accélérations en pixels par seconde au carré (px/s²).
// =====================================================================================
#pragma once

// -------------------------------------------------------------------------------------
//  1. CONSTANTES DU MONDE  (on peut les modifier pour expérimenter)
// -------------------------------------------------------------------------------------
const int   LARGEUR = 1280;             // largeur du monde en pixels = nombre de colonnes de terre
const int   HAUTEUR = 720;              // hauteur du monde en pixels
const float PAS_DE_TEMPS = 1.0f / 60.0f;  // durée d'un pas de simulation : 1/60 s  (≈ 0,0167 s)

// --- Physique du tir -----------------------------------------------------------------
//  L'obus subit une accélération vers le bas (pesanteur) et une accélération horizontale (vent).
const float PESANTEUR = 400.0f;         // px/s²  (vers le bas, donc +y)
//  Vitesse de départ de l'obus :   v = puissance × VITESSE_PAR_PUISSANCE
//  (puissance 100  →  v = 650 px/s)
const float VITESSE_PAR_PUISSANCE = 6.5f;
const float PI = 3.14159265f;           // π, pour convertir les degrés en radians

// --- Règles du jeu -------------------------------------------------------------------
const int VIES_DEPART   = 3;            // points de vie de chaque canon
const int PUISSANCE_MIN = 5;
const int PUISSANCE_MAX = 100;

// --- Géométrie d'un canon (en pixels) ------------------------------------------------
const int   DEMI_LARGEUR_APPUI = 22;    // le canon repose sur les colonnes de x-22 à x+22
const float PIVOT_DECALAGE_X   = 14.0f; // le pivot du tube est décalé de 14 px par rapport au centre
const float PIVOT_HAUTEUR      = 44.0f; // le pivot est 44 px AU-DESSUS du sol
const float LONGUEUR_TUBE      = 46.0f; // longueur du tube : l'obus naît au bout
const float CIBLE_HAUTEUR      = 24.0f; // le "cœur" du canon (zone touchable) est 24 px au-dessus du sol
const float CIBLE_RAYON        = 26.0f; // rayon de la zone touchable

// --- Obus foreur (traverse la terre avant d'exploser) ---------------------------------
const float VITESSE_FOREUR     = 260.0f; // vitesse sous terre en px/s
const float PROFONDEUR_FOREUR  = 70.0f;  // distance parcourue sous terre avant l'explosion, en px

// --- Tailles maximales des tableaux (on n'utilise pas de listes qui grandissent) ------
const int MAX_OBUS       = 16;   // au plus 1 obus + 7 éclats en même temps (16 = large marge)
const int MAX_EVENEMENTS = 64;   // messages envoyés à l'affichage pendant UN seul pas

// -------------------------------------------------------------------------------------
//  2. PETITS OUTILS MATHÉMATIQUES (fonctions simples)
// -------------------------------------------------------------------------------------
//  Valeur absolue :  |v| = v si v ≥ 0, sinon -v
inline float absolu(float v)     { return v < 0.0f ? -v : v; }
inline int   absoluEntier(int v) { return v < 0 ? -v : v; }

//  "Borner" = forcer une valeur à rester entre un minimum et un maximum.
inline int   bornerEntier(int v, int mini, int maxi)         { return v < mini ? mini : (v > maxi ? maxi : v); }
inline float bornerReel(float v, float mini, float maxi)     { return v < mini ? mini : (v > maxi ? maxi : v); }
inline int   minEntier(int a, int b)       { return a < b ? a : b; }
inline int   maxEntier(int a, int b)       { return a > b ? a : b; }
inline float minReel(float a, float b)     { return a < b ? a : b; }
inline float maxReel(float a, float b)     { return a > b ? a : b; }

// -------------------------------------------------------------------------------------
//  3. LES TYPES (énumérations et structures)
// -------------------------------------------------------------------------------------

// Les trois sortes d'obus.  On les stocke dans un simple "int" (0, 1 ou 2).
enum TypeObus {
    OBUS_SIMPLE    = 0,   // explose à l'impact
    OBUS_FRAGMENTS = 1,   // à l'impact, libère 7 éclats qui retombent et explosent à leur tour
    OBUS_FOREUR    = 2    // s'enfonce dans le sol, le traverse, puis explose sous terre
};

// Les étapes successives d'un tour de jeu.
enum Phase {
    PHASE_VISER,          // le joueur règle angle / puissance / obus, puis tire
    PHASE_VOL,            // les obus volent, explosent, creusent le terrain
    PHASE_STABILISATION,  // les canons tombent / glissent si le sol a disparu sous eux
    PHASE_FIN             // un canon n'a plus de vie : partie terminée
};

// Les messages que la partie envoie à l'affichage (pour les sons et les particules).
enum GenreEvenement {
    EV_TIR,        // un canon vient de tirer
    EV_EXPLOSION,  // une explosion a eu lieu
    EV_FORAGE,     // un foreur s'enfonce dans la terre
    EV_TOUCHE,     // un canon vient de perdre un point de vie
    EV_RATE        // un obus est sorti du terrain
};

// Un point du plan (position en pixels).
struct Point {
    float x;
    float y;
};

// Ce que "pressent" le joueur (ou l'ordinateur) pendant UN pas de temps.
// C'est la SEULE porte d'entrée du monde extérieur dans la partie.
struct Commande {
    int  changerAngle    = 0;      // +1 : l'angle augmente   -1 : il diminue   0 : rien
    int  changerPuissance = 0;     // +1 : la puissance augmente, -1 : elle diminue
    int  choixObus       = -1;     // 0, 1 ou 2 pour choisir un obus ; -1 = ne rien changer
    bool tirer           = false;  // vrai : on tire
};

// Générateur de hasard maison (algorithme "xorshift 32 bits").
// À partir d'un même état de départ, il donne toujours la même suite de nombres.
struct Hasard {
    unsigned int etat;                       // l'état interne (ne doit jamais valoir 0)
    Hasard(unsigned int graine = 1);         // construit le générateur à partir d'une graine
    unsigned int suivant();                  // renvoie le nombre suivant de la suite
    int entre(int mini, int maxi);           // entier au hasard entre mini et maxi (inclus)
};

// Un canon.
struct Canon {
    float x = 0.0f;        // position horizontale (centre de la base)
    float y = 0.0f;        // hauteur du SOL sous le canon (là où il pose ses chenilles)
    int   angle = 45;      // en degrés : 0 = vers la droite, 90 = vers le haut, 180 = vers la gauche
    int   puissance = 60;  // de PUISSANCE_MIN à PUISSANCE_MAX
    int   vies = VIES_DEPART;
    int   obus = OBUS_SIMPLE;  // l'obus actuellement choisi (voir TypeObus)
};

// Un obus en vol.
struct Obus {
    float x = 0.0f, y = 0.0f;        // position
    float vx = 0.0f, vy = 0.0f;      // vitesse (px/s) : vx horizontale, vy verticale (vy > 0 = vers le bas)
    int   type = OBUS_SIMPLE;        // OBUS_SIMPLE, OBUS_FRAGMENTS ou OBUS_FOREUR
    bool  estEclat = false;          // vrai si c'est un éclat issu d'un obus à fragments
    bool  estSousTerre = false;      // vrai si c'est un foreur déjà enfoncé dans le sol
    bool  vivant = true;             // faux : l'obus a disparu (on le retire de la liste)
    float distanceSousTerre = 0.0f;  // chemin déjà parcouru sous terre (px)
    int   proprietaire = 0;          // numéro du joueur qui a tiré (0 ou 1)
};

// Un message pour l'affichage.
struct Evenement {
    int   genre;     // un GenreEvenement
    float x, y;      // où ça se passe
    float rayon;     // taille de l'explosion (pour EV_EXPLOSION), angle du tube (pour EV_TIR)
    int   joueur;    // quel joueur est concerné
    int   obus;      // quel type d'obus
};

// Mémoire du dernier tir (utile à l'ordinateur pour se corriger).
struct DernierTir {
    int   joueur = -1;        // qui a tiré
    int   angle = 0;          // avec quel angle
    int   puissance = 0;      // avec quelle puissance
    int   obus = OBUS_SIMPLE; // quel obus
    float vent = 0.0f;        // quel vent soufflait
    float xTireur = 0.0f;     // d'où (x du canon qui a tiré)
    float xImpact = 0.0f;     // où le premier obus est retombé (x)
    bool  valide = false;     // vrai dès que l'obus principal a touché quelque chose
};

// -------------------------------------------------------------------------------------
//  4. LA PARTIE
// -------------------------------------------------------------------------------------
class Partie {
public:
    // Crée une partie à partir d'une graine : même graine = même relief, mêmes canons, mêmes vents.
    Partie(unsigned int graine);

    // Fait avancer la partie d'UN pas de temps (1/60 s) en tenant compte de la commande reçue.
    void avancer(const Commande& commande);

    // Hauteur (y) de la surface de la terre dans la colonne x  (x est ramené dans [0 ; LARGEUR-1]).
    int ySurface(int x) const;

    // Position du pivot du tube (le point autour duquel il tourne) pour le canon "joueur".
    Point pivot(int joueur) const;

    // Position de la bouche du canon (le bout du tube, d'où part l'obus).
    Point bouche(int joueur) const;

    // Calcule le début de la trajectoire du joueur courant avec ses réglages actuels :
    // remplit "points" avec "nombre" positions successives (même formule que le vrai tir).
    // Renvoie le nombre de points écrits.
    int apercu(Point points[], int nombre) const;

    // "Empreinte" de tout l'état de la partie : un nombre qui change si UN SEUL détail change.
    // Sert à vérifier que deux parties sont strictement identiques.
    unsigned int empreinte() const;

    // Retire de la terre un disque de centre (cx, cy) et de rayon "rayon" : un cratère.
    void creuser(float cx, float cy, int rayon);

    // ---- État de la partie (lu par l'affichage) ----
    unsigned int graine;             // la graine de la partie
    int   sol[LARGEUR];              // sol[x] = y de la surface dans la colonne x (petit y = terrain haut)
    Canon canons[2];                 // le canon 0 (à gauche) et le canon 1 (à droite)
    Obus  obus[MAX_OBUS];            // les obus en vol...
    int   nbObus = 0;                // ... et combien il y en a (cases 0 à nbObus-1 utilisées)
    Evenement evenements[MAX_EVENEMENTS];  // messages du pas courant pour l'affichage
    int   nbEvenements = 0;
    Phase phase = PHASE_VISER;       // étape en cours
    int   joueurCourant = 0;         // à qui le tour : 0 ou 1
    int   gagnant = -1;              // -1 : pas de gagnant (ou égalité), 0 ou 1 : numéro du gagnant
    int   vent = 0;                  // accélération horizontale en px/s² (+ : vers la droite)
    int   nbTirs = 0;                // nombre de tirs effectués depuis le début
    int   nbPas = 0;                 // nombre de pas de temps écoulés depuis le début
    int   versionSol = 0;            // augmente à chaque modification du relief (pour redessiner)
    DernierTir dernierTir;           // mémoire du dernier tir

private:
    Hasard hasard;                   // le générateur de hasard de la partie
    bool dejaTouche[2] = {false, false};  // le canon i a-t-il déjà perdu une vie pendant CE tir ?
    int  pasStabilisation = 0;       // compte les pas passés en phase de stabilisation

    Obus creerObus(int joueur) const;
    void viser(const Commande& commande);
    void tirer();
    void avancerObus();
    void avancerUnObus(Obus& o, Obus nouveaux[], int& nbNouveaux);
    void impact(Obus& o, Obus nouveaux[], int& nbNouveaux);
    void exploser(float x, float y, int rayon, int proprietaire);
    bool stabiliser();
    void finDeTour();
    int  yAppui(const Canon& c) const;
    void ajouterEvenement(int genre, float x, float y, float rayon, int joueur, int obus);
};
