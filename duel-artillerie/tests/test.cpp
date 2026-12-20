// ============================================================
//  test_logique.cpp : le programme console qui vérifie la logique.
//  Pas de fenêtre, pas de clavier : dix actions écrites d'avance.
//  Après chaque action : on affiche l'état ET on vérifie qu'il est juste.
// ============================================================
#include <cstdio>
#include "Partie.h"

const unsigned int GRAINE_DU_TEST = 2024;

// Une action = un tir écrit d'avance.
struct ActionDeTest {
    int         typeDObus;
    double      angle;
    double      puissance;
    const char* nomDuTir;
};

const int NOMBRE_D_ETAPES = 10;
const ActionDeTest ACTIONS[NOMBRE_D_ETAPES] = {
    { OBUS_SIMPLE,      45.0, 60.0, "obus simple " },
    { OBUS_SIMPLE,      45.0, 60.0, "obus simple " },
    { OBUS_A_FRAGMENTS, 50.0, 55.0, "a fragments " },
    { OBUS_FOREUR,      40.0, 65.0, "foreur      " },
    { OBUS_SIMPLE,      45.0, 100.0, "tir trop fort" },
    { OBUS_FOREUR,      35.0, 50.0, "foreur      " },
    { OBUS_A_FRAGMENTS, 60.0, 50.0, "a fragments " },
    { OBUS_SIMPLE,      30.0, 45.0, "obus simple " },
    { OBUS_SIMPLE,      55.0, 70.0, "obus simple " },
    { OBUS_SIMPLE,      45.0, 60.0, "obus simple " }
};

// Petit "juge" : compte les erreurs et dit quoi.
static int nombreDErreurs = 0;
static void verifier(bool condition, const char* message) {
    if (!condition) {
        printf("      !! ECHEC : %s\n", message);
        nombreDErreurs++;
    }
}

// Vérifie les règles qui doivent TOUJOURS être vraies, quelle que soit l'étape.
static void verifierLesInvariants(const Partie& partie) {
    for (int colonne = 0; colonne < LARGEUR_TERRAIN; colonne++) {
        int h = partie.terrain().hauteurEn(colonne);
        verifier(h >= 0 && h <= HAUTEUR_MAXI, "hauteur de terrain hors limites");
    }
    for (int j = 0; j < 2; j++) {
        int vie = partie.canon(j).pointsDeVie();
        verifier(vie >= 0 && vie <= POINTS_DE_VIE_DEPART, "points de vie hors limites");
        verifier(partie.terrain().estDansLeTerrain(partie.canon(j).colonneActuelle()), "canon sorti du terrain");
        verifier(partie.canon(j).estPorte(partie.terrain()), "canon en l'air : il aurait du glisser");
    }
}

// Joue les dix actions sur "partie" et note l'empreinte après chaque étape.
static void jouerLesDixEtapes(Partie& partie, bool afficher, unsigned int empreintes[]) {
    for (int etape = 0; etape < NOMBRE_D_ETAPES; etape++) {
        const ActionDeTest& action = ACTIONS[etape];
        int tireur = partie.joueurCourant();
        int vieAvant[2] = { partie.canon(0).pointsDeVie(), partie.canon(1).pointsDeVie() };
        unsigned int reliefAvant = partie.terrain().empreinte();

        // consulter l'aperçu ne doit RIEN changer
        double apercuX[NOMBRE_POINTS_APERCU], apercuY[NOMBRE_POINTS_APERCU];
        partie.apercuDeLaTrajectoire(action.angle, action.puissance, apercuX, apercuY);
        verifier(partie.terrain().empreinte() == reliefAvant, "l'apercu a modifie le relief");

        int erreursAvant = nombreDErreurs;
        ResultatDuTir tir = partie.tirer(action.typeDObus, action.angle, action.puissance);
        unsigned int reliefApres = partie.terrain().empreinte();

        // --- les vérifications de l'étape ---
        verifier(partie.joueurQuiAPoseLesObstacles() == tireur, "les obstacles ne sont pas poses par le tireur");
        verifier(partie.joueurCourant() == 1 - tireur, "les joueurs n'alternent pas");
        if (tir.tombeHorsDuTerrain) verifier(reliefApres == reliefAvant, "un tir perdu ne doit pas toucher le relief");
        else                        verifier(reliefApres != reliefAvant, "un tir au sol doit changer le relief");
        if (action.typeDObus == OBUS_FOREUR && !tir.tombeHorsDuTerrain)
            verifier(tir.centreYDuPremierCratere < tir.yImpact, "le foreur doit eclater sous la surface");
        if (action.typeDObus == OBUS_A_FRAGMENTS && !tir.tombeHorsDuTerrain)
            verifier(tir.nombreDeCrateres == 5, "l'obus a fragments doit faire 5 crateres");
        for (int j = 0; j < 2; j++)
            verifier(partie.canon(j).pointsDeVie() <= vieAvant[j], "des points de vie ont ete rendus");
        verifierLesInvariants(partie);
        verifier(!(etape < NOMBRE_D_ETAPES - 1 && partie.estTerminee()), "la partie finit trop tot pour le test");

        empreintes[etape] = partie.empreinteDeLaPartie();

        if (afficher) {
            if (tir.tombeHorsDuTerrain)
                printf("etape %2d : J%d %s -> perdu hors du terrain        vies %d/%d  vent %+.1f   %s\n",
                       etape + 1, tireur + 1, action.nomDuTir,
                       partie.canon(0).pointsDeVie(), partie.canon(1).pointsDeVie(), partie.ventActuel(),
                       nombreDErreurs == erreursAvant ? "OK" : "ECHEC");
            else
                printf("etape %2d : J%d %s -> impact colonne %2d, %d cratere(s)  vies %d/%d  vent %+.1f   %s\n",
                       etape + 1, tireur + 1, action.nomDuTir, tir.xImpact, tir.nombreDeCrateres,
                       partie.canon(0).pointsDeVie(), partie.canon(1).pointsDeVie(), partie.ventActuel(),
                       nombreDErreurs == erreursAvant ? "OK" : "ECHEC");
        }
    }
}

// ============================================================
//  LES SCENARIOS DE FIN DE PARTIE : un test pour chaque regle.
//  Chaque tir est ecrit d'avance, avec ce qu'on doit observer apres lui
//  (vies et scores), calcule A LA MAIN d'apres docs/FICHE.md :
//      toucher l'adversaire : +10   |   se toucher soi-meme : -5 (jamais sous 0)
//      gagner : +20 pour le gagnant (aucun bonus pour le perdant)
//  Les angles et puissances ont ete trouves une fois pour toutes (graine 2024).
// ============================================================
struct ActionDeScenario {
    int    typeDObus;
    double angle;
    double puissance;
    int    viesAttenduesJ1;
    int    viesAttenduesJ2;
    int    scoreAttenduJ1;
    int    scoreAttenduJ2;
};

const int COLONNE_PAR_DEFAUT = -1;   // "ne pas deplacer les canons"

// V1 : le joueur 1 touche trois fois le canon adverse (J2 tire dans le vide entre-temps).
//      Score final J1 = 3 touches x 10 + 20 de victoire = 50.
const ActionDeScenario SCENARIO_VICTOIRE_J1[5] = {
    { OBUS_SIMPLE, 49.0, 70.0, 3, 2, 10, 0 },
    { OBUS_SIMPLE, 34.0, 89.0, 3, 2, 10, 0 },
    { OBUS_SIMPLE, 44.0, 81.0, 3, 1, 20, 0 },
    { OBUS_SIMPLE, 40.0, 94.0, 3, 1, 20, 0 },
    { OBUS_SIMPLE, 42.0, 83.0, 3, 0, 50, 0 }
};

// V2 : le joueur 2 touche trois fois le canon adverse. Score final J2 = 50.
const ActionDeScenario SCENARIO_VICTOIRE_J2[6] = {
    { OBUS_SIMPLE, 49.0, 81.0, 3, 3, 0, 0 },
    { OBUS_SIMPLE, 37.0, 76.0, 2, 3, 0, 10 },
    { OBUS_SIMPLE, 43.0, 98.0, 2, 3, 0, 10 },
    { OBUS_SIMPLE, 31.0, 76.0, 1, 3, 0, 20 },
    { OBUS_SIMPLE, 33.0, 22.0, 1, 3, 0, 20 },
    { OBUS_SIMPLE, 41.0, 62.0, 0, 3, 0, 50 }
};

// D1 : le joueur 1 se touche lui-meme trois fois : il perd, J2 gagne (+20).
//      Le score de J1 reste a 0 (jamais negatif).
const ActionDeScenario SCENARIO_AUTO_DESTRUCTION[5] = {
    { OBUS_SIMPLE, 20.0, 10.0, 2, 3, 0, 0 },
    { OBUS_SIMPLE, 34.0, 89.0, 2, 3, 0, 0 },
    { OBUS_SIMPLE, 20.0, 10.0, 1, 3, 0, 0 },
    { OBUS_SIMPLE, 34.0, 89.0, 1, 3, 0, 0 },
    { OBUS_SIMPLE, 20.0, 10.0, 0, 3, 0, 20 }
};

// D2 : canons voisins (colonnes 38 et 42) : chaque tir les touche tous les deux.
//      Au 3e tir (de J1) les deux tombent a zero : le TIREUR perd, J2 gagne.
//      Scores : chaque tir de J1 = +10 -5 = +5 ; chaque tir de J2 = +5 ;
//      J1 = 5 + 5 = 10 (pas de bonus) ; J2 = 5 + 20 de victoire = 25.
const ActionDeScenario SCENARIO_DEUX_CANONS_A_ZERO[3] = {
    { OBUS_SIMPLE, 20.0, 10.0, 2, 2, 5, 0 },
    { OBUS_SIMPLE, 20.0, 10.0, 1, 1, 5, 5 },
    { OBUS_SIMPLE, 20.0, 10.0, 0, 0, 10, 25 }
};

// SC : le score. J1 touche J2 (+10), puis se touche lui-meme (-5) : 10 - 5 = 5. La partie continue.
const ActionDeScenario SCENARIO_SCORE[3] = {
    { OBUS_SIMPLE, 49.0, 70.0, 3, 2, 10, 0 },
    { OBUS_SIMPLE, 34.0, 89.0, 3, 2, 10, 0 },
    { OBUS_SIMPLE, 20.0, 10.0, 2, 2, 5, 0 }
};

// Joue un scenario complet. gagnantAttendu : 0, 1, ou -1 si la partie doit continuer.
// Renvoie la partie jouee (pour d'autres verifications).
static Partie jouerUnScenario(const char* nom, const ActionDeScenario actions[], int nombreDActions,
                              int colonneGauche, int colonneDroite, int gagnantAttendu) {
    int erreursAvant = nombreDErreurs;
    Partie partie(GRAINE_DU_TEST);
    if (colonneGauche != COLONNE_PAR_DEFAUT) partie.reglerLesColonnesDesCanons(colonneGauche, colonneDroite);

    for (int numero = 0; numero < nombreDActions; numero++) {
        const ActionDeScenario& action = actions[numero];
        partie.tirer(action.typeDObus, action.angle, action.puissance);
        verifier(partie.canon(0).pointsDeVie() == action.viesAttenduesJ1, "scenario : vies de J1 inattendues");
        verifier(partie.canon(1).pointsDeVie() == action.viesAttenduesJ2, "scenario : vies de J2 inattendues");
        verifier(partie.scoreDuJoueur(0) == action.scoreAttenduJ1, "scenario : score de J1 inattendu");
        verifier(partie.scoreDuJoueur(1) == action.scoreAttenduJ2, "scenario : score de J2 inattendu");
        bool derniere = (numero == nombreDActions - 1);
        if (!derniere) verifier(!partie.estTerminee() && partie.gagnant() == -1, "scenario : la partie finit trop tot");
        verifierLesInvariants(partie);
    }

    // --- l'etat final : la partie est-elle finie, et qui a gagne ? ---
    verifier(partie.estTerminee() == (gagnantAttendu != -1), "scenario : fin de partie inattendue");
    verifier(partie.gagnant() == gagnantAttendu, "scenario : mauvais gagnant");
    if (gagnantAttendu != -1) {
        int perdant = 1 - gagnantAttendu;
        verifier(partie.canon(perdant).pointsDeVie() == 0, "le perdant doit avoir 0 point de vie");
        verifier(partie.canon(gagnantAttendu).pointsDeVie() >= 0, "points de vie du gagnant invalides");
    }
    printf("scenario %-34s -> %s  vies %d/%d  scores %d/%d   %s\n", nom,
           gagnantAttendu == -1 ? "la partie continue" : (gagnantAttendu == 0 ? "gagnant J1        " : "gagnant J2        "),
           partie.canon(0).pointsDeVie(), partie.canon(1).pointsDeVie(),
           partie.scoreDuJoueur(0), partie.scoreDuJoueur(1), nombreDErreurs == erreursAvant ? "OK" : "ECHEC");
    return partie;
}

// Regle : une fois la partie finie, tout tir est ignore (rien ne change).
static void verifierQueLesTirsSontIgnoresApresLaFin(Partie& partie) {
    int erreursAvant = nombreDErreurs;
    unsigned int empreinteAvant = partie.empreinteDeLaPartie();
    int tourAvant = partie.numeroDuTour();
    ResultatDuTir tir = partie.tirer(OBUS_SIMPLE, 45.0, 60.0);
    verifier(tir.tombeHorsDuTerrain, "un tir apres la fin doit etre ignore");
    verifier(partie.empreinteDeLaPartie() == empreinteAvant, "un tir apres la fin a modifie la partie");
    verifier(partie.numeroDuTour() == tourAvant, "un tir apres la fin a fait avancer le tour");
    printf("scenario %-34s -> tir ignore, rien ne change                      %s\n", "FIN : tir apres la victoire",
           nombreDErreurs == erreursAvant ? "OK" : "ECHEC");
}

static void jouerTousLesScenarios() {
    printf("\n=== Scenarios de fin de partie (victoire, defaite, score) ===\n");
    Partie victoire = jouerUnScenario("V1 J1 touche J2 trois fois", SCENARIO_VICTOIRE_J1, 5, COLONNE_PAR_DEFAUT, COLONNE_PAR_DEFAUT, 0);
    jouerUnScenario("V2 J2 touche J1 trois fois", SCENARIO_VICTOIRE_J2, 6, COLONNE_PAR_DEFAUT, COLONNE_PAR_DEFAUT, 1);
    jouerUnScenario("D1 J1 se touche trois fois", SCENARIO_AUTO_DESTRUCTION, 5, COLONNE_PAR_DEFAUT, COLONNE_PAR_DEFAUT, 1);
    jouerUnScenario("D2 les deux a zero : tireur perd", SCENARIO_DEUX_CANONS_A_ZERO, 3, 38, 42, 1);
    jouerUnScenario("SC touche +10 puis auto-touche -5", SCENARIO_SCORE, 3, COLONNE_PAR_DEFAUT, COLONNE_PAR_DEFAUT, -1);
    verifierQueLesTirsSontIgnoresApresLaFin(victoire);
}

int main() {
    printf("=== Duel d'artillerie : test de la logique (graine %u) ===\n", GRAINE_DU_TEST);

    Partie premierePartie(GRAINE_DU_TEST);
    verifierLesInvariants(premierePartie);
    verifier(premierePartie.joueurQuiAPoseLesObstacles() == -1, "au depart, personne n'a encore pose d'obstacle");

    unsigned int empreintesA[NOMBRE_D_ETAPES];
    jouerLesDixEtapes(premierePartie, true, empreintesA);

    // --- Le point difficile : même graine + mêmes tirs = même partie ---
    Partie deuxiemePartie(GRAINE_DU_TEST);
    unsigned int empreintesB[NOMBRE_D_ETAPES];
    jouerLesDixEtapes(deuxiemePartie, false, empreintesB);
    bool identiques = true;
    for (int etape = 0; etape < NOMBRE_D_ETAPES; etape++)
        if (empreintesA[etape] != empreintesB[etape]) identiques = false;
    verifier(identiques, "meme graine + memes tirs ont donne deux parties differentes");
    printf("rejeu avec la meme graine : %s\n", identiques ? "partie identique, etape par etape   OK" : "DIFFERENT");

    Partie autreGraine(GRAINE_DU_TEST + 1);
    verifier(autreGraine.empreinteDeLaPartie() != Partie(GRAINE_DU_TEST).empreinteDeLaPartie(),
             "deux graines differentes ont donne le meme depart");

    int erreursDesDixEtapes = nombreDErreurs;
    jouerTousLesScenarios();
    (void)erreursDesDixEtapes;

    if (nombreDErreurs == 0) printf("%d etapes sur %d et 6 scenarios sur 6 : la logique est juste.\n", NOMBRE_D_ETAPES, NOMBRE_D_ETAPES);
    else                     printf("%d erreur(s) : la logique est a corriger.\n", nombreDErreurs);
    return nombreDErreurs == 0 ? 0 : 1;
}
