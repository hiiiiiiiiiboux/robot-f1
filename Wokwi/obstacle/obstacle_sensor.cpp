/**
 * @file obstacle_sensor.cpp
 * @brief Implémentation de la détection d'obstacles par ultrason (HC-SR04) avec cache temporel.
 */

#include "obstacle_sensor.h"
#include "config.h"
#include <Arduino.h>
#include <NewPing.h>

// Instance privée du gestionnaire ultrason NewPing
static NewPing _sonar(PIN_US_FRONT_TRIG, PIN_US_FRONT_ECHO, OBSTACLE_DISTANCE_MAX_CM);

// Variables d'état internes (cache de mesure et filtrage)
static uint16_t _derniere_distance_cm = OBSTACLE_DISTANCE_MAX_CM; //dernière distance lue par le capteur à l'obstacle
static uint32_t _dernier_tir_ms       = 0; //dernier instant t où on a utilisé le tir ultrason
static uint8_t  _compteur_confirm     = 0; //Compteur de mesures identiques successives pour s'assurer d'une mesure fiable
static bool     _etat_obstacle        = false;

void obstacle_sensor_init(void) {
  _derniere_distance_cm = OBSTACLE_DISTANCE_MAX_CM;
  _dernier_tir_ms       = 0;
  _compteur_confirm     = 0;
  _etat_obstacle        = false;

  // Effectue une première lecture initiale au démarrage
  obstacle_get_distance_cm();
}

uint16_t obstacle_get_distance_cm(void) {
  uint32_t current_time = millis();

  // Ne déclenche une mesure physique que si la période de garde (40 ms) est écoulée
  if ((current_time - _dernier_tir_ms) >= OBSTACLE_PERIODE_MESURE_MS) {
    _dernier_tir_ms = current_time;

    unsigned int lecture_brute = _sonar.ping_cm();

    // NewPing renvoie 0 si aucun écho n'est reçu avant la distance maximale
    if (lecture_brute == 0 || lecture_brute > OBSTACLE_DISTANCE_MAX_CM) {
      _derniere_distance_cm = OBSTACLE_DISTANCE_MAX_CM;
    } else {
      _derniere_distance_cm = (uint16_t)lecture_brute;
    }

    // Mise à jour du filtre anti-faux-positifs (2 mesures consécutives requises)
    if (_derniere_distance_cm <= DISTANCE_SECURITE_OBSTACLE_CM) {
      if (_compteur_confirm < 2) {
        _compteur_confirm++;
      }
      if (_compteur_confirm >= 2) {
        _etat_obstacle = true;
      }
    } else {
      _compteur_confirm = 0;
      _etat_obstacle    = false;
    }
  }

  return _derniere_distance_cm;
}

bool obstacle_is_detected(void) {
  // Rafraîchit automatiquement la mesure si l'intervalle de 40 ms est dépassé
  obstacle_get_distance_cm();
  return _etat_obstacle;
}




//SR04 UltrasonFront = SR04(PIN_ULTRA_FRONT_ECHO,PIN_ULTRA_FRONT_TRIG);  // Défintion de l'ultrason de devant
//SR04 UltrasonLeft = SR04(PIN_ULTRA_LEFT_ECHO,PIN_ULTRA_LEFT_TRIG);  // Défintion de l'ultrason de gauche

//long distance_devant;  // distance_devant = UltrasonFront.Distance();
//long distance_gauche;  // distance_gauche = UltrasonLeft.Distance();



/*
Implémentation future: passer en interuption au lieu de blocage pour gagner en rapidité
*/