//=====================================================================
//AUTEUR : KOUAM TEWA FRANCK  &  NDJEUDEU NKAMGA
//=====================================================================

#pragma once
#include "Canon.h"
#include "Hasard.h"
#include "Terrain.h"

// Ce que le tir a donné (que des petits nombres simples).
struct ResultatDuTir {
    bool tombeHorsDuTerrain;      // l'obus est sorti du terrain : pas de cratère
    int  xImpact;                 // colonne où l'obus touche le sol
    int  yImpact;                 // hauteur du sol à cet endroit
    int  centreYDuPremierCratere; // où le 1er cratère est vraiment creusé (foreur : plus bas)
    int  nombreDeCrateres;
    int  pointsDeVieRetires;      // total retiré aux deux canons
};

// ============================================================
//  Partie : le chef d'orchestre. Pas de fenêtre, pas de clavier :
//  on lui dit "tire avec tel obus, tel angle, telle puissance".
//
//  LA CONTRAINTE : « les obstacles sont posés par le joueur précédent ».
//  Le seul moyen de changer le relief, c'est tirer. Donc le relief
//  que tu affrontes à ton tour est celui que ton adversaire t'a laissé.
// ============================================================
class Partie {
public:
    explicit Partie(unsigned int graine);

    int    joueurCourant() const;
    double ventActuel() const;
    bool   estTerminee() const;
    int    gagnant() const;                  // -1 tant que personne n'a gagné
    int    joueurQuiAPoseLesObstacles() const; // -1 au 1er tour (relief de départ, tiré de la graine)
    int    numeroDuTour() const;
    int    scoreDuJoueur(int joueur) const;   // points gagnés (jamais négatif)

    const Terrain& terrain() const;
    const Canon&   canon(int joueur) const;

    // Le début de la trajectoire (NOMBRE_POINTS_APERCU points). N'ÉCRIT RIEN dans la partie.
    void apercuDeLaTrajectoire(double angle, double puissance,
                               double pointsX[], double pointsY[]) const;

    ResultatDuTir tirer(int typeDObus, double angle, double puissance);
    void reglerLesColonnesDesCanons(int colonneGauche, int colonneDroite);
    unsigned int empreinteDeLaPartie() const;

private:
    Hasard  hasard;
    Terrain relief;
    Canon   canons[2];
    int     joueurActif;
    int     poseurDesObstacles;
    int     scores[2];
    int     tour;
    double  vent;
};
