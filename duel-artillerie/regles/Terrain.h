//=============================================================
//AUTEUR: KOUAM TEWA FRANCK
//=============================================================
#pragma once
#include "Constantes.h"
#include "Hasard.h"

// ============================================================
//  Terrain : le sol, vu comme une rangée de colonnes de terre.
//  hauteurs[c] = combien de cases de terre dans la colonne c.
//
//  C'est LE support de la contrainte du sujet :
//  « les obstacles sont posés par le joueur précédent ».
//  Le relief ne change que par l'impact d'un tir (cratère + bourrelet).
// ============================================================
class Terrain {
public:
    Terrain();

    void genererLeRelief(Hasard& hasard);   // relief de départ, tiré de la graine

    bool estDansLeTerrain(int colonne) const;
    int  hauteurEn(int colonne) const;      // 0 si on est hors du terrain

    // Creuse un cratère circulaire : équation du cercle  (x-cx)² + (y-cy)² <= rayon²
    void creuserUnCratere(int centreX, int centreY, int rayon);

    // La terre éjectée retombe sur les bords : c'est l'OBSTACLE posé pour l'adversaire.
    void empilerUnBourrelet(int centreX, int rayon);

    unsigned int empreinte() const;         // "photo-résumé" du relief (pour comparer deux terrains)

private:
    int hauteurs[LARGEUR_TERRAIN];
};
