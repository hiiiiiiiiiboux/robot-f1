/**
 * @file test_line_sensor.ino
 * @brief Banc de validation, diagnostic matériel et calibrage des capteurs IR.
 * 
 * Console Série : 115200 bauds.
 * Commandes :
 *   '1' : Diagnostic matériel (vérifie si D13 et chaque LED A0..A4 fonctionnent)
 *   '2' : Lancer une séquence de calibrage Blanc / Noir (5 secondes)
 *   '3' : Afficher en continu les valeurs BRUTES (0 à 1023)
 *   '4' : Afficher en continu les valeurs NORMALISÉES (0 à 1000) + Barycentre
 *   '5' : Tester les déclencheurs logiques (Ligne d'arrêt et Piste perdue)
 *   's' : Stopper l'affichage continu et retourner au menu
 */

#include <config.h>
#include <line_sensor.h>

static uint8_t mode_actif = 0;

void afficher_menu(void) {
  Serial.println(F("\n======================================================="));
  Serial.println(F("       BANC DE TEST CAPTEURS DE LIGNE (A0 à A4)        "));
  Serial.println(F("======================================================="));
  Serial.println(F(" [1] Diagnostic matériel LED IR (Détection piste A3 coupée)"));
  Serial.println(F(" [2] Calibrer les capteurs sur la bâche (5 secondes)"));
  Serial.println(F(" [3] Flux continu : Valeurs BRUTES (ADC 0-1023)"));
  Serial.println(F(" [4] Flux continu : Valeurs NORMALISÉES + Erreur Position"));
  Serial.println(F(" [5] Flux continu : Détection Marque d'arrêt / Perte piste"));
  Serial.println(F(" [s] Arrêter le flux continu et revenir au menu"));
  Serial.println(F("=======================================================\n"));
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  line_sensor_init();
  afficher_menu();
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    switch (c) {
      case '1': mode_actif = 0; executer_diagnostic_led(); break;
      case '2': mode_actif = 0; executer_calibrage(); break;
      case '3': mode_actif = 3; break;
      case '4': mode_actif = 4; break;
      case '5': mode_actif = 5; break;
      case 's':
      case 'S':
        mode_actif = 0;
        afficher_menu();
        break;
      default: break;
    }
  }

  if (mode_actif == 3) {
    afficher_flux_brut();
    delay(150);
  } else if (mode_actif == 4) {
    afficher_flux_normalise();
    delay(150);
  } else if (mode_actif == 5) {
    afficher_flux_logique();
    delay(150);
  }
}

/**
 * TEST 1 : Vérifie que l'allumage de D13 provoque bien une chute de tension
 * sur chaque capteur placé au-dessus d'une feuille blanche.
 */
void executer_diagnostic_led(void) {
  static const uint8_t pins[NB_LINE_SENSORS] = {
    PIN_LINE_A0, PIN_LINE_A1, PIN_LINE_A2, PIN_LINE_A3, PIN_LINE_A4
  };

  Serial.println(F("\n--- DIAGNOSTIC MATÉRIEL (POSEZ LE ROBOT SUR DU BLANC) ---"));
  delay(1000);

  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    digitalWrite(PIN_LINE_PILOTE, LOW);
    delay(5);
    int val_off = analogRead(pins[i]);

    digitalWrite(PIN_LINE_PILOTE, HIGH);
    delay(5);
    int val_on = analogRead(pins[i]);

    digitalWrite(PIN_LINE_PILOTE, LOW);
    int delta = val_off - val_on;

    Serial.print(F("Capteur A")); Serial.print(i);
    Serial.print(F(" | LED OFF: ")); Serial.print(val_off);
    Serial.print(F("\t| LED ON: ")); Serial.print(val_on);
    Serial.print(F("\t| Delta: ")); Serial.print(delta);

    if (delta > 150) {
      Serial.println(F("\t-> [OK]"));
    } else {
      Serial.println(F("\t-> [ERREUR : LED éteinte, piste coupée ou posé sur du noir]"));
    }
  }
}

/**
 * TEST 2 : Balayage de calibrage pendant 5 secondes
 */
void executer_calibrage(void) {
  Serial.println(F("\n--- CALIBRAGE EN COURS (5 SECONDES) ---"));
  Serial.println(F("Balayez tous les capteurs de gauche à droite sur la ligne noire et le blanc..."));

  line_sensor_reset_calibration();
  uint32_t t_debut = millis();

  while (millis() - t_debut < 5000) {
    line_sensor_calibrer_pas();
    delay(10);
  }

  Serial.println(F("Calibrage terminé ! Lancez le mode [4] pour vérifier l'échelle 0-1000.\n"));
}

/**
 * TEST 3 : Lecture brute
 */
void afficher_flux_brut(void) {
  uint16_t b[NB_LINE_SENSORS];
  line_sensor_lire_brut(b);

  Serial.print(F("BRUT | A0:")); Serial.print(b[0]);
  Serial.print(F("\tA1:"));      Serial.print(b[1]);
  Serial.print(F("\t| A2:"));    Serial.print(b[2]);
  Serial.print(F("\tA3:"));      Serial.print(b[3]);
  Serial.print(F("\tA4:"));      Serial.println(b[4]);
}

/**
 * TEST 4 : Lecture normalisée + Erreur barycentre
 */
void afficher_flux_normalise(void) {
  uint16_t n[NB_LINE_SENSORS];
  line_sensor_lire_normalise(n);
  int16_t err = line_sensor_get_erreur_position();

  Serial.print(F("NORM | A0:")); Serial.print(n[0]);
  Serial.print(F("\tA1:"));      Serial.print(n[1]);
  Serial.print(F("\t| A2:"));    Serial.print(n[2]);
  Serial.print(F("\tA3:"));      Serial.print(n[3]);
  Serial.print(F("\tA4:"));      Serial.print(n[4]);
  Serial.print(F("\t|| ERREUR: ")); Serial.println(err);
}

/**
 * TEST 5 : Test des drapeaux logiques
 */
void afficher_flux_logique(void) {
  int16_t err = line_sensor_get_erreur_position();
  bool arret  = line_sensor_is_ligne_arret();
  bool perdue = line_sensor_is_piste_perdue();

  Serial.print(F("Erreur: ")); Serial.print(err);
  Serial.print(F("\t| Ligne d'arrêt: ")); Serial.print(arret ? F("OUI [STOP]") : F("non"));
  Serial.print(F("\t| Piste perdue: "));  Serial.println(perdue ? F("OUI [ALERTE]") : F("non"));
}