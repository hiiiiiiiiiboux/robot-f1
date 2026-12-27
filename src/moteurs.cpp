/**
 * @file moteurs.cpp
 * @brief Implémentation du contrôle des 2 moteurs DC via pont en H L293D.
 */

#include "moteurs.h"
#include "config.h"
#include <Arduino.h>

// Mémorisation de la dernière consigne appliquée (pour inverser dans le bon sens
// lors du freinage actif sans jamais faire repartir un robot déjà arrêté).
static int16_t s_last_gauche = 0;
static int16_t s_last_droite = 0;

// Applique une consigne déjà bornée [-VITESSE_MAX_AUTORISEE..+VITESSE_MAX_AUTORISEE]
// à une voie du pont en H.
static void appliquer_roue(uint8_t pin_in1, uint8_t pin_in2, uint8_t pin_pwm, int16_t vitesse) {
  if (vitesse > 0) {
    digitalWrite(pin_in1, HIGH);
    digitalWrite(pin_in2, LOW);
    analogWrite(pin_pwm, vitesse);
  } else if (vitesse < 0) {
    digitalWrite(pin_in1, LOW);
    digitalWrite(pin_in2, HIGH);
    analogWrite(pin_pwm, -vitesse);
  } else {
    // Arrêt explicite roue libre pour vitesse == 0 (cohérent avec MOT-01)
    digitalWrite(pin_in1, LOW);
    digitalWrite(pin_in2, LOW);
    analogWrite(pin_pwm, 0);
  }
}

void moteurs_init(void) {
  // Positionnement des niveaux logiques sûrs avant activation des sorties
  digitalWrite(PIN_MOTEUR_IN_R1, LOW);
  digitalWrite(PIN_MOTEUR_IN_R2, LOW);
  digitalWrite(PIN_MOTEUR_IN_L1, LOW);
  digitalWrite(PIN_MOTEUR_IN_L2, LOW);
  digitalWrite(PIN_MOTEUR_PWM_R, LOW);
  digitalWrite(PIN_MOTEUR_PWM_L, LOW);

  pinMode(PIN_MOTEUR_IN_R1, OUTPUT);
  pinMode(PIN_MOTEUR_IN_R2, OUTPUT);
  pinMode(PIN_MOTEUR_IN_L1, OUTPUT);
  pinMode(PIN_MOTEUR_IN_L2, OUTPUT);
  pinMode(PIN_MOTEUR_PWM_R, OUTPUT);
  pinMode(PIN_MOTEUR_PWM_L, OUTPUT);

  moteurs_roue_libre(); // État initial sûr : PWM = 0, aucun mouvement (MOT-01)
}

void moteurs_set_speed(int16_t vitesse_gauche, int16_t vitesse_droite) {
  vitesse_gauche = constrain(vitesse_gauche, -VITESSE_MAX_AUTORISEE, VITESSE_MAX_AUTORISEE);
  vitesse_droite = constrain(vitesse_droite, -VITESSE_MAX_AUTORISEE, VITESSE_MAX_AUTORISEE);

  appliquer_roue(PIN_MOTEUR_IN_L1, PIN_MOTEUR_IN_L2, PIN_MOTEUR_PWM_L, vitesse_gauche);
  appliquer_roue(PIN_MOTEUR_IN_R1, PIN_MOTEUR_IN_R2, PIN_MOTEUR_PWM_R, vitesse_droite);

  s_last_gauche = vitesse_gauche;
  s_last_droite = vitesse_droite;
}

void moteurs_roue_libre(void) {
  digitalWrite(PIN_MOTEUR_IN_L1, LOW);
  digitalWrite(PIN_MOTEUR_IN_L2, LOW);
  digitalWrite(PIN_MOTEUR_IN_R1, LOW);
  digitalWrite(PIN_MOTEUR_IN_R2, LOW);
  analogWrite(PIN_MOTEUR_PWM_L, 0);
  analogWrite(PIN_MOTEUR_PWM_R, 0);

  s_last_gauche = 0;
  s_last_droite = 0;
}

void moteurs_frein_magnetique(void) {
  digitalWrite(PIN_MOTEUR_IN_L1, LOW);
  digitalWrite(PIN_MOTEUR_IN_L2, LOW);
  digitalWrite(PIN_MOTEUR_IN_R1, LOW);
  digitalWrite(PIN_MOTEUR_IN_R2, LOW);
  analogWrite(PIN_MOTEUR_PWM_L, 255);
  analogWrite(PIN_MOTEUR_PWM_R, 255);

  s_last_gauche = 0;
  s_last_droite = 0;
}

void moteurs_freiner(void) {
  if (s_last_gauche != 0 || s_last_droite != 0) {
    // Phase 1 : inversion de polarité proportionnelle à la dernière vitesse
    appliquer_roue(PIN_MOTEUR_IN_L1, PIN_MOTEUR_IN_L2, PIN_MOTEUR_PWM_L, -s_last_gauche);
    appliquer_roue(PIN_MOTEUR_IN_R1, PIN_MOTEUR_IN_R2, PIN_MOTEUR_PWM_R, -s_last_droite);
    delay(MOTEUR_DUREE_FREIN_ACTIF_MS);
  }

  // Phase 2 : verrouillage par court-circuit magnétique (EN = 255, IN1 == IN2)
  moteurs_frein_magnetique();
}
