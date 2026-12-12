//=============================================================
//AUTEUR : KOUAM TEWA FRANCK
//=============================================================
#pragma once
#include "Terrain.h"

// ============================================================
//  Canon : un joueur = un canon posé sur le sol.
//  Il a 3 points de vie. S'il n'est plus porté (le sol part
//  sous lui), il glisse vers le bas de la pente.
// ============================================================
class Canon {
public:
    Canon(int numeroDuJoueur, int colonneDeDepart);

    int  numeroDuJoueur() const;     // 0 = gauche, 1 = droite
    int  colonneActuelle() const;
    int  pointsDeVie() const;
    int  sensDeTir() const;          // +1 : tire vers la droite ; -1 : vers la gauche
    bool estVivant() const;

    void perdreUnPointDeVie();

    // Pente locale : h(c) - h(voisin). Si >= SEUIL_DE_GLISSADE, le canon dévale.
    // Renvoie le nombre de colonnes glissées.
    int  glisserSiPasPorte(const Terrain& terrain);
    bool estPorte(const Terrain& terrain) const;

private:
    int joueur;
    int colonne;
    int vie;
};
