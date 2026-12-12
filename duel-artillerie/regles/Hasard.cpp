//=========================================================
//AUTEUR : NDJEUDEU NKAMGA
//=========================================================
#include "Hasard.h"

Hasard::Hasard(unsigned int graine) : etat(graine) {}

int Hasard::prochainNombre() {
    // etat_suivant = etat * 1664525 + 1013904223  (le débordement 32 bits fait le "modulo 2^32")
    etat = etat * 1664525u + 1013904223u;
    // on garde les bits de poids fort (de meilleure qualité) : 15 bits -> [0 ; 32767]
    return (int)((etat >> 16) & 0x7FFF);
}

int Hasard::entierEntre(int minimum, int maximum) {
    // minimum + (nombre mod nombre_de_valeurs_possibles)
    return minimum + prochainNombre() % (maximum - minimum + 1);
}

double Hasard::reelEntre(double minimum, double maximum) {
    // interpolation linéaire :  minimum + t * (maximum - minimum),  avec t dans [0 ; 1]
    double t = prochainNombre() / 32767.0;
    return minimum + t * (maximum - minimum);
}
