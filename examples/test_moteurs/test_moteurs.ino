/**
 * @file test_moteurs.ino
 * @brief Banc de test et de caractérisation des moteurs (L293D) — MOT-01 à MOT-12.
 *
 * Console Série : 115200 bauds.
 * Commandes :
 *   '0' : État initial sûr après moteurs_init() (MOT-01)
 *   '1' : Isolation et sens roue droite / gauche + marche AR & rotations (MOT-02/03/04)
 *   '2' : Application brute fixe sans seuil min pour oscillo/multimètre (MOT-05)
 *   '3' : Saturation hors plage +/-300, +/-1000 (MOT-06)
 *   '4' : Rampe de décollement roue par roue + paliers terrain (MOT-07)
 *   '5' : Ligne droite symétrique (+180, +180) sur sol (MOT-08)
 *   '6' : Freinage actif 150 ms + frein magnétique à vitesse max (MOT-09)
 *   '7' : Comparaison roue libre vs frein magnétique sur cale (MOT-10)
 *   '8' : Alternance brutale +255 / -255 pour stabilité alim/L293D (MOT-11)
 *   '9' : Benchmark CPU (micros()) + vérification broches voisines (MOT-12)
 *   'a' : Comparaison marche avant / arrière (+150 / -150)
 *   's' : Arrêt d'urgence immédiat en roue libre (non bloquant)
 *   'f' : Frein magnétique immédiat (IN1=IN2=LOW, EN=255)
 */

#include <config.h>
#include <moteurs.h>

static const uint16_t BENCH_NB_CYCLES = 200;

static void afficher_menu(void) {
  Serial.println(F("\n========================================================"));
  Serial.println(F("     BANC DE TEST MOTEURS L293D (MOT-01 à MOT-12)       "));
  Serial.println(F("========================================================"));
  Serial.println(F("Robot SUR CALES : [0] [1] [2] [3] [4] [7] [8] [9] [a]"));
  Serial.println(F("Robot AU SOL    : [5] [6] (et paliers fin de [4])"));
  Serial.println(F("--------------------------------------------------------"));
  Serial.println(F(" [0] État initial sûr après moteurs_init() (MOT-01)"));
  Serial.println(F(" [1] Isolation D/G, marche AR et rotations (MOT-02/03/04)"));
  Serial.println(F(" [2] Consignes brutes fixes sans seuil min (MOT-05)"));
  Serial.println(F(" [3] Saturation hors plage +/-300, +/-1000 (MOT-06)"));
  Serial.println(F(" [4] Rampe décollement + paliers 0/65/130/180/255 (MOT-07)"));
  Serial.println(F(" [5] Ligne droite (+180, +180) sur sol (MOT-08)"));
  Serial.println(F(" [6] Freinage actif 150 ms puis magnétique (MOT-09)"));
  Serial.println(F(" [7] Roue libre vs frein magnétique sur cale (MOT-10)"));
  Serial.println(F(" [8] Alternance brutale +255 <-> -255 (MOT-11)"));
  Serial.println(F(" [9] Benchmark CPU & isolation broches (MOT-12)"));
  Serial.println(F(" [a] Comparaison marche avant / arrière (+/-150)"));
  Serial.println(F(" [s] Arrêt immédiat roue libre (PWM=0)"));
  Serial.println(F(" [f] Frein magnétique immédiat (PWM=255)"));
  Serial.println(F("========================================================\n"));
}

static bool interruption_demandee(void) {
  if (Serial.available() > 0) {
    char c = Serial.peek();
    if (c == 's' || c == 'S' || c == 'f' || c == 'F') {
      Serial.read();
      if (c == 'f' || c == 'F') {
        moteurs_frein_magnetique();
        Serial.println(F(">>> INTERROMPU : FREIN MAGNÉTIQUE <<<"));
      } else {
        moteurs_roue_libre();
        Serial.println(F(">>> INTERROMPU : ROUE LIBRE <<<"));
      }
      return true;
    }
  }
  return false;
}

/**
 * Pause interruptible par 's' ou 'f'. Retourne true si interrompue.
 */
static bool attendre_ms(uint32_t duree_ms) {
  uint32_t t0 = millis();
  while (millis() - t0 < duree_ms) {
    if (interruption_demandee()) {
      return true;
    }
  }
  return false;
}

/**
 * MOT-01 : Vérifie l'état sûr des broches après moteurs_init().
 */
static void tester_init_sur(void) {
  Serial.println(F("\n--- MOT-01 : ÉTAT INITIAL SÛR (moteurs_init) ---"));
  moteurs_init();
  Serial.print(F("D2(IN_R1)=")); Serial.print(digitalRead(PIN_MOTEUR_IN_R1));
  Serial.print(F(" D3(IN_R2)=")); Serial.print(digitalRead(PIN_MOTEUR_IN_R2));
  Serial.print(F(" D4(IN_L1)=")); Serial.print(digitalRead(PIN_MOTEUR_IN_L1));
  Serial.print(F(" D5(IN_L2)=")); Serial.print(digitalRead(PIN_MOTEUR_IN_L2));
  Serial.print(F(" | D9(PWM_R)=")); Serial.print(digitalRead(PIN_MOTEUR_PWM_R));
  Serial.print(F(" D10(PWM_L)=")); Serial.println(digitalRead(PIN_MOTEUR_PWM_L));
  Serial.println(F("Attendu : toutes les broches à 0 et aucun sursaut des roues."));
}

/**
 * MOT-02 / MOT-03 / MOT-04 : Isolation droite/gauche, recul et rotations sur place.
 */
static void tester_directions(void) {
  Serial.println(F("\n--- MOT-02/03/04 : ISOLATION & DIRECTIONS (SUR CALES) ---"));
  const int16_t v = VITESSE_BASE_VIRAGE; // 130

  Serial.println(F("MOT-02 : Roue DROITE seule (+130) pendant 1.5 s"));
  moteurs_set_speed(0, v);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  Serial.println(F("MOT-03 : Roue GAUCHE seule (+130) pendant 1.5 s"));
  moteurs_set_speed(v, 0);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  Serial.println(F("MOT-04a : Marche ARRIÈRE (-130, -130) pendant 1.5 s"));
  moteurs_set_speed(-v, -v);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  Serial.println(F("MOT-04b : Rotation (+130, -130) pendant 1.5 s"));
  moteurs_set_speed(v, -v);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  Serial.println(F("MOT-04c : Rotation (-130, +130) pendant 1.5 s"));
  moteurs_set_speed(-v, v);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();

  Serial.println(F("Fin MOT-02/03/04. Vérifiez sens avant et absence de couplage."));
}

/**
 * MOT-05 : Application brute sans seuil VITESSE_MIN_DECOLLEMENT (mesure oscillo/multimètre).
 */
static void tester_brut_sans_seuil(void) {
  static const int16_t valeurs[] = { 10, 25, 50, 128, 255, 0 };
  Serial.println(F("\n--- MOT-05 : CONSIGNES BRUTES SANS SEUIL MIN (OSCILLO) ---"));

  for (uint8_t i = 0; i < (sizeof(valeurs) / sizeof(valeurs[0])); i++) {
    int16_t v = valeurs[i];
    moteurs_set_speed(v, v);
    Serial.print(F("Consigne brute : ")); Serial.print(v);
    Serial.print(F(" | Rapport cyclique théorique : "));
    Serial.print((uint16_t)(((uint32_t)v * 100UL) / 255UL));
    Serial.println(F(" % (2 s)"));
    if (attendre_ms(2000)) return;
  }
  moteurs_roue_libre();
  Serial.println(F("Fin MOT-05."));
}

/**
 * MOT-06 : Saturation hors plage [-255, +255] sans overflow ni inversion de sens.
 */
static void tester_saturation(void) {
  static const int16_t cas[] = { 300, -300, 1000, -1000 };
  Serial.println(F("\n--- MOT-06 : SATURATION HORS PLAGE (SUR CALES) ---"));

  for (uint8_t i = 0; i < (sizeof(cas) / sizeof(cas[0])); i++) {
    int16_t v = cas[i];
    Serial.print(F("Envoi (")); Serial.print(v); Serial.print(F(", "));
    Serial.print(v); Serial.print(F(") -> attendu saturé à "));
    Serial.println(v > 0 ? VITESSE_MAX_AUTORISEE : -VITESSE_MAX_AUTORISEE);

    moteurs_set_speed(v, v);
    if (attendre_ms(1200)) return;
    moteurs_roue_libre();
    if (attendre_ms(600)) return;
  }
  Serial.println(F("Fin MOT-06. Vérifiez absence d'inversion et vitesse max constante."));
}

/**
 * MOT-07 : Rampe de décollement roue par roue + paliers 0 / 65 / 130 / 180 / 255.
 */
static void tester_decollement(void) {
  Serial.println(F("\n--- MOT-07 : RECHERCHE DU SEUIL DE DÉCOLLEMENT ---"));

  Serial.println(F("1) Rampe roue GAUCHE (0 -> 150 par pas de 5) :"));
  for (int16_t pwm = 0; pwm <= 150; pwm += 5) {
    moteurs_set_speed(pwm, 0);
    Serial.print(F("PWM G : ")); Serial.println(pwm);
    if (attendre_ms(400)) return;
  }
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  Serial.println(F("2) Rampe roue DROITE (0 -> 150 par pas de 5) :"));
  for (int16_t pwm = 0; pwm <= 150; pwm += 5) {
    moteurs_set_speed(0, pwm);
    Serial.print(F("PWM D : ")); Serial.println(pwm);
    if (attendre_ms(400)) return;
  }
  moteurs_roue_libre();
  if (attendre_ms(800)) return;

  static const int16_t paliers[] = { 0, VITESSE_MIN_DECOLLEMENT, VITESSE_BASE_VIRAGE, VITESSE_BASE_LIGNE_DROITE, VITESSE_MAX_AUTORISEE };
  Serial.println(F("3) Paliers symétriques (0, 65, 130, 180, 255) :"));
  for (uint8_t i = 0; i < (sizeof(paliers) / sizeof(paliers[0])); i++) {
    Serial.print(F("Palier : ")); Serial.println(paliers[i]);
    moteurs_set_speed(paliers[i], paliers[i]);
    if (attendre_ms(1200)) return;
  }
  moteurs_roue_libre();
  Serial.println(F("Fin MOT-07. Notez la plus haute valeur de démarrage comme VITESSE_MIN_DECOLLEMENT."));
}

/**
 * MOT-08 : Dérive en ligne droite sans PID.
 */
static void tester_ligne_droite(void) {
  Serial.println(F("\n--- MOT-08 : LIGNE DROITE (+180, +180) AU SOL ---"));
  Serial.println(F("Départ dans 3 s..."));
  if (attendre_ms(1000)) return;
  Serial.println(F("2..."));
  if (attendre_ms(1000)) return;
  Serial.println(F("1..."));
  if (attendre_ms(1000)) return;

  moteurs_set_speed(VITESSE_BASE_LIGNE_DROITE, VITESSE_BASE_LIGNE_DROITE);
  if (attendre_ms(2000)) return;
  moteurs_roue_libre();

  Serial.println(F("Terminé ! Mesurez l'écart latéral sur 1 m."));
}

/**
 * MOT-09 : Freinage actif (inversion 150 ms puis court-circuit magnétique).
 */
static void tester_freinage(void) {
  Serial.println(F("\n--- MOT-09 : FREINAGE ACTIF AU SOL (VMAX) ---"));
  Serial.println(F("Départ dans 2 s..."));
  if (attendre_ms(2000)) return;

  moteurs_set_speed(VITESSE_MAX_AUTORISEE, VITESSE_MAX_AUTORISEE);
  if (attendre_ms(1200)) return;

  moteurs_freiner();
  Serial.println(F("FREINAGE ACTIF DÉCLENCHÉ (inversion 150 ms + frein magnétique)."));
  Serial.println(F("Mesurez la distance d'arrêt (< 1 m) et vérifiez absence de recul."));
}

/**
 * MOT-10 : Comparaison roue libre (EN=0) vs frein magnétique (IN1==IN2, EN=255).
 */
static void tester_roue_libre_vs_frein(void) {
  Serial.println(F("\n--- MOT-10 : ROUE LIBRE vs FREIN MAGNÉTIQUE (SUR CALES) ---"));

  Serial.println(F("1) Lancement +180 puis ROUE LIBRE (PWM = 0)..."));
  moteurs_set_speed(VITESSE_BASE_LIGNE_DROITE, VITESSE_BASE_LIGNE_DROITE);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  Serial.println(F("Observez l'inertie en roue libre (3 s)."));
  if (attendre_ms(3000)) return;

  Serial.println(F("2) Lancement +180 puis FREIN MAGNÉTIQUE (IN1=IN2=LOW, PWM = 255)..."));
  moteurs_set_speed(VITESSE_BASE_LIGNE_DROITE, VITESSE_BASE_LIGNE_DROITE);
  if (attendre_ms(1500)) return;
  moteurs_frein_magnetique();
  Serial.println(F("Observez la décélération franche et la résistance manuelle (3 s)."));
  if (attendre_ms(3000)) return;

  moteurs_roue_libre();
  Serial.println(F("Fin MOT-10."));
}

/**
 * MOT-11 : Inversion brutale +255 <-> -255 (stabilité alim / L293D / D13).
 */
static void tester_inversion_brutale(void) {
  Serial.println(F("\n--- MOT-11 : ALTERNANCE BRUTALE +255 <-> -255 ---"));
  Serial.println(F("Surveillez : absence de reset Nano, température L293D, stabilité 5V/D13."));
  if (attendre_ms(1000)) return;

  for (uint8_t k = 0; k < 4; k++) {
    Serial.print(F("Cycle ")); Serial.print(k + 1); Serial.println(F(" : +255 -> -255"));
    moteurs_set_speed(VITESSE_MAX_AUTORISEE, VITESSE_MAX_AUTORISEE);
    if (attendre_ms(500)) return;
    moteurs_set_speed(-VITESSE_MAX_AUTORISEE, -VITESSE_MAX_AUTORISEE);
    if (attendre_ms(500)) return;
  }

  moteurs_freiner();
  Serial.println(F("Fin MOT-11 (après freinage actif). Repassez en [s] si besoin."));
}

/**
 * MOT-12 : Benchmark CPU (micros()) sur moteurs_set_speed() + vérification broches voisines.
 */
static void tester_benchmark_cpu(void) {
  Serial.println(F("\n--- MOT-12 : BENCHMARK CPU & ISOLATION BROCHES ---"));

  uint8_t d6_avant  = digitalRead(PIN_US_FRONT_TRIG);
  uint8_t d7_avant  = digitalRead(PIN_US_FRONT_ECHO);
  uint8_t d8_avant  = digitalRead(PIN_SWITCH_START);
  uint8_t d11_avant = digitalRead(PIN_US_LEFT_TRIG);
  uint8_t d12_avant = digitalRead(PIN_US_LEFT_ECHO);
  uint8_t d13_avant = digitalRead(PIN_LINE_PILOTE);

  uint32_t t0 = micros();
  for (uint16_t k = 0; k < BENCH_NB_CYCLES; k++) {
    int16_t v = (k & 1) ? 130 : -130;
    moteurs_set_speed(v, -v);
  }
  uint32_t total_us = micros() - t0;
  moteurs_roue_libre();

  uint32_t moy_us    = total_us / BENCH_NB_CYCLES;
  uint32_t budget_us = (uint32_t)PERIODE_BOUCLE_MS * 1000UL;

  bool broches_ok = (d6_avant  == digitalRead(PIN_US_FRONT_TRIG)) &&
                    (d7_avant  == digitalRead(PIN_US_FRONT_ECHO)) &&
                    (d8_avant  == digitalRead(PIN_SWITCH_START))  &&
                    (d11_avant == digitalRead(PIN_US_LEFT_TRIG))  &&
                    (d12_avant == digitalRead(PIN_US_LEFT_ECHO))  &&
                    (d13_avant == digitalRead(PIN_LINE_PILOTE));

  Serial.print(F("Cycles : "));        Serial.println(BENCH_NB_CYCLES);
  Serial.print(F("Total : "));         Serial.print(total_us);  Serial.println(F(" us"));
  Serial.print(F("Moy / appel : "));   Serial.print(moy_us);    Serial.println(F(" us"));
  Serial.print(F("Budget boucle : ")); Serial.print(budget_us); Serial.println(F(" us"));
  Serial.print(F("Broches D6-D8 / D11-D13 inchangées : "));
  Serial.println(broches_ok ? F("OUI") : F("NON [ALERTE]"));
  Serial.println((moy_us < budget_us && broches_ok) ? F("Résultat MOT-12 : PASS") : F("Résultat MOT-12 : FAIL"));
}

/**
 * Comparaison marche avant / arrière (+/-150).
 */
static void tester_asymetrie_av_ar(void) {
  Serial.println(F("\n--- COMPARAISON MARCHE AVANT / ARRIÈRE (+/-150) ---"));

  Serial.println(F("Marche AVANT (+150, +150) pendant 1.5 s"));
  moteurs_set_speed(150, 150);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  if (attendre_ms(1000)) return;

  Serial.println(F("Marche ARRIÈRE (-150, -150) pendant 1.5 s"));
  moteurs_set_speed(-150, -150);
  if (attendre_ms(1500)) return;
  moteurs_roue_libre();
  Serial.println(F("Vérifiez que le bruit mécanique et le régime semblent similaires."));
}

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  moteurs_init();
  afficher_menu();
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    switch (cmd) {
      case '0': tester_init_sur();           break;
      case '1': tester_directions();         break;
      case '2': tester_brut_sans_seuil();    break;
      case '3': tester_saturation();         break;
      case '4': tester_decollement();        break;
      case '5': tester_ligne_droite();       break;
      case '6': tester_freinage();           break;
      case '7': tester_roue_libre_vs_frein(); break;
      case '8': tester_inversion_brutale();  break;
      case '9': tester_benchmark_cpu();      break;
      case 'a':
      case 'A': tester_asymetrie_av_ar();    break;
      case 's':
      case 'S':
        moteurs_roue_libre();
        Serial.println(F(">>> MOTEURS EN ROUE LIBRE (PWM=0) <<<"));
        break;
      case 'f':
      case 'F':
        moteurs_frein_magnetique();
        Serial.println(F(">>> FREIN MAGNÉTIQUE (PWM=255) <<<"));
        break;
      default: break;
    }
  }
}
