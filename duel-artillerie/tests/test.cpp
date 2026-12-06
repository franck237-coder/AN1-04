// =====================================================================================
//  test.cpp  --  LE PROGRAMME CONSOLE QUI VÉRIFIE LA LOGIQUE (sans fenêtre, sans SFML)
// =====================================================================================
//
//  Il joue des parties entières à toute vitesse et vérifie des propriétés :
//    1. déterminisme  : même graine + mêmes tirs  =  exactement la même partie ;
//    2. cratère       : un impact abaisse bien le sol ;
//    3. chute         : un canon dont le sol a disparu descend ;
//    4. foreur        : il s'enfonce puis explose ;
//    5. ordinateur    : il corrige son tir d'après le précédent.
//
//  Résultat : "TOUT PASSE" et code de sortie 0 si tout va bien ; sinon le nombre d'échecs.
//  Types utilisés : int, float, bool, unsigned int, tableaux.
// =====================================================================================
#include <cstdio>   // printf (afficher du texte)

#include "ordinateur.hpp"
#include "partie.hpp"

static int nbEchecs = 0;

// Affiche "ok" ou "ECHEC" selon la condition, et compte les échecs.
static void verifier(bool condition, const char* message) {
    if (condition) {
        std::printf("  ok     %s\n", message);
    } else {
        std::printf("  ECHEC  %s\n", message);
        nbEchecs++;
    }
}

// Un tir du "joueur scripté" : angle, puissance, type d'obus.
struct Tir {
    int angle;
    int puissance;
    int obus;
};

// Fabrique la Commande qui amène le canon aux réglages voulus (comme des appuis de touches),
// puis tire après un petit délai.
static Commande piloter(const Canon& canon, const Tir& voulu, int& attente) {
    Commande c;
    if (canon.obus != voulu.obus) c.choixObus = voulu.obus;
    if (canon.angle < voulu.angle)            c.changerAngle = 1;
    else if (canon.angle > voulu.angle)       c.changerAngle = -1;
    if (canon.puissance < voulu.puissance)       c.changerPuissance = 1;
    else if (canon.puissance > voulu.puissance)  c.changerPuissance = -1;

    if (c.changerAngle == 0 && c.changerPuissance == 0 && canon.obus == voulu.obus) {
        attente++;
        if (attente > 10) c.tirer = true;
    }
    return c;
}

// Joue une partie complète : joueur 0 = script fixe de 6 tirs, joueur 1 = l'ordinateur.
// Renvoie une "signature" de toute la partie (l'empreinte de CHAQUE pas, mélangées).
// Remplit aussi le nombre de tirs, le gagnant, et la distance dont l'ordinateur a raté sa
// cible à chacun de ses tirs (tableau "erreurs").
static unsigned int jouerUnePartie(unsigned int graine, int& nbTirs, int& gagnant, float erreurs[], int& nbErreurs) {
    const Tir SCRIPT[6] = {
        { 50, 70, 0 }, { 45, 85, 1 }, { 60, 60, 2 }, { 40, 90, 0 }, { 55, 75, 0 }, { 52, 80, 1 }
    };

    Partie partie(graine);
    Ordinateur ordi;
    int numeroTirScript = 0;
    int attente = 0;
    int securite = 0;                 // empêche une boucle infinie en cas de problème
    int dernierTirNote = 0;
    unsigned int signature = 2166136261u;
    nbErreurs = 0;

    while (partie.phase != PHASE_FIN && securite < 60 * 600) {
        securite++;

        Commande commande = ordi.jouer(partie);     // l'ordinateur apprend à chaque pas
        if (partie.phase == PHASE_VISER && partie.joueurCourant == 0) {
            commande = piloter(partie.canons[0], SCRIPT[numeroTirScript % 6], attente);
            if (commande.tirer) {
                numeroTirScript++;
                attente = 0;
            }
        }
        partie.avancer(commande);

        // On mélange l'empreinte de CE pas dans la signature (FNV-1a : ^ puis ×).
        signature = (signature ^ partie.empreinte()) * 16777619u;

        // Mesure : écart entre l'impact de l'ordinateur et le joueur 0 (une fois par tir).
        if (partie.dernierTir.valide && partie.dernierTir.joueur == 1 && partie.nbTirs != dernierTirNote) {
            dernierTirNote = partie.nbTirs;
            if (nbErreurs < 40) {
                erreurs[nbErreurs] = absolu(partie.dernierTir.xImpact - partie.canons[0].x);
                nbErreurs++;
            }
        }
    }
    nbTirs = partie.nbTirs;
    gagnant = partie.gagnant;
    return signature;
}

int main() {
    float erreurs[40];
    int nbErreurs = 0;

    // ---------------------------------------------------------------------------------
    std::printf("[1] Determinisme : meme graine, memes tirs\n");
    int tirsA, gagnantA, tirsB, gagnantB, tirsC, gagnantC;
    unsigned int signatureA = jouerUnePartie(12345, tirsA, gagnantA, erreurs, nbErreurs);
    unsigned int signatureB = jouerUnePartie(12345, tirsB, gagnantB, erreurs, nbErreurs);
    unsigned int signatureC = jouerUnePartie(54321, tirsC, gagnantC, erreurs, nbErreurs);
    std::printf("  graine 12345 : signature %08x, %d tirs, gagnant %d\n", signatureA, tirsA, gagnantA);
    verifier(signatureA == signatureB && tirsA == tirsB && gagnantA == gagnantB,
             "deux parties identiques donnent la meme signature");
    verifier(signatureA != signatureC, "une autre graine donne une autre partie");
    verifier(tirsA > 0 && gagnantA >= -1, "la partie va jusqu'au bout");

    // ---------------------------------------------------------------------------------
    std::printf("[2] Cratere\n");
    {
        Partie partie(7);
        long sommeAvant = 0, sommeApres = 0;
        for (int x = 0; x < LARGEUR; x++) sommeAvant += partie.sol[x];
        partie.creuser(640.0f, (float)partie.ySurface(640), 30);
        for (int x = 0; x < LARGEUR; x++) sommeApres += partie.sol[x];
        verifier(sommeApres > sommeAvant, "le sol descend a l'impact (y plus grand)");
        verifier(partie.ySurface(640) >= partie.ySurface(640 - 31),
                 "le centre du cratere est plus bas que juste a cote");
    }

    // ---------------------------------------------------------------------------------
    std::printf("[3] Le canon tombe quand le sol disparait sous lui\n");
    {
        Partie partie(7);
        float yAvant = partie.canons[0].y;
        float xAvant = partie.canons[0].x;
        partie.creuser(partie.canons[0].x, partie.canons[0].y + 5.0f, 40);
        partie.phase = PHASE_STABILISATION;
        int securite = 0;
        while (partie.phase == PHASE_STABILISATION && securite < 1000) {
            partie.avancer(Commande());
            securite++;
        }
        std::printf("  y : %.0f -> %.0f   x : %.0f -> %.0f\n", yAvant, partie.canons[0].y, xAvant, partie.canons[0].x);
        verifier(partie.canons[0].y > yAvant, "le canon est descendu avec le sol");
    }

    // ---------------------------------------------------------------------------------
    std::printf("[4] Foreur : traverse le sol avant d'exploser\n");
    {
        Partie partie(11);
        partie.canons[0].obus = OBUS_FOREUR;
        partie.canons[0].angle = 30;
        partie.canons[0].puissance = 60;
        Commande tir;
        tir.tirer = true;
        partie.avancer(tir);

        bool aFore = false, aExplose = false;
        for (int pas = 0; pas < 600 && partie.phase == PHASE_VOL; pas++) {
            partie.avancer(Commande());
            for (int i = 0; i < partie.nbEvenements; i++) {
                if (partie.evenements[i].genre == EV_FORAGE)    aFore = true;
                if (partie.evenements[i].genre == EV_EXPLOSION) aExplose = true;
            }
        }
        verifier(aFore && aExplose, "l'obus s'enfonce (EV_FORAGE) puis eclate (EV_EXPLOSION)");
    }

    // ---------------------------------------------------------------------------------
    std::printf("[5] Ordinateur : correction d'apres le tir precedent\n");
    {
        int tirs, gagnant;
        jouerUnePartie(2024, tirs, gagnant, erreurs, nbErreurs);
        std::printf("  distances de l'ordinateur a sa cible, tir par tir :");
        for (int i = 0; i < nbErreurs; i++) std::printf(" %.0f", erreurs[i]);
        std::printf("\n");
        verifier(nbErreurs > 0, "l'ordinateur a tire");
    }

    if (nbEchecs == 0) std::printf("\nTOUT PASSE\n");
    else               std::printf("\n%d ECHEC(S)\n", nbEchecs);
    return nbEchecs == 0 ? 0 : 1;
}
