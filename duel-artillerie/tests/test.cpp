// ============================================================
// TOUT L'EQUIPE
// ============================================================
#include <cstdio>
#include "Partie.h"

const unsigned int GRAINE_DU_TEST = 150;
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
// Petit "juge" : compte les erreurs.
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

    if (nombreDErreurs == 0) printf("%d etapes sur %d : la logique est juste.\n", NOMBRE_D_ETAPES, NOMBRE_D_ETAPES);
    else                     printf("%d erreur(s) : la logique est a corriger.\n", nombreDErreurs);
    return nombreDErreurs == 0 ? 0 : 1;
}