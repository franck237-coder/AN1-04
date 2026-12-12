//=============================================================
//AUTEUR: NDJEUDEU NKAMGA
//=============================================================
#pragma once
// ============================================================
//  Hasard : notre propre dé, à nous.
//  Pourquoi ne pas utiliser rand() ? Parce qu'on veut que
//  "même graine + mêmes tirs = exactement la même partie",
//  sur n'importe quel ordinateur, dans le test comme à l'écran.
//
//  Formule (générateur congruentiel linéaire) :
//      etat_suivant = etat * 1664525 + 1013904223   (modulo 2^32)
// ============================================================
class Hasard {
public:
    explicit Hasard(unsigned int graine);

    int    prochainNombre();                          // entier dans [0 ; 32767]
    int    entierEntre(int minimum, int maximum);     // entier dans [minimum ; maximum], bornes incluses
    double reelEntre(double minimum, double maximum); // réel   dans [minimum ; maximum]

private:
    unsigned int etat;   // la mémoire du dé
};
