#ifndef MOTEURS_H
#define MOTEURS_H

#include <stdint.h>

/**
 * @file moteurs.h
 * @brief Pilote matériel (Couche 1) du double pont en H L293D.
 *
 * Broches pilotées (définies dans config.h) :
 *   - Moteur droit  : D2 (IN_R1), D3 (IN_R2), D9  (PWM_R)
 *   - Moteur gauche : D4 (IN_L1), D5 (IN_L2), D10 (PWM_L)
 *
 * Contrat :
 *   - moteurs_init() place toutes les sorties à LOW / PWM = 0 (MOT-01).
 *   - moteurs_set_speed() applique la consigne brute écrêtée à
 *     [-VITESSE_MAX_AUTORISEE, +VITESSE_MAX_AUTORISEE] sans seuil min (MOT-05/06).
 *   - moteurs_freiner() réalise un freinage actif (inversion 150 ms si le robot
 *     roulait, puis court-circuit magnétique) (MOT-09).
 */

/**
 * @brief Initialise les broches du L293D dans un état sûr (roue libre, PWM = 0).
 */
void moteurs_init(void);

/**
 * @brief Applique une consigne brute de vitesse aux deux roues.
 *
 * @param vitesse_gauche Consigne roue gauche (-255 = recul max, +255 = avance max, 0 = roue libre).
 * @param vitesse_droite Consigne roue droite (-255 = recul max, +255 = avance max, 0 = roue libre).
 */
void moteurs_set_speed(int16_t vitesse_gauche, int16_t vitesse_droite);

/**
 * @brief Coupe les deux moteurs en roue libre (IN1 = IN2 = LOW, EN/PWM = 0).
 *        Aucune inversion de polarité, non bloquant.
 */
void moteurs_roue_libre(void);

/**
 * @brief Place les deux moteurs en court-circuit magnétique (IN1 = IN2 = LOW, EN/PWM = 255).
 *        Aucune inversion de polarité, non bloquant.
 */
void moteurs_frein_magnetique(void);

/**
 * @brief Freinage actif d'arrivée / d'urgence.
 *
 * Inverse la polarité de chaque roue qui était en mouvement pendant
 * MOTEUR_DUREE_FREIN_ACTIF_MS (150 ms), puis passe en court-circuit magnétique.
 * Si les deux roues étaient déjà à l'arrêt, passe directement en frein magnétique
 * sans bloquer ni repartir en arrière.
 */
void moteurs_freiner(void);

#endif // MOTEURS_H
