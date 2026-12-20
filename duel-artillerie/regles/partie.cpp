#include "Partie.h"
#include "Obus.h"
#include "Trajectoire.h"
#include <cmath>
#include <memory>

// La "fabrique" : transforme un numéro de type en vrai obus.
static std::unique_ptr<Obus> fabriquerUnObus(int typeDObus) {
    if (typeDObus == OBUS_A_FRAGMENTS) return std::unique_ptr<Obus>(new ObusAFragments());
    if (typeDObus == OBUS_FOREUR)      return std::unique_ptr<Obus>(new ObusForeur());
    return std::unique_ptr<Obus>(new ObusSimple());
}

// Pour pouvoir construire "hasard" puis le relief puis les canons dans le bon ordre.
static int colonneDeDepart(Hasard& hasard, int joueur) {
    return (joueur == 0) ? hasard.entierEntre(6, 14) : hasard.entierEntre(65, 73);
}

Partie::Partie(unsigned int graine)
    : hasard(graine), relief(), canons{ Canon(0, 0), Canon(1, 0) },
      joueurActif(0), poseurDesObstacles(-1), tour(1), vent(0.0) {
    relief.genererLeRelief(hasard);
    canons[0] = Canon(0, colonneDeDepart(hasard, 0));
    canons[1] = Canon(1, colonneDeDepart(hasard, 1));
    vent = hasard.reelEntre(-VENT_MAXI, VENT_MAXI);
    scores[0] = 0;
    scores[1] = 0;
}

int    Partie::joueurCourant() const { return joueurActif; }
double Partie::ventActuel() const    { return vent; }
int    Partie::numeroDuTour() const  { return tour; }

int    Partie::scoreDuJoueur(int joueur) const { return scores[joueur]; }
void Partie::reglerLesColonnesDesCanons(int colonneGauche, int colonneDroite) {
    canons[0] = Canon(0, colonneGauche);
    canons[1] = Canon(1, colonneDroite);
    for (int j = 0; j < 2; j++) canons[j].glisserSiPasPorte(relief);
}

int    Partie::joueurQuiAPoseLesObstacles() const { return poseurDesObstacles; }
const Terrain& Partie::terrain() const { return relief; }
const Canon&   Partie::canon(int joueur) const { return canons[joueur]; }

bool Partie::estTerminee() const {
    return !canons[0].estVivant() || !canons[1].estVivant();
}

int Partie::gagnant() const {
    bool zeroPourLeGauche = !canons[0].estVivant();
    bool zeroPourLeDroit  = !canons[1].estVivant();
    if (!zeroPourLeGauche && !zeroPourLeDroit) return -1;
    if (zeroPourLeGauche && zeroPourLeDroit)   return 1 - poseurDesObstacles; // les deux tombent : le tireur perd
    return zeroPourLeGauche ? 1 : 0;
}

void Partie::apercuDeLaTrajectoire(double angle, double puissance,
                                   double pointsX[], double pointsY[]) const {
    const Canon& tireur = canons[joueurActif];
    double departX = tireur.colonneActuelle() + 0.5;
    double departY = relief.hauteurEn(tireur.colonneActuelle()) + 1.0;
    Trajectoire vol(departX, departY, angle, puissance, tireur.sensDeTir(), vent);

    for (int point = 0; point < NOMBRE_POINTS_APERCU; point++) {
        for (int pas = 0; pas < 3; pas++) vol.avancerUnPas();   // un point tous les 3 pas
        pointsX[point] = vol.x();
        pointsY[point] = vol.y();
    }
}

ResultatDuTir Partie::tirer(int typeDObus, double angle, double puissance) {
    ResultatDuTir resultat = { true, 0, 0, 0, 0, 0 };
    if (estTerminee()) return resultat;

    // On borne les réglages du clavier : angle dans [0 ; 90], puissance dans [0 ; 100]
    if (angle < 0.0)      angle = 0.0;
    if (angle > 90.0)     angle = 90.0;
    if (puissance < 0.0)  puissance = 0.0;
    if (puissance > 100.0) puissance = 100.0;

    Canon& tireur = canons[joueurActif];
    std::unique_ptr<Obus> obus = fabriquerUnObus(typeDObus);

    // ----- 1) Le vol, pas à pas -----
    Trajectoire vol(tireur.colonneActuelle() + 0.5, relief.hauteurEn(tireur.colonneActuelle()) + 1.0,
                    angle, puissance, tireur.sensDeTir(), vent);
    bool aToucheLeSol = false;
    int  colonneImpact = 0;
    for (int pas = 0; pas < PAS_MAXI_SIMULATION; pas++) {
        vol.avancerUnPas();
        if (vol.x() < 0.0 || vol.x() >= LARGEUR_TERRAIN) break;     // sorti du terrain
        int colonne = (int)vol.x();
        if (vol.y() <= relief.hauteurEn(colonne)) {                 // le sol est atteint
            aToucheLeSol = true;
            colonneImpact = colonne;
            break;
        }
    }

    if (aToucheLeSol) {
        resultat.tombeHorsDuTerrain = false;
        resultat.xImpact = colonneImpact;
        resultat.yImpact = relief.hauteurEn(colonneImpact);

        // ----- 2) L'explosion : cratères, dégâts, bourrelets -----
        // On note où sont les canons AVANT de creuser.
        int  canonX[2], canonY[2];
        bool touche[2] = { false, false };
        for (int j = 0; j < 2; j++) {
            canonX[j] = canons[j].colonneActuelle();
            canonY[j] = relief.hauteurEn(canonX[j]);
        }

        resultat.nombreDeCrateres = obus->nombreDeCrateres();
        for (int numero = 0; numero < obus->nombreDeCrateres(); numero++) {
            int centreX, centreY, rayon;
            obus->decrireLeCratere(numero, resultat.xImpact, resultat.yImpact, relief, centreX, centreY, rayon);
            if (numero == 0) resultat.centreYDuPremierCratere = centreY;

            // Un canon est touché si  distance² <= (rayon + 1)²     (distance = Pythagore)
            for (int j = 0; j < 2; j++) {
                int dx = canonX[j] - centreX;
                int dy = canonY[j] - centreY;
                if (dx * dx + dy * dy <= (rayon + 1) * (rayon + 1)) touche[j] = true;
            }
            relief.creuserUnCratere(centreX, centreY, rayon);
            relief.empilerUnBourrelet(centreX, rayon);    // l'obstacle laissé à l'adversaire
        }
        for (int j = 0; j < 2; j++) {
            if (touche[j]) {
                canons[j].perdreUnPointDeVie();
                resultat.pointsDeVieRetires++;
            }
        }

        //Le score : d'abord les gains, ensuite les pénalités
        //   score_tireur = score_tireur + 10 * (touches sur l'adversaire)
        //   score_tireur = max(0, score_tireur - 5 * (touches sur soi-même))
        int adversaire = 1 - joueurActif;
        if (touche[adversaire]) scores[joueurActif] += POINTS_PAR_TOUCHE;
        if (touche[joueurActif]) {
            scores[joueurActif] -= MALUS_AUTO_TOUCHE;
            if (scores[joueurActif] < 0) scores[joueurActif] = 0;
        }
        for (int j = 0; j < 2; j++) canons[j].glisserSiPasPorte(relief);
    }

    // ----- 3) Fin du tour : le tireur est celui qui a posé les obstacles -----
    poseurDesObstacles = joueurActif;
    joueurActif = 1 - joueurActif;
    tour++;
    vent = hasard.reelEntre(-VENT_MAXI, VENT_MAXI);

    // ----- Le bonus de victoire, une seule fois : au tir qui termine la partie -----
    if (estTerminee()) scores[gagnant()] += BONUS_DE_VICTOIRE;
    return resultat;
}

unsigned int Partie::empreinteDeLaPartie() const {
   // mélange : terrain, positions, vies, joueur courant
    unsigned int resultat = relief.empreinte();
    for (int j = 0; j < 2; j++) {
        resultat = resultat * 31u + (unsigned int)canons[j].colonneActuelle();
        resultat = resultat * 31u + (unsigned int)canons[j].pointsDeVie();
    }
    resultat = resultat * 31u + (unsigned int)joueurActif;
    resultat = resultat * 31u + (unsigned int)scores[0];
    resultat = resultat * 31u + (unsigned int)scores[1];
    resultat = resultat * 31u + (unsigned int)(int)std::floor(vent * 1000.0);
    return resultat;
}
