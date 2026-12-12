#include "Obus.h"

// ---------- Obus simple : un cratère de rayon 4 pile à l'impact ----------
void ObusSimple::decrireLeCratere(int, int xImpact, int yImpact, const Terrain&,
                                  int& centreX, int& centreY, int& rayon) const {
    centreX = xImpact;
    centreY = yImpact;
    rayon   = 4;
}

// ---------- Obus à fragments : numéro 0 = gros cratère, 1 à 4 = éclats ----------
void ObusAFragments::decrireLeCratere(int numero, int xImpact, int yImpact, const Terrain& terrain,
                                      int& centreX, int& centreY, int& rayon) const {
    if (numero == 0) {
        centreX = xImpact;
        centreY = yImpact;
        rayon   = 3;
        return;
    }
    // éclats à -9, -5, +5, +9 colonnes de l'impact ; ils se posent sur le sol (y = hauteur de la colonne)
    const int decalages[4] = { -9, -5, 5, 9 };
    centreX = xImpact + decalages[numero - 1];
    centreY = terrain.hauteurEn(centreX);
    rayon   = 2;
}

// ---------- Obus foreur : éclate ProfondeurDeForage cases SOUS la surface ----------
void ObusForeur::decrireLeCratere(int, int xImpact, int yImpact, const Terrain&,
                                  int& centreX, int& centreY, int& rayon) const {
    centreX = xImpact;
    centreY = yImpact - profondeurDeForage();   // on descend de 6 cases
    if (centreY < 0) centreY = 0;
    rayon   = 4;
}
