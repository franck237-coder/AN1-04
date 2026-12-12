#include "Terrain.h"
#include <cmath>

Terrain::Terrain() {
    for (int colonne = 0; colonne < LARGEUR_TERRAIN; colonne++) hauteurs[colonne] = 10;
}

void Terrain::genererLeRelief(Hasard& hasard) {
    int hauteurCourante = hasard.entierEntre(12, 18);
    for (int colonne = 0; colonne < LARGEUR_TERRAIN; colonne++) {
        // petite marche au hasard : -1, 0 ou +1 case à chaque colonne
        hauteurCourante += hasard.entierEntre(-1, 1);
        if (hauteurCourante < 6)  hauteurCourante = 6;
        if (hauteurCourante > 24) hauteurCourante = 24;

        // une colline au milieu : bosse en cloche (gaussienne)
        //   colline(c) = 8 * exp( -(c - 40)² / (2 * 8²) )
        double ecart   = colonne - LARGEUR_TERRAIN / 2;
        int    colline = (int)(8.0 * std::exp(-(ecart * ecart) / (2.0 * 8.0 * 8.0)));

        int total = hauteurCourante + colline;
        if (total > HAUTEUR_MAXI) total = HAUTEUR_MAXI;
        hauteurs[colonne] = total;
    }
}

bool Terrain::estDansLeTerrain(int colonne) const {
    return colonne >= 0 && colonne < LARGEUR_TERRAIN;
}

int Terrain::hauteurEn(int colonne) const {
    if (!estDansLeTerrain(colonne)) return 0;
    return hauteurs[colonne];
}

void Terrain::creuserUnCratere(int centreX, int centreY, int rayon) {
    for (int decalage = -rayon; decalage <= rayon; decalage++) {
        int colonne = centreX + decalage;
        if (!estDansLeTerrain(colonne)) continue;

        // Dans cette colonne, le cercle couvre les cases de (centreY - demi) à (centreY + demi) avec
        //     demi = partie_entière( racine( rayon² - décalage² ) )      (Pythagore)
        int demi = (int)std::sqrt((double)(rayon * rayon - decalage * decalage));
        int basDuTrou  = centreY - demi;
        int hautDuTrou = centreY + demi;

        int h = hauteurs[colonne];
        if (h > hautDuTrou) {
            // le trou est enfoui sous la surface : la terre du dessus s'effondre dedans
            h = h - (2 * demi + 1);
        } else if (h > basDuTrou) {
            // le trou mord la surface : le sol redescend au bas du trou
            h = basDuTrou;
        }
        if (h < 0) h = 0;
        hauteurs[colonne] = h;
    }
}

void Terrain::empilerUnBourrelet(int centreX, int rayon) {
    // de chaque côté du cratère : +2 cases juste au bord, +1 case juste après
    for (int cote = -1; cote <= 1; cote += 2) {
        for (int distance = 1; distance <= 2; distance++) {
            int colonne = centreX + cote * (rayon + distance);
            if (!estDansLeTerrain(colonne)) continue;
            int ajout = 3 - distance;                  // distance 1 -> +2 ; distance 2 -> +1
            hauteurs[colonne] += ajout;
            if (hauteurs[colonne] > HAUTEUR_MAXI) hauteurs[colonne] = HAUTEUR_MAXI;
        }
    }
}

unsigned int Terrain::empreinte() const {
    // empreinte = (((17*31 + h0) * 31 + h1) * 31 + h2) ...
    unsigned int resultat = 17;
    for (int colonne = 0; colonne < LARGEUR_TERRAIN; colonne++)
        resultat = resultat * 31u + (unsigned int)hauteurs[colonne];
    return resultat;
}
