#ifndef LINE_SENSOR_H
#define LINE_SENSOR_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @file line_sensor.h
 * @brief Module de détection optique au sol (7 capteurs IR : A0 à A6).
 *
 * Disposition physique des capteurs (vue de dessus, avant du robot vers le haut) :
 *
 *           ▲  Avant du robot (sens de marche)  ▲
 *   [A5]     [A4]     [A3]     [A2]     [A1]             [A6]    [A0]
 *  Ligne    Centre   Centre   Centre   Ligne            Ext.     Ext.
 *  Gauche   Gauche            Droit    Droit            Gauche   Droit
 *  (C5)     (C4)     (C3)     (C2)     (C1)             (C6)     (C0)
 *

 * Indexation interne : l'indice i (0..6) correspond directement à Ci / Ai.
 *
 * Convention d'erreur de position (barycentre sur A5..A1) :
 *   -1000 : ligne sous le capteur gauche (A5)
 *       0 : ligne centrée sous le capteur milieu (A3)
 *   +1000 : ligne sous le capteur droit (A1)
 *
 * Contrat d'utilisation :
 *   Appeler line_sensor_update() UNE seule fois par cycle, puis lire les
 *   résultats via line_sensor_get_data() ou les accesseurs unitaires.
 */

#define NB_LINE_SENSORS      7  // Nombre total de capteurs IR (A0 à A6)
#define NB_LINE_CENTRAUX     5  // Capteurs utilisés pour le barycentre (A1 à A5)

// Indices des capteurs externes dans les tableaux de taille NB_LINE_SENSORS
#define LINE_IDX_EXT_DROIT   0  // A0 (C0)
#define LINE_IDX_EXT_GAUCHE  6  // A6 (C6)

/**
 * @brief Classification instantanée des marques détectées par A0 et A6.
 */
typedef enum {
  LINE_MARK_NONE = 0,       // Aucune marque externe active
  LINE_MARK_DROITE,         // A0 noir seul : marque Départ / Arrivée (40 mm)
  LINE_MARK_GAUCHE,         // A6 noir seul : marque gauche isolée
  LINE_MARK_CROISEMENT_90   // A0 et A6 noirs simultanément : croisement à 90°
} LineMark;

/**
 * @brief Instantané complet issu du dernier appel à line_sensor_update().
 *
 * Tous les champs sont synchronisés sur la même acquisition matérielle.
 */
typedef struct {
  uint16_t raw_off[NB_LINE_SENSORS];       // Lectures ADC LEDs IR éteintes [0..1023]
  uint16_t raw_on[NB_LINE_SENSORS];        // Lectures ADC LEDs IR allumées [0..1023]
  int16_t  diff[NB_LINE_SENSORS];          // raw_off - raw_on (diagnostic IR-01 / IR-05)
  uint16_t raw[NB_LINE_SENSORS];           // Réflectance brute inversée [0..1023] (0=blanc, 1023=noir)
  uint16_t norm[NB_LINE_SENSORS];          // Valeur normalisée [0..1000] (0=blanc, 1000=noir)
  uint16_t cal_min[NB_LINE_SENSORS];       // Min observé lors du calibrage
  uint16_t cal_max[NB_LINE_SENSORS];       // Max observé lors du calibrage
  bool     calibrated[NB_LINE_SENSORS];    // true si cal_max > cal_min et amplitude >= LINE_SEUIL_AMP_MIN
  bool     all_calibrated;                 // true si les 7 capteurs sont calibrés
  bool     saturated[NB_LINE_SENSORS];     // true si saturation ambiante ou raw_on > raw_off (IR-04)
  int16_t  erreur;                         // Erreur latérale [-1000..+1000] (saturée si piste perdue)
  bool     piste_perdue;                   // true si aucun capteur central ne voit la ligne
  LineMark marque;                         // État instantané des capteurs externes A0 / A6
  uint16_t duration_us;                    // Durée d'exécution du dernier update() en µs (IR-10)
} LineSensorData;

// --- 1.) Cycle de vie et acquisition unique ---

/**
 * @brief Configure les broches matérielles et réinitialise le calibrage.
 */
void line_sensor_init(void);

/**
 * @brief Effectue une acquisition synchrone unique des 7 capteurs (D13 OFF/ON)
 *        et met à jour l'intégralité de la structure LineSensorData interne.
 */
void line_sensor_update(void);

// --- 2.) Calibrage ---

/**
 * @brief Réinitialise les bornes min/max et invalide le calibrage courant.
 */
void line_sensor_reset_calibration(void);

/**
 * @brief Acquiert un échantillon (via line_sensor_update()) et met à jour
 *        les bornes cal_min / cal_max de chaque capteur.
 *        À appeler en boucle pendant le balayage blanc / noir.
 */
void line_sensor_calibrer_pas(void);

// --- 3.) Accesseurs en lecture seule (aucune acquisition matérielle) ---

/**
 * @brief Retourne un pointeur constant vers les données du dernier update().
 */
const LineSensorData* line_sensor_get_data(void);

int16_t  line_sensor_get_erreur(void);
bool     line_sensor_is_piste_perdue(void);
LineMark line_sensor_get_marque(void);
bool     line_sensor_is_calibrated(void);
uint16_t line_sensor_get_raw_off(uint8_t index);
uint16_t line_sensor_get_raw_on(uint8_t index);
uint16_t line_sensor_get_raw(uint8_t index);
uint16_t line_sensor_get_norm(uint8_t index);
uint16_t line_sensor_get_cal_min(uint8_t index);
uint16_t line_sensor_get_cal_max(uint8_t index);
uint16_t line_sensor_get_duration_us(void);

#endif // LINE_SENSOR_H
