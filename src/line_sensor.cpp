/**
 * @file line_sensor.cpp
 * @brief Implémentation de la couche HAL / interprétation locale des 7 capteurs IR.
 *
 * Respecte le contrat de documentation.md :
 *   - Une seule acquisition matérielle par cycle via line_sensor_update().
 *   - Détection synchrone par D13 (Q1) pour rejeter la lumière ambiante (Ch.10).
 *   - Aucun underflow uint16_t ni division par zéro à l'état non calibré (IR-02).
 *   - Réflectance brute bornée dans [0, 1023] sans fausse bascule vers blanc (IR-04).
 *   - Accesseurs strictement en lecture seule sur la structure interne s_data.
 */

#include "line_sensor.h"
#include "config.h"
#include <Arduino.h>

// Correspondance directe indice i -> broche Ai (C0..C6)
static const uint8_t SENSOR_PINS[NB_LINE_SENSORS] = {
  PIN_LINE_A0, // Index 0 (C0) : Externe Droit
  PIN_LINE_A1, // Index 1 (C1) : Ligne Droit
  PIN_LINE_A2, // Index 2 (C2) : Ligne Centre-Droit
  PIN_LINE_A3, // Index 3 (C3) : Ligne Centre
  PIN_LINE_A4, // Index 4 (C4) : Ligne Centre-Gauche
  PIN_LINE_A5, // Index 5 (C5) : Ligne Gauche
  PIN_LINE_A6  // Index 6 (C6) : Externe Gauche (analog-only sur ATmega328P)
};

// Indices et poids uniformes des 5 capteurs centraux (A5..A1)
// Convention : négatif = gauche (A5), 0 = centre (A3), positif = droite (A1)
static const uint8_t INDICES_CENTRAUX[NB_LINE_CENTRAUX] = {
  5, // A5 : Ligne Gauche
  4, // A4 : Ligne Centre-Gauche
  3, // A3 : Ligne Centre
  2, // A2 : Ligne Centre-Droit
  1  // A1 : Ligne Droit
};

static const int32_t POIDS_CENTRAUX[NB_LINE_CENTRAUX] = {
  -1000, -500, 0, 500, 1000
};

// État interne unique mis à jour exclusivement par line_sensor_update()
static LineSensorData s_data;

// Mémorisation de la dernière erreur valide pour saturer en cas de perte de piste
static int16_t s_derniere_erreur = 0;

// Met à jour les drapeaux calibrated[i] et all_calibrated sans risque d'underflow
static void maj_etat_calibration(void) {
  bool tous_ok = true;

  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    bool ok = (s_data.cal_max[i] > s_data.cal_min[i]) &&
              ((s_data.cal_max[i] - s_data.cal_min[i]) >= LINE_SEUIL_AMP_MIN);
    s_data.calibrated[i] = ok;
    if (!ok) {
      tous_ok = false;
    }
  }

  s_data.all_calibrated = tous_ok;
}

void line_sensor_init(void) {
  pinMode(PIN_LINE_PILOTE, OUTPUT);
  digitalWrite(PIN_LINE_PILOTE, LOW); // LEDs IR éteintes au repos

  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    // Sur Arduino Nano (ATmega328P), A6 (ADC6) est une entrée purement analogique
    if (SENSOR_PINS[i] != A6) {
      pinMode(SENSOR_PINS[i], INPUT);
    }
  }

  // Remise à zéro de la structure d'état interne
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    s_data.raw_off[i]   = 0;
    s_data.raw_on[i]    = 0;
    s_data.diff[i]      = 0;
    s_data.raw[i]       = 0;
    s_data.norm[i]      = 0;
    s_data.saturated[i] = false;
  }
  s_data.erreur       = 0;
  s_data.piste_perdue = false;
  s_data.marque       = LINE_MARK_NONE;
  s_data.duration_us  = 0;
  s_derniere_erreur   = 0;

  line_sensor_reset_calibration();
}

void line_sensor_reset_calibration(void) {
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    s_data.cal_min[i]    = 1023; // Sera abaissé sur le blanc
    s_data.cal_max[i]    = 0;    // Sera relevé sur le noir
    s_data.calibrated[i] = false;
  }
  s_data.all_calibrated = false;
}

void line_sensor_update(void) {
  uint32_t t_debut = micros();

  // 1. Mesure de la composante lumineuse ambiante (LEDs IR éteintes)
  digitalWrite(PIN_LINE_PILOTE, LOW);
  delayMicroseconds(LINE_DELAI_ETABLISSEMENT_US);
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    s_data.raw_off[i] = (uint16_t)analogRead(SENSOR_PINS[i]);
  }

  // 2. Mesure avec émission IR active (LEDs IR allumées)
  digitalWrite(PIN_LINE_PILOTE, HIGH);
  delayMicroseconds(LINE_DELAI_ETABLISSEMENT_US);
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    s_data.raw_on[i] = (uint16_t)analogRead(SENSOR_PINS[i]);
  }

  // 3. Extinction immédiate des LEDs IR
  digitalWrite(PIN_LINE_PILOTE, LOW);

  // 4. Soustraction ambiante et normalisation [0..1000]
  //    Physique : sur le blanc, raw_on chute fortement (diff élevé).
  //    Convention : raw et norm sont inversés -> 0 = blanc, max = noir.
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    int16_t delta = (int16_t)s_data.raw_off[i] - (int16_t)s_data.raw_on[i];
    s_data.diff[i] = delta;

    // Signalement de saturation ambiante ou d'inversion due au bruit (IR-04)
    s_data.saturated[i] = (delta < 0) || (s_data.raw_off[i] < LINE_SEUIL_SATURATION_OFF);

    // Saturation de la réflexion utile dans [0..1023] :
    // si raw_on >= raw_off (noir ou bruit), on évite tout underflow et toute
    // bascule artificielle vers un faux blanc (0).
    uint16_t reflexion = (delta <= 0) ? 0 : (uint16_t)delta;
    if (reflexion > 1023) {
      reflexion = 1023;
    }
    s_data.raw[i] = (uint16_t)(1023 - reflexion);

    // Normalisation sécurisée (IR-02 et IR-06)
    if (!s_data.calibrated[i]) {
      // Cadrage par défaut [0, 1023] -> [0, 1000] sans division par zéro
      s_data.norm[i] = (uint16_t)(((uint32_t)s_data.raw[i] * 1000UL) / 1023UL);
    } else {
      uint16_t amplitude = s_data.cal_max[i] - s_data.cal_min[i];
      int32_t v = ((int32_t)s_data.raw[i] - (int32_t)s_data.cal_min[i]) * 1000L /
                  (int32_t)amplitude;
      if (v < 0)    v = 0;
      if (v > 1000) v = 1000;
      s_data.norm[i] = (uint16_t)v;
    }
  }

  // 5. Calcul du barycentre sur les 5 capteurs centraux (A5..A1) (IR-07 / IR-08)
  int32_t numerateur   = 0;
  int32_t denominateur = 0;
  bool    ligne_vue    = false;

  for (uint8_t k = 0; k < NB_LINE_CENTRAUX; k++) {
    uint16_t valeur = s_data.norm[INDICES_CENTRAUX[k]];

    if (valeur > SEUIL_CONTRASTE_LIGNE) {
      ligne_vue = true;
    }

    if (valeur > LINE_SEUIL_BRUIT) {
      numerateur   += (int32_t)valeur * POIDS_CENTRAUX[k];
      denominateur += (int32_t)valeur;
    }
  }

  if (!ligne_vue || denominateur == 0) {
    s_data.piste_perdue = true;
    // Saturation dans la dernière direction connue
    s_data.erreur = (s_derniere_erreur >= 0) ? 1000 : -1000;
  } else {
    s_data.piste_perdue = false;
    int32_t err = numerateur / denominateur;
    if (err < -1000) err = -1000;
    if (err >  1000) err =  1000;
    s_data.erreur     = (int16_t)err;
    s_derniere_erreur = s_data.erreur;
  }

  // 6. Classification instantanée des capteurs externes A0 (droit) et A6 (gauche) (IR-09)
  bool ext_droit  = (s_data.norm[LINE_IDX_EXT_DROIT]  > SEUIL_CONTRASTE_LIGNE);
  bool ext_gauche = (s_data.norm[LINE_IDX_EXT_GAUCHE] > SEUIL_CONTRASTE_LIGNE);

  if (ext_droit && ext_gauche) {
    s_data.marque = LINE_MARK_CROISEMENT_90;
  } else if (ext_droit) {
    s_data.marque = LINE_MARK_DROITE;
  } else if (ext_gauche) {
    s_data.marque = LINE_MARK_GAUCHE;
  } else {
    s_data.marque = LINE_MARK_NONE;
  }

  // 7. Mesure du temps d'exécution du cycle complet (IR-10)
  uint32_t elapsed = micros() - t_debut;
  s_data.duration_us = (elapsed > 65535UL) ? 65535U : (uint16_t)elapsed;
}

void line_sensor_calibrer_pas(void) {
  line_sensor_update();

  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    if (s_data.raw[i] < s_data.cal_min[i]) {
      s_data.cal_min[i] = s_data.raw[i];
    }
    if (s_data.raw[i] > s_data.cal_max[i]) {
      s_data.cal_max[i] = s_data.raw[i];
    }
  }

  maj_etat_calibration();
}

// --- Accesseurs en lecture seule (aucun accès matériel) ---

const LineSensorData* line_sensor_get_data(void) {
  return &s_data;
}

int16_t line_sensor_get_erreur(void) {
  return s_data.erreur;
}

bool line_sensor_is_piste_perdue(void) {
  return s_data.piste_perdue;
}

LineMark line_sensor_get_marque(void) {
  return s_data.marque;
}

bool line_sensor_is_calibrated(void) {
  return s_data.all_calibrated;
}

uint16_t line_sensor_get_raw_off(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.raw_off[index] : 0;
}

uint16_t line_sensor_get_raw_on(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.raw_on[index] : 0;
}

uint16_t line_sensor_get_raw(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.raw[index] : 0;
}

uint16_t line_sensor_get_norm(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.norm[index] : 0;
}

uint16_t line_sensor_get_cal_min(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.cal_min[index] : 0;
}

uint16_t line_sensor_get_cal_max(uint8_t index) {
  return (index < NB_LINE_SENSORS) ? s_data.cal_max[index] : 0;
}

uint16_t line_sensor_get_duration_us(void) {
  return s_data.duration_us;
}
