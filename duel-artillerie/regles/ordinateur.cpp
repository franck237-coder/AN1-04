// =====================================================================================
//  ordinateur.cpp  --  L'ADVERSAIRE TENU PAR L'ORDINATEUR (voir ordinateur.hpp)
// =====================================================================================
#include "ordinateur.hpp"

#include <cmath>   // cos, sin

// -------------------------------------------------------------------------------------
//  Le modèle de tir (sol plat) :
//        T = 2 × vy / g          durée du vol
//        D = vx × T + ½ × vent × T²
//  "vx" est signé : si on tire vers la gauche (angle > 90°), cos θ < 0 et D est négatif.
// -------------------------------------------------------------------------------------
float Ordinateur::deplacementPrevu(int angle, int puissance, float vent) {
    float angleRad = angle * PI / 180.0f;
    float vitesse = puissance * VITESSE_PAR_PUISSANCE;
    float vx = std::cos(angleRad) * vitesse;      // composante horizontale
    float vy = std::sin(angleRad) * vitesse;      // composante verticale (vers le HAUT, positive)
    float duree = 2.0f * vy / PESANTEUR;          // T
    return vx * duree + 0.5f * vent * duree * duree;
}

Commande Ordinateur::jouer(const Partie& partie) {
    Commande commande;       // par défaut : ne rien faire

    // ---- 1. APPRENDRE : mon dernier obus vient-il de toucher le sol ? -----------------------
    // "dernierTir.valide" devient vrai à l'impact, c'est-à-dire AVANT mon prochain tour :
    // c'est pour cela que jouer() est appelé à chaque pas.
    if (partie.dernierTir.valide && partie.dernierTir.joueur == numero && partie.nbTirs != dernierTirAppris) {
        dernierTirAppris = partie.nbTirs;

        // Déplacement RÉEL de mon obus (signé : positif = vers la droite).
        float reel = partie.dernierTir.xImpact - partie.dernierTir.xTireur;
        // Déplacement que mon MODÈLE prévoyait pour ces mêmes réglages.
        float prevu = deplacementPrevu(partie.dernierTir.angle, partie.dernierTir.puissance, partie.dernierTir.vent);

        biais = reel - prevu;                                   // l'erreur du modèle
        derniereErreur = absolu(reel - derniereDistanceVisee);  // de combien j'ai raté la cible
    }

    // ---- 2. Si ce n'est pas mon tour, je ne fais rien ---------------------------------------
    if (partie.phase != PHASE_VISER || partie.joueurCourant != numero) {
        planifie = false;
        return commande;
    }

    const Canon& moi = partie.canons[numero];
    const Canon& adversaire = partie.canons[1 - numero];

    // ---- 3. DÉCIDER de mon tir (une seule fois par tour) -----------------------------------
    if (!planifie) {
        float distance = adversaire.x - moi.x;     // distance horizontale à la cible (signée)
        derniereDistanceVisee = distance;

        // On cherche (angle, puissance) tels que :   modèle + biais ≈ distance
        // c'est-à-dire qu'on minimise    | D(angle, puissance) + biais - distance |
        // On essaie quelques angles "confortables" (55° d'abord) et toutes les puissances.
        const int ANGLES_PREFERES[9] = { 55, 50, 60, 45, 65, 40, 70, 35, 75 };
        float meilleureErreur = 1000000000.0f;

        for (int a = 0; a < 9; a++) {
            // Si la cible est à gauche, on prend l'angle "miroir" : 180° - angle.
            int angle = (distance > 0.0f) ? ANGLES_PREFERES[a] : 180 - ANGLES_PREFERES[a];

            for (int p = PUISSANCE_MIN; p <= PUISSANCE_MAX; p++) {
                float prevu = deplacementPrevu(angle, p, (float)partie.vent);
                float erreur = absolu(prevu + biais - distance);
                if (erreur < meilleureErreur) {
                    meilleureErreur = erreur;
                    angleVoulu = angle;
                    puissanceVoulue = p;
                }
            }
            if (meilleureErreur < 6.0f) break;     // assez précis (moins de 6 px) : on s'arrête
        }

        // Choix de l'obus, selon des règles simples :
        if (derniereErreur > 70.0f) {
            obusVoulu = OBUS_FRAGMENTS;            // j'ai raté de loin : j'élargis la zone touchée
        } else if (absolu(distance) < 300.0f) {
            obusVoulu = OBUS_FOREUR;               // cible proche : le foreur creuse sous elle
        } else {
            obusVoulu = OBUS_SIMPLE;
        }

        planifie = true;
        attente = 0;
    }

    // ---- 4. RÉGLER pas à pas (comme un humain), puis tirer ------------------------------------
    if (moi.obus != obusVoulu) {
        commande.choixObus = obusVoulu;
    }
    if (moi.angle < angleVoulu)            commande.changerAngle = 1;
    else if (moi.angle > angleVoulu)       commande.changerAngle = -1;

    if (moi.puissance < puissanceVoulue)       commande.changerPuissance = 1;
    else if (moi.puissance > puissanceVoulue)  commande.changerPuissance = -1;

    // Quand tout est réglé, il attend 40 pas (≈ 0,7 s) puis tire.
    if (commande.changerAngle == 0 && commande.changerPuissance == 0 && moi.obus == obusVoulu) {
        attente++;
        if (attente > 40) {
            commande.tirer = true;
        }
    }
    return commande;
}
