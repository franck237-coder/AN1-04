#include "Trajectoire.h"
#include <cmath>

Trajectoire::Trajectoire(double departX, double departY, double angleEnDegres,
                         double puissance, int sens, double vent)
    : positionX(departX), positionY(departY), ventHorizontal(vent) {
    double angleEnRadians = angleEnDegres * PI / 180.0;          // radians = degrés * pi / 180
    double vitesseDeDepart = puissance * FACTEUR_PUISSANCE;      // v0 = puissance * facteur
    vitesseX = sens * vitesseDeDepart * std::cos(angleEnRadians);
    vitesseY =        vitesseDeDepart * std::sin(angleEnRadians);
}

void Trajectoire::avancerUnPas() {
    vitesseY = vitesseY - PESANTEUR * PAS_DE_TEMPS;      // vy = vy - g*dt
    vitesseX = vitesseX + ventHorizontal * PAS_DE_TEMPS; // vx = vx + vent*dt
    positionX = positionX + vitesseX * PAS_DE_TEMPS;     // x  = x + vx*dt
    positionY = positionY + vitesseY * PAS_DE_TEMPS;     // y  = y + vy*dt
}

double Trajectoire::x() const { return positionX; }
double Trajectoire::y() const { return positionY; }
