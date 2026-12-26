/**
 * @file test_obstacle.ino
 * @brief Banc de validation unitaire pour le capteur ultrason (HC-SR04).
 * 
 * Console Série : 115200 bauds.
 * Commandes :
 *   '1' : Flux continu (Distance en cm + État d'alerte + Jauge visuelle)
 *   '2' : Benchmark de temps d'exécution (vérifie la non-blocabilité pour le PID)
 *   's' : Stopper l'affichage continu
 */

#include <config.h>
#include <obstacle_sensor.h>

static uint8_t mode_actif = 0;

void afficher_menu(void) {
  Serial.println(F("\n======================================================="));
  Serial.println(F("         BANC DE TEST CAPTEUR OBSTACLE (HC-SR04)       "));
  Serial.println(F("======================================================="));
  Serial.println(F(" [1] Flux continu : Distance (cm) et Seuil d'arrêt"));
  Serial.println(F(" [2] Benchmark CPU : Mesure du temps d'appel en µs"));
  Serial.println(F(" [s] Arrêter le flux continu et afficher le menu"));
  Serial.println(F("=======================================================\n"));
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  obstacle_sensor_init();
  afficher_menu();
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    switch (c) {
      case '1':
        mode_actif = 1;
        Serial.println(F("\n--- FLUX CONTINU (Approchez votre main du capteur) ---"));
        break;
      case '2':
        mode_actif = 0;
        executer_benchmark_cpu();
        break;
      case 's':
      case 'S':
        mode_actif = 0;
        afficher_menu();
        break;
      default:
        break;
    }
  }

  if (mode_actif == 1) {
    afficher_flux_distance();
    delay(100);
  }
}

/**
 * TEST 1 : Affiche la distance, l'état logique et une barre de proximité
 */
void afficher_flux_distance(void) {
  uint16_t dist = obstacle_get_distance_cm();
  bool alerte   = obstacle_is_detected();

  Serial.print(F("Distance : "));
  if (dist < 100) Serial.print(' ');
  if (dist < 10)  Serial.print(' ');
  Serial.print(dist);
  Serial.print(F(" cm\t| Statut : "));
  Serial.print(alerte ? F("[STOP OBSTACLE !]") : F("[Voie libre]     "));

  // Jauge visuelle (1 bloc '#' tous les 5 cm)
  Serial.print(F("\t| ["));
  uint8_t nb_barres = dist / 5;
  for (uint8_t i = 0; i < 24; i++) {
    if (i < nb_barres) Serial.print('#');
    else               Serial.print('.');
  }
  Serial.println(']');
}

/**
 * TEST 2 : Mesure le temps pris par 1000 appels successifs à obstacle_is_detected()
 * Permet de vérifier que le cache de 40 ms évite de bloquer la boucle de régulation.
 */
void executer_benchmark_cpu(void) {
  Serial.println(F("\n--- BENCHMARK TEMPS D'EXÉCUTION (1000 appels en boucle) ---"));

  uint32_t t_debut = micros();
  uint32_t t_max_unitaire = 0;

  for (uint16_t i = 0; i < 1000; i++) {
    uint32_t t0 = micros();
    volatile bool detecte = obstacle_is_detected();
    (void)detecte;
    uint32_t duree = micros() - t0;

    if (duree > t_max_unitaire) {
      t_max_unitaire = duree;
    }
    delayMicroseconds(100); // Simule une boucle PID rapide
  }

  uint32_t t_total = micros() - t_debut;

  Serial.print(F("Temps moyen par appel (avec cache) : "));
  Serial.print((t_total - (1000UL * 100UL)) / 1000UL);
  Serial.println(F(" µs"));

  Serial.print(F("Temps maximal lors d'un vrai tir US : "));
  Serial.print(t_max_unitaire);
  Serial.println(F(" µs"));
  Serial.println(F("(Objectif : < 6000 µs au pire cas en champ libre)\n"));
}
