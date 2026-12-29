#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <Arduino.h>
/**
 * ============================================================================
 *                             CONFIG.H - ROBOT F1
 * ============================================================================
 * Fichier de configuration du robot à inclure dans chaque fichier .cpp/.ino
 * Contient les PINs (description matérielle du robot) et les
 * diverses constantes utilisées
 */

/* ============================================================================
 * 1. AFFECTATION DES BROCHES MATÉRIELLES (PINOUT)
 * ============================================================================
 */

// --- Propulsion & Direction (Pont en H L293D) ---
#define PIN_MOTEUR_IN_R1       2   // Sens 1 Moteur Droit (AV/AR)
#define PIN_MOTEUR_IN_R2       3   // Sens 2 Moteur Droit (AV/AR)
#define PIN_MOTEUR_IN_L1       4   // Sens 1 Moteur Gauche (AV/AR)
#define PIN_MOTEUR_IN_L2       5   // Sens 2 Moteur Gauche (AV/AR)
#define PIN_MOTEUR_PWM_R       9   // Puissance / Vitesse Moteur Droit
#define PIN_MOTEUR_PWM_L       10  // Puissance / Vitesse Moteur Gauche

// --- Détection de ligne (Optique IR au sol - 7 capteurs A0 à A6) ---
// Disposition vue de dessus (avant du robot vers le haut) :
//   Barrette centrale : A5 (G) | A4 (CG) | A3 (C) | A2 (CD) | A1 (D)
//   Capteurs externes : A6 (Ext. G) | A0 (Ext. D)
#define PIN_LINE_A0            A0  // C0 : Externe Droit (marques Départ/Arrivée 40 mm et croisements)
#define PIN_LINE_A1            A1  // C1 : Ligne Droit
#define PIN_LINE_A2            A2  // C2 : Ligne Centre-Droit
#define PIN_LINE_A3            A3  // C3 : Ligne Centre (référence 0)
#define PIN_LINE_A4            A4  // C4 : Ligne Centre-Gauche
#define PIN_LINE_A5            A5  // C5 : Ligne Gauche
#define PIN_LINE_A6            A6  // C6 : Externe Gauche (croisements 90° ; analog-only sur Nano)

#define PIN_LINE_PILOTE        13  // Commande du transistor Q1 (HIGH = LEDs IR allumées)

// --- Capteurs Ultrasons ---
#define PIN_US_FRONT_TRIG      6
#define PIN_US_FRONT_ECHO      7
#define PIN_US_LEFT_TRIG       11
#define PIN_US_LEFT_ECHO       12 

// --- Interrupteur/Switch pour interface ---
#define PIN_SWITCH_START       8  


/* ============================================================================
 * 2. RÉGLAGES DYNAMIQUES DE PROPULSION
 * ============================================================================
 * À ajuster pour accélérer ou ralentir l'allure générale sur la piste.
 */

// Vitesse de croisière en ligne droite (Plage : 0 à 255)
#define VITESSE_BASE_LIGNE_DROITE   180

// Vitesse d'approche réduite pour négocier les virages serrés
#define VITESSE_BASE_VIRAGE         130

// Seuil d'alimentation sous lequel les frottements mécaniques bloquent les roues
#define VITESSE_MIN_DECOLLEMENT     65

// Plafond de puissance absolu autorisé pour préserver les composants
#define VITESSE_MAX_AUTORISEE       255

// Durée de l'inversion de polarité lors du freinage actif à l'arrivée (en ms)
#define MOTEUR_DUREE_FREIN_ACTIF_MS 150


/* ============================================================================
 * 3. SEUILS DE DÉCISION OPTIQUE (SUIVI DE LIGNE)
 * ============================================================================
 * Définissent la sensibilité de lecture du contraste blanc/noir.
 */

// Seuil de basculement normalisé [0..1000] : <= blanc, > noir
#define SEUIL_CONTRASTE_LIGNE       500

// Amplitude minimale (cal_max - cal_min) pour considérer un capteur calibré (IR-03)
#define LINE_SEUIL_AMP_MIN          50

// Seuil de bruit ignoré dans le calcul du barycentre (sur [0..1000])
#define LINE_SEUIL_BRUIT            50

// Délai d'établissement des phototransistors après commutation de D13 (en µs)
#define LINE_DELAI_ETABLISSEMENT_US 150

// Seuil bas sur raw_off signalant une saturation par lumière ambiante (IR-04)
#define LINE_SEUIL_SATURATION_OFF   50


/* ============================================================================
 * 4. DISTANCES CRITIQUES D'OBSTACLES (EN CENTIMÈTRES)
 * ============================================================================
 * Distances spatiales déclenchant les réactions d'évitement ou d'alignement.
 */

// Distance frontale imposant l'arrêt d'urgence ou l'évitement (Épreuve Q2)
#define DISTANCE_SECURITE_OBSTACLE_CM   20

// Distance idéale à maintenir par rapport au mur latéral gauche (Épreuve Q1)
#define DISTANCE_CIBLE_MUR_GAUCHE_CM    15

#define OBSTACLE_DISTANCE_MAX_CM    45     // Au-delà de cette distance, considéré comme champ libre
//plus cette constante est faible, plus le capteur Ultrason est rapide

#define OBSTACLE_PERIODE_MESURE_MS  40      // Temps minimal entre 2 tirs ultrasons (en ms)

/* ============================================================================
 * 5. PARAMÈTRES DU CORRECTEUR DE TRAJECTOIRE (PID)
 * ============================================================================
 * Ajustent la tenue de route et la stabilité dynamique du robot.
 */

// Paramètres par défaut du correcteur PD
#define PID_KP_DEFAUT           0.18f   // Gain proportionnel (ex: 1000 d'erreur -> 180 de PWM)
#define PID_KD_DEFAUT           1.20f   // Gain dérivé (amortissement des oscillations)
#define PID_ZONE_MORTE          15      // Tolérance au centre (sur [-1000, +1000])
#define PID_CORRECTION_MAX      255     // Saturation de la commande différentielle
#define PID_ALPHA_FILTRE_D      0.60f   // Lissage de la dérivée (1.0 = brut, 0.5 = filtré)


/* ============================================================================
 * 6. CADENCEMENT DU SYSTÈME (TEMPS RÉEL)
 * ============================================================================
 */

// Période d'actualisation de la boucle principale de contrôle (en millisecondes)
#define PERIODE_BOUCLE_MS           10  // Correspond à une fréquence de 100 Hz

#endif // CONFIG_H