/**
 * @file sketch.ino
 * @brief Banc de test des 7 capteurs IR (A0 à A6) — SIMULATION WOKWI.
 *
 * Aligné sur examples/test_IR/test_IR.ino avec includes locaux ("...").
 * Console Série : 115200 bauds.
 *
 * Note Wokwi : les potentiomètres ne réagissent pas à la LED D13, donc
 * DIFF vaut 0 sur le test [1] (IR-01 et IR-05 sont à valider sur le matériel réel).
 */

#include "config.h"
#include "line_sensor.h"

static const int16_t  DIAG_SEUIL_DELTA_MIN = 150;
static const uint16_t BENCH_NB_CYCLES      = 200;
static const uint32_t CALIB_DUREE_MS       = 15000;
static const uint32_t FLUX_PERIODE_MS      = 150;

static uint8_t mode_actif = 0;

static const __FlashStringHelper* marque_to_str(LineMark m) {
  switch (m) {
    case LINE_MARK_CROISEMENT_90: return F("CROISEMENT_90");
    case LINE_MARK_DROITE:        return F("MARQUE_DROITE");
    case LINE_MARK_GAUCHE:        return F("MARQUE_GAUCHE");
    default:                      return F("NONE");
  }
}

static void afficher_menu(void) {
  Serial.println(F("\n========================================================"));
  Serial.println(F("  BANC DE TEST WOKWI — CAPTEURS DE LIGNE (A0 à A6)      "));
  Serial.println(F("========================================================"));
  Serial.println(F(" [1] Diagnostic matériel statique (IR-01/04/05)"));
  Serial.println(F(" [2] Test état non calibré (IR-02)"));
  Serial.println(F(" [3] Calibrer les capteurs sur la piste - 15 s (IR-03)"));
  Serial.println(F(" [4] Flux continu : OFF/ON/DIFF/RAW/SAT (IR-01/04/05)"));
  Serial.println(F(" [5] Flux continu : NORM [A5..A1 | A6 A0] + ERR (IR-06/07)"));
  Serial.println(F(" [6] Flux continu : Marques / Perte piste (IR-08/09)"));
  Serial.println(F(" [7] Benchmark durée d'update() - 200 cycles (IR-10)"));
  Serial.println(F(" [s] Arrêter le flux continu et revenir au menu"));
  Serial.println(F("========================================================\n"));
}

static void executer_diagnostic(void) {
  Serial.println(F("\n--- DIAGNOSTIC MATÉRIEL (WOKWI : DIFF=0 attendu avec potards) ---"));
  delay(200);

  line_sensor_update();
  const LineSensorData* d = line_sensor_get_data();
  bool tous_ok = true;

  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    Serial.print(F("C")); Serial.print(i);
    Serial.print(F(" (A")); Serial.print(i); Serial.print(F(")"));
    Serial.print(F(" | OFF:"));  Serial.print(d->raw_off[i]);
    Serial.print(F("\t| ON:"));  Serial.print(d->raw_on[i]);
    Serial.print(F("\t| DIFF:")); Serial.print(d->diff[i]);
    Serial.print(F("\t| SAT:"));  Serial.print(d->saturated[i] ? F("OUI") : F("non"));

    if (d->diff[i] >= DIAG_SEUIL_DELTA_MIN && !d->saturated[i]) {
      Serial.println(F("\t-> [OK]"));
    } else {
      tous_ok = false;
      Serial.println(F("\t-> [FAIL : normal sur potards Wokwi, à valider sur robot]"));
    }
  }

  Serial.print(F("Durée acquisition : "));
  Serial.print(d->duration_us);
  Serial.println(F(" us"));
  Serial.println(tous_ok ? F("Résultat IR-01 : PASS") : F("Résultat IR-01 : FAIL"));
}

static void tester_non_calibre(void) {
  Serial.println(F("\n--- TEST ÉTAT NON CALIBRÉ (IR-02) ---"));

  line_sensor_reset_calibration();
  line_sensor_update();
  const LineSensorData* d = line_sensor_get_data();

  bool ok = !line_sensor_is_calibrated();
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    bool raw_ok  = (d->raw[i] <= 1023);
    bool norm_ok = (d->norm[i] <= 1000);
    bool cal_ok  = !d->calibrated[i];

    Serial.print(F("A")); Serial.print(i);
    Serial.print(F(" | min:"));  Serial.print(d->cal_min[i]);
    Serial.print(F(" max:"));    Serial.print(d->cal_max[i]);
    Serial.print(F(" | raw:"));  Serial.print(d->raw[i]);
    Serial.print(F(" | norm:")); Serial.print(d->norm[i]);
    Serial.print(F(" | cal:"));  Serial.println(d->calibrated[i] ? F("OUI") : F("non"));

    if (!raw_ok || !norm_ok || !cal_ok) {
      ok = false;
    }
  }

  Serial.print(F("Alerte calibration absente (is_calibrated == false) : "));
  Serial.println(!line_sensor_is_calibrated() ? F("OUI") : F("NON"));
  Serial.println(ok ? F("Résultat IR-02 : PASS") : F("Résultat IR-02 : FAIL"));
}

static void executer_calibrage(void) {
  Serial.println(F("\n--- CALIBRAGE EN COURS (15 SECONDES) ---"));
  Serial.println(F("Tournez les 7 potentiomètres (A0 à A6) vers min puis max..."));

  line_sensor_reset_calibration();
  uint32_t t_debut = millis();

  while (millis() - t_debut < CALIB_DUREE_MS) {
    line_sensor_calibrer_pas();
    delay(10);
  }

  const LineSensorData* d = line_sensor_get_data();
  Serial.println(F("\n--- BILAN CALIBRAGE (IR-03) ---"));
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    int32_t amp = (int32_t)d->cal_max[i] - (int32_t)d->cal_min[i];
    Serial.print(F("A")); Serial.print(i);
    Serial.print(F(" | min:"));  Serial.print(d->cal_min[i]);
    Serial.print(F("\tmax:"));   Serial.print(d->cal_max[i]);
    Serial.print(F("\t| amp:")); Serial.print(amp);
    Serial.println(d->calibrated[i] ? F("\t-> [OK]") : F("\t-> [FAIL : amplitude insuffisante]"));
  }

  Serial.println(line_sensor_is_calibrated()
                 ? F("Résultat IR-03 : PASS (7/7 calibrés)")
                 : F("Résultat IR-03 : FAIL (calibrage incomplet)"));
}

static void afficher_flux_brut(void) {
  line_sensor_update();
  const LineSensorData* d = line_sensor_get_data();

  Serial.print(F("RAW(DIFF) |"));
  for (uint8_t i = 0; i < NB_LINE_SENSORS; i++) {
    Serial.print(F(" A")); Serial.print(i); Serial.print(F(":"));
    Serial.print(d->raw[i]);
    Serial.print(F("(")); Serial.print(d->diff[i]); Serial.print(F(")"));
    if (d->saturated[i]) {
      Serial.print(F("*"));
    }
  }
  Serial.print(F(" | ")); Serial.print(d->duration_us); Serial.println(F("us"));
}

static void afficher_flux_normalise(void) {
  line_sensor_update();
  const LineSensorData* d = line_sensor_get_data();

  if (!line_sensor_is_calibrated()) {
    Serial.print(F("[NON CAL] "));
  }
  Serial.print(F("NORM G->D | A5:")); Serial.print(d->norm[5]);
  Serial.print(F(" A4:"));            Serial.print(d->norm[4]);
  Serial.print(F(" A3:"));            Serial.print(d->norm[3]);
  Serial.print(F(" A2:"));            Serial.print(d->norm[2]);
  Serial.print(F(" A1:"));            Serial.print(d->norm[1]);
  Serial.print(F(" | A6:"));          Serial.print(d->norm[6]);
  Serial.print(F(" A0:"));            Serial.print(d->norm[0]);
  Serial.print(F(" || ERR:"));        Serial.print(d->erreur);
  if (d->piste_perdue) {
    Serial.print(F(" [PERDUE]"));
  }
  Serial.println();
}

static void afficher_flux_logique(void) {
  line_sensor_update();

  Serial.print(F("ERR: "));
  Serial.print(line_sensor_get_erreur());
  Serial.print(F("\t| Perdue: "));
  Serial.print(line_sensor_is_piste_perdue() ? F("OUI [ALERTE]") : F("non"));
  Serial.print(F("\t| Marque: "));
  Serial.print(marque_to_str(line_sensor_get_marque()));
  Serial.print(F("\t| A6:")); Serial.print(line_sensor_get_norm(LINE_IDX_EXT_GAUCHE));
  Serial.print(F(" A0:"));    Serial.println(line_sensor_get_norm(LINE_IDX_EXT_DROIT));
}

static void executer_benchmark(void) {
  Serial.println(F("\n--- BENCHMARK TEMPS RÉEL (IR-10) ---"));

  uint16_t min_us = 65535U;
  uint16_t max_us = 0;
  uint32_t sum_us = 0;

  for (uint16_t k = 0; k < BENCH_NB_CYCLES; k++) {
    line_sensor_update();
    uint16_t dt = line_sensor_get_duration_us();
    if (dt < min_us) min_us = dt;
    if (dt > max_us) max_us = dt;
    sum_us += dt;
  }

  uint32_t moy_us    = sum_us / BENCH_NB_CYCLES;
  uint32_t budget_us = (uint32_t)PERIODE_BOUCLE_MS * 1000UL;

  Serial.print(F("Cycles : "));        Serial.println(BENCH_NB_CYCLES);
  Serial.print(F("Min : "));           Serial.print(min_us);    Serial.println(F(" us"));
  Serial.print(F("Moy : "));           Serial.print(moy_us);    Serial.println(F(" us"));
  Serial.print(F("Max : "));           Serial.print(max_us);    Serial.println(F(" us"));
  Serial.print(F("Budget boucle : ")); Serial.print(budget_us); Serial.println(F(" us"));
  Serial.println((max_us < budget_us) ? F("Résultat IR-10 : PASS") : F("Résultat IR-10 : FAIL"));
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
      case '1': mode_actif = 0; executer_diagnostic();  break;
      case '2': mode_actif = 0; tester_non_calibre();   break;
      case '3': mode_actif = 0; executer_calibrage();   break;
      case '4': mode_actif = 4; break;
      case '5': mode_actif = 5; break;
      case '6': mode_actif = 6; break;
      case '7': mode_actif = 0; executer_benchmark();   break;
      case 's':
      case 'S':
        mode_actif = 0;
        afficher_menu();
        break;
      default: break;
    }
  }

  if (mode_actif == 4) {
    afficher_flux_brut();
    delay(FLUX_PERIODE_MS);
  } else if (mode_actif == 5) {
    afficher_flux_normalise();
    delay(FLUX_PERIODE_MS);
  } else if (mode_actif == 6) {
    afficher_flux_logique();
    delay(FLUX_PERIODE_MS);
  }
}
