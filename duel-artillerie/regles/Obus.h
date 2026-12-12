//=============================================================
//AUTEUR: KOUAM TEWA FRANCK
//=============================================================
#pragma once
#include "Terrain.h"

// ============================================================
//  LA FAMILLE D'OBJETS DU SUJET : les obus.
//  Ils se ressemblent
//  mais n'éclatent pas pareil :
//
//      Obus  (ce que tous les obus ont en commun)
//        ObusSimple      : 1 cratère à l'impact
//        ObusAFragments  : 1 cratère + 4 petits éclats autour
//        ObusForeur      : traverse le sol, puis éclate en dessous
// ============================================================
class Obus {
public:
    virtual ~Obus() {}

    virtual const char* nom() const = 0;

    // Combien de cases l'obus s'enfonce avant d'éclater (0 = éclate en surface).
    virtual int profondeurDeForage() const { return 0; }

    virtual int nombreDeCrateres() const = 0;

    // Donne le cratère numéro "numero" (0, 1, 2...) pour un impact en (xImpact, yImpact).
    // Le terrain est passé car certains éclats se posent sur le sol tel qu'il est à ce moment.
    virtual void decrireLeCratere(int numero, int xImpact, int yImpact, const Terrain& terrain,
                                  int& centreX, int& centreY, int& rayon) const = 0;
};

class ObusSimple : public Obus {
public:
    const char* nom() const override { return "obus simple"; }
    int nombreDeCrateres() const override { return 1; }
    void decrireLeCratere(int numero, int xImpact, int yImpact, const Terrain& terrain,
                          int& centreX, int& centreY, int& rayon) const override;
};

class ObusAFragments : public Obus {
public:
    const char* nom() const override { return "obus a fragments"; }
    int nombreDeCrateres() const override { return 5; }   // 1 gros + 4 éclats
    void decrireLeCratere(int numero, int xImpact, int yImpact, const Terrain& terrain,
                          int& centreX, int& centreY, int& rayon) const override;
};

class ObusForeur : public Obus {
public:
    const char* nom() const override { return "obus foreur"; }
    int profondeurDeForage() const override { return 6; }
    int nombreDeCrateres() const override { return 1; }
    void decrireLeCratere(int numero, int xImpact, int yImpact, const Terrain& terrain,
                          int& centreX, int& centreY, int& rayon) const override;
};
