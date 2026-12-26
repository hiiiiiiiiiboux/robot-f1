/**
 * @file test_moteurs.ino
 * @brief Banc de test et de caractérisation dynamique des moteurs (L293D).
 * 
 * Vitesse console : 115200 bauds.
 * Commandes disponibles dans le moniteur :
 *   '1' : Rampe de decollement (mesure du PWM minimal roue par roue)
 *   '2' : Test de vitesse maximale et verification du sens de rotation
 *   '3' : Test d'equilibrage de ligne droite (Trim gauche/droite)
 *   '4' : Test d'asymetrie marche avant vs marche arriere
 *   '5' : Test du freinage actif d'urgence
 *   's' : Arret d'urgence immediat (roues libres / frein)
 */

#include <config.h>
#include <moteurs.h>

//#include "moteurs.cpp" // Force la compilation directe du code source
void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }
  moteurs_init();

  Serial.println(F("\n=================================================="));
  Serial.println(F("     BANC D'ESSAI ET CARACTERISATION MOTEURS      "));
  Serial.println(F("=================================================="));
  Serial.println(F("Placez le robot sur cales (roues libres) pour '1','2','4'"));
  Serial.println(F("Posez le robot sur la bache au sol pour '3' et '5'"));
  Serial.println(F("--------------------------------------------------"));
  Serial.println(F("Commandes serie :"));
  Serial.println(F(" [1] Mesurer le PWM min de decollement"));
  Serial.println(F(" [2] Tester la vitesse max (sens de rotation)"));
  Serial.println(F(" [3] Tester la ligne droite a mi-vitesse"));
  Serial.println(F(" [4] Comparer marche avant / arriere"));
  Serial.println(F(" [5] Tester le freinage actif d'urgence"));
  Serial.println(F(" [s] Coupure immediate"));
  Serial.println(F("==================================================\n"));
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    switch (cmd) {
      case '1':
        tester_decollement();
        break;
      case '2':
        tester_vitesse_max();
        break;
      case '3':
        tester_ligne_droite();
        break;
      case '4':
        tester_asymetrie_av_ar();
        break;
      case '5':
        tester_freinage();
        break;
      case 's':
      case 'S':
        moteurs_freiner();
        Serial.println(F(">>> MOTEURS STOPPES <<<"));
        break;
      default:
        break;
    }
  }
}

/**
 * TEST 1 : Recherche du seuil de decollement (Zone morte / Frottements)
 * Fait monter le PWM pas a pas toutes les 400 ms.
 * Notez la valeur affichee des que la roue commence a tourner franchement.
 */
void tester_decollement(void) {
  Serial.println(F("\n--- TEST 1 : RECHERCHE DU PWM MINIMAL (DECOLLEMENT) ---"));
  
  // Roue gauche seule
  Serial.println(F("Test roue GAUCHE... Notez le moment du depart :"));
  for (int16_t pwm = 0; pwm <= 150; pwm += 5) {
    moteurs_set_speed(pwm, 0);
    Serial.print(F("PWM G : "));
    Serial.println(pwm);
    delay(400);
    if (Serial.available()) { moteurs_freiner(); return; }
  }
  moteurs_freiner();
  delay(1000);

  // Roue droite seule
  Serial.println(F("Test roue DROITE... Notez le moment du depart :"));
  for (int16_t pwm = 0; pwm <= 150; pwm += 5) {
    moteurs_set_speed(0, pwm);
    Serial.print(F("PWM D : "));
    Serial.println(pwm);
    delay(400);
    if (Serial.available()) { moteurs_freiner(); return; }
  }
  moteurs_freiner();
  Serial.println(F("Fin du test 1. Prenez la plus haute valeur comme VITESSE_MIN dans config.h\n"));
}

/**
 * TEST 2 : Vitesse maximale (Plein regime PWM = 255)
 * Verifie si les deux roues tournent bien vers l'avant a 100 %
 * et permet de surveiller au voltmetre la chute de tension batterie.
 */
void tester_vitesse_max(void) {
  Serial.println(F("\n--- TEST 2 : VITESSE MAXIMALE (PWM 255) PENDANT 3s ---"));
  Serial.println(F("Controlez : 1) Les roues vont en AVANT  2) Le L293D ne surchauffe pas"));
  
  delay(1000);
  moteurs_set_speed(255, 255);
  delay(3000);
  moteurs_freiner();
  Serial.println(F("Arret. Si une roue tournait vers l'arriere, inversez son bornier vert.\n"));
}

/**
 * TEST 3 : Equilibrage de ligne droite (Trim / Biais mecanique)
 * A FAIRE ROBOT POSE AU SOL SUR 2 METRES.
 * Fait rouler le robot a 180 PWM pendant 2 secondes.
 */
void tester_ligne_droite(void) {
  Serial.println(F("\n--- TEST 3 : LIGNE DROITE AU SOL (2 SECONDES) ---"));
  Serial.println(F("Depart dans 3 secondes... posez le robot bien aligne !"));
  delay(1000); Serial.println(F("2..."));
  delay(1000); Serial.println(F("1..."));
  delay(1000);

  moteurs_set_speed(180, 180);
  delay(2000);
  moteurs_freiner();

  Serial.println(F("Termine !"));
  Serial.println(F("Observation : S'il devie a DROITE, reduisez la roue GAUCHE"));
  Serial.println(F("              S'il devie a GAUCHE, reduisez la roue DROITE\n"));
}

/**
 * TEST 4 : Asymetrie Marche Avant vs Marche Arriere
 * Beaucoup de reducteurs ont plus de frottement dans un sens que dans l'autre.
 */
void tester_asymetrie_av_ar(void) {
  Serial.println(F("\n--- TEST 4 : COMPARAISON MARCHE AVANT / ARRIERE ---"));
  
  Serial.println(F("Marche AVANT a PWM 150 pendant 1.5s"));
  moteurs_set_speed(150, 150);
  delay(1500);
  moteurs_freiner();
  delay(1000);

  Serial.println(F("Marche ARRIERE a PWM -150 pendant 1.5s"));
  moteurs_set_speed(-150, -150);
  delay(1500);
  moteurs_freiner();
  Serial.println(F("Verifiez que le bruit mecanique et le regime semblent similaires.\n"));
}

/**
 * TEST 5 : Efficacite du freinage actif
 * Lance le robot puis coupe sec avec moteurs_freiner().
 * Permet de mesurer la distance d'arret reel sur la bache.
 */
void tester_freinage(void) {
  Serial.println(F("\n--- TEST 5 : MESURE DU FREINAGE ACTIF AU SOL ---"));
  Serial.println(F("Depart dans 2s..."));
  delay(2000);

  // Acceleration
  moteurs_set_speed(220, 220);
  delay(1200);

  // Blocage sec
  moteurs_freiner();
  Serial.println(F("FREINAGE DECLENCHE !"));
  Serial.println(F("Mesurez la distance parcourue entre le freinage et l'arret complet (< 1m).\n"));
}