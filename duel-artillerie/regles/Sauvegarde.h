#pragma once


const int GRAINE_PAR_DEFAUT = 2024;

struct Sauvegarde {
    int meilleurScore;   // plus grand score obtenu (0 = aucun record)
    int graine;          // réglage : la graine du relief et du vent
};

// Les valeurs de la toute première fois.
Sauvegarde sauvegardeNeuve();

// Relit le fichier. Renvoie false s'il n'existe pas : « memoire » garde
// alors les valeurs par défaut.
bool relireLaMemoire(const char* chemin, Sauvegarde& memoire);

// Écrit le fichier (l'ancien est remplacé). Renvoie false en cas d'échec.
bool graverLaMemoire(const char* chemin, const Sauvegarde& memoire);

// record = max(record, score). Renvoie true si le record est battu.
bool tenterLeRecord(Sauvegarde& memoire, int score);