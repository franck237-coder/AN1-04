// =====================================================================================
//  ordinateur.hpp  --  L'ADVERSAIRE TENU PAR L'ORDINATEUR
// =====================================================================================
//
//  L'ordinateur "joue comme un humain" : à chaque pas de temps, il regarde la partie
//  (en lecture seule) et fabrique une Commande, exactement comme si on appuyait sur des touches.
//  Il n'a aucun pouvoir spécial.
//
//  COMMENT IL VISE :
//   1. Il utilise un MODÈLE simplifié (sol plat + vent) pour prédire où tombera un tir.
//   2. Quand son obus retombe, il compare la prédiction à la réalité : l'écart s'appelle le
//      "biais".  Au tir suivant il en tient compte  →  il "corrige son tir d'après le précédent".
//
//  FORMULES DU MODÈLE (sol plat, θ = angle en radians, P = puissance, g = PESANTEUR) :
//        v          = P × VITESSE_PAR_PUISSANCE            (vitesse de départ)
//        vx         = v × cos θ        vy = v × sin θ      (composantes, vy > 0 = vers le haut ici)
//        T          = 2 × vy / g                           (durée du vol : montée puis descente)
//        déplacement horizontal prévu :
//        D          = vx × T  +  ½ × vent × T²             (distance parcourue + dérive du vent)
//
//  Types utilisés : int, float, bool seulement.
// =====================================================================================
#pragma once

#include "partie.hpp"

struct Ordinateur {
    int   numero = 1;                 // quel joueur il incarne (1 = celui de droite)

    // ---- Sa mémoire -------------------------------------------------------------------
    float biais = 0.0f;               // écart (px) entre la prédiction du modèle et la réalité, au dernier tir
    float derniereErreur = -1.0f;     // de combien de pixels il a raté sa cible au dernier tir
    float derniereDistanceVisee = 0.0f;  // la distance horizontale qu'il visait au dernier tir
    int   dernierTirAppris = 0;       // numéro du dernier tir dont il a déjà tiré la leçon

    // ---- Son plan pour le tir en cours ----------------------------------------------------
    bool  planifie = false;           // a-t-il déjà décidé de son tir pour ce tour ?
    int   angleVoulu = 45;
    int   puissanceVoulue = 60;
    int   obusVoulu = OBUS_SIMPLE;
    int   attente = 0;                // petit délai avant de tirer (pour que le joueur voie ce qu'il fait)

    // À appeler à CHAQUE pas de temps (même quand ce n'est pas son tour : il apprend de son tir
    // pendant que l'obus vole).  Renvoie la commande à envoyer à la partie.
    Commande jouer(const Partie& partie);

    // Prédit le déplacement horizontal (en px) d'un tir sur sol plat, avec le vent donné.
    static float deplacementPrevu(int angle, int puissance, float vent);
};
