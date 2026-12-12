#include "Canon.h"

Canon::Canon(int numeroDuJoueur, int colonneDeDepart)
    : joueur(numeroDuJoueur), colonne(colonneDeDepart), vie(POINTS_DE_VIE_DEPART) {}

int  Canon::numeroDuJoueur() const  { return joueur; }
int  Canon::colonneActuelle() const { return colonne; }
int  Canon::pointsDeVie() const     { return vie; }
bool Canon::estVivant() const       { return vie > 0; }
int  Canon::sensDeTir() const       { return (joueur == 0) ? 1 : -1; }

void Canon::perdreUnPointDeVie() {
    if (vie > 0) vie = vie - 1;
}

bool Canon::estPorte(const Terrain& terrain) const {
    int h = terrain.hauteurEn(colonne);
    bool penteAGauche = terrain.estDansLeTerrain(colonne - 1) && (h - terrain.hauteurEn(colonne - 1) >= SEUIL_DE_GLISSADE);
    bool penteADroite = terrain.estDansLeTerrain(colonne + 1) && (h - terrain.hauteurEn(colonne + 1) >= SEUIL_DE_GLISSADE);
    return !penteAGauche && !penteADroite;
}

int Canon::glisserSiPasPorte(const Terrain& terrain) {
    int colonnesGlissees = 0;
    // garde-fou : au plus LARGEUR_TERRAIN glissades (jamais de boucle infinie)
    for (int essai = 0; essai < LARGEUR_TERRAIN; essai++) {
        int h = terrain.hauteurEn(colonne);
        int deniveleGauche = terrain.estDansLeTerrain(colonne - 1) ? h - terrain.hauteurEn(colonne - 1) : 0;
        int deniveleDroite = terrain.estDansLeTerrain(colonne + 1) ? h - terrain.hauteurEn(colonne + 1) : 0;

        bool glisseAGauche = deniveleGauche >= SEUIL_DE_GLISSADE;
        bool glisseADroite = deniveleDroite >= SEUIL_DE_GLISSADE;
        if (!glisseAGauche && !glisseADroite) break;

        // si les deux côtés descendent, on prend la plus forte pente
        if (glisseAGauche && (!glisseADroite || deniveleGauche >= deniveleDroite)) colonne = colonne - 1;
        else colonne = colonne + 1;
        colonnesGlissees++;
    }
    return colonnesGlissees;
}
