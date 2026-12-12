//=============================================================
//AUTEUR : NDJEUDEU NKAMGA
//=============================================================
#pragma once
#include "Constantes.h"

// ============================================================
//  Trajectoire : le vol d'un obus, calculé pas à pas.
//
//  Au départ :   vx = sens * v0 * cos(angle)
//                vy =        v0 * sin(angle)       avec v0 = puissance * FACTEUR_PUISSANCE
//  À chaque pas dt :
//                vy = vy - PESANTEUR * dt          (la pesanteur tire vers le bas)
//                vx = vx + vent * dt               (le vent pousse de côté)
//                x  = x + vx * dt
//                y  = y + vy * dt
// ============================================================
class Trajectoire {
public:
    Trajectoire(double departX, double departY, double angleEnDegres,
                double puissance, int sens, double vent);

    void   avancerUnPas();
    double x() const;
    double y() const;

private:
    double positionX;
    double positionY;
    double vitesseX;
    double vitesseY;
    double ventHorizontal;
};
