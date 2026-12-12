//============================================================
// AUTEUR: NDJEUDEU NKAMGA
//============================================================
#pragma once
// ============================================================
//  Constantes.h : tous les "réglages" du duel au même endroit.
//  Aucune bibliothèque graphique ici : c'est de la logique pure.
// ============================================================

const int    LARGEUR_TERRAIN       = 80;    // nombre de colonnes de terre
const int    HAUTEUR_MAXI          = 40;    // plafond du relief (en cases)
const int    POINTS_DE_VIE_DEPART  = 3;     // 3 touches et c'est perdu
const int    SEUIL_DE_GLISSADE     = 2;     // pente (en cases) à partir de laquelle un canon glisse

// --- La physique de l'obus (intégration pas à pas, méthode d'Euler) ---
//   vitesse départ : v0 = puissance * FACTEUR_PUISSANCE
//   à chaque pas dt :  vy = vy - g*dt     (pesanteur)
//                      vx = vx + vent*dt  (le vent pousse)
//                      x  = x + vx*dt     et  y = y + vy*dt
const double PESANTEUR             = 9.8;
const double PAS_DE_TEMPS          = 0.05;  // dt, en secondes
const double FACTEUR_PUISSANCE     = 0.3;   // puissance 100 -> v0 = 30
const double VENT_MAXI             = 3.0;   // le vent varie dans [-3 ; +3]
const double PI                    = 3.14159265358979323846;

const int    PAS_MAXI_SIMULATION   = 4000;  // garde-fou : un obus ne vole pas à l'infini
const int    NOMBRE_POINTS_APERCU  = 12;    // longueur du "début de trajectoire" montré

// --- Les trois sortes d'obus ---
const int OBUS_SIMPLE       = 0;
const int OBUS_A_FRAGMENTS  = 1;
const int OBUS_FOREUR       = 2;
