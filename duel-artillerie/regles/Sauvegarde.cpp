#include "Sauvegarde.h"
#include <cstring>
#include <fstream>
#include <iomanip>

Sauvegarde sauvegardeNeuve() {
    Sauvegarde memoire = { 0, GRAINE_PAR_DEFAUT };
    return memoire;
}

bool relireLaMemoire(const char* chemin, Sauvegarde& memoire) {
    memoire = sauvegardeNeuve();
    std::ifstream fichier(chemin);
    if (!fichier) return false;      // première fois : pas de fichier

    char cle[32];
    int  valeur;
    // setw(32) : jamais plus de 31 caractères dans « cle »
    while (fichier >> std::setw(32) >> cle >> valeur) {
        if (valeur < 0) continue;    // valeur impossible : ignorée
        if (std::strcmp(cle, "meilleurScore") == 0) memoire.meilleurScore = valeur;
        if (std::strcmp(cle, "graine") == 0)        memoire.graine = valeur;
    }
    return true;
}

bool graverLaMemoire(const char* chemin, const Sauvegarde& memoire) {
    std::ofstream fichier(chemin);
    if (!fichier) return false;
    fichier << "meilleurScore " << memoire.meilleurScore << "\n";
    fichier << "graine " << memoire.graine << "\n";
    fichier.flush();                 // force l'écriture avant de juger
    return fichier.good();
}

bool tenterLeRecord(Sauvegarde& memoire, int score) {
    if (score <= memoire.meilleurScore) return false;
    memoire.meilleurScore = score;
    return true;
}