// Script d'auto-diagnostic matériel pour Arduino Nano (ATmega328P)
// Ouvrir le Moniteur Série à 115200 bauds

const uint8_t DIGITAL_PINS[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
const uint8_t NUM_DIGITAL = sizeof(DIGITAL_PINS) / sizeof(DIGITAL_PINS[0]);

const uint8_t ANALOG_PINS[] = {A0, A1, A2, A3, A4, A5, A6, A7};

void setup() {
  Serial.begin(115200);
  while (!Serial) { ; }

  Serial.println(F("===================================================="));
  Serial.println(F("   AUTO-DIAGNOSTIC ARDUINO NANO (BROCHAGE ROBOT F1) "));
  Serial.println(F("===================================================="));
  Serial.println(F("Commandes disponibles dans le Moniteur Serie :"));
  Serial.println(F("  [Tapez '1'] -> Mode TEST ENTREES (Pull-up D2-D12 + ADC A0-A7)"));
  Serial.println(F("  [Tapez '2'] -> Mode TEST SORTIES (Chenillard 0V / 5V sur D2-D13)"));
  Serial.println(F("====================================================\n"));

  set_input_test_mode();
}

uint8_t current_mode = 1;

void set_input_test_mode() {
  // D2 à D12 en entrée avec résistance de tirage interne (5V par défaut)
  for (uint8_t i = 0; i < NUM_DIGITAL - 1; i++) {
    pinMode(DIGITAL_PINS[i], INPUT_PULLUP);
  }
  // D13 possède la LED intégrée (qui tire vers GND), on la fait clignoter en témoin de vie
  pinMode(13, OUTPUT);

  // A0 à A5 avec pull-up léger pour éviter que les broches flottent dans le vide
  // Note : A6 et A7 n'ont pas de circuit numérique interne sur l'ATmega328P
  for (uint8_t i = 0; i < 6; i++) {
    pinMode(ANALOG_PINS[i], INPUT_PULLUP);
  }
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '1') {
      current_mode = 1;
      set_input_test_mode();
      Serial.println(F("\n>>> Passage en MODE 1 : Test des entrees avec fil GND <<<"));
    } else if (c == '2') {
      current_mode = 2;
      for (uint8_t i = 0; i < NUM_DIGITAL; i++) {
        pinMode(DIGITAL_PINS[i], OUTPUT);
        digitalWrite(DIGITAL_PINS[i], LOW);
      }
      Serial.println(F("\n>>> Passage en MODE 2 : Balayage 5V des sorties D2 a D13 <<<"));
    }
  }

  if (current_mode == 1) {
    // Clignotement témoin de D13
    digitalWrite(13, !digitalRead(13));

    // 1. Affichage de l'état des broches numériques D2 à D12
    Serial.print(F("DIG [1=Repos / 0=GND] : "));
    for (uint8_t i = 0; i < NUM_DIGITAL - 1; i++) {
      uint8_t pin = DIGITAL_PINS[i];
      Serial.print(F("D"));
      Serial.print(pin);
      Serial.print(F(":"));
      Serial.print(digitalRead(pin));
      Serial.print(F(" "));
    }

    // 2. Affichage des valeurs ADC (0 à 1023) sur A0 à A7
    Serial.print(F(" | ADC : "));
    for (uint8_t i = 0; i < 8; i++) {
      Serial.print(F("A"));
      Serial.print(i);
      Serial.print(F(":"));
      Serial.print(analogRead(ANALOG_PINS[i]));
      Serial.print(F(" "));
    }
    Serial.println();
    delay(400);

  } else if (current_mode == 2) {
    // Active chaque broche D2 à D13 à 5V pendant 1,5 seconde l'une après l'autre
    for (uint8_t i = 0; i < NUM_DIGITAL; i++) {
      if (Serial.available() > 0) break; // Permet de quitter immédiatement si on tape '1'
      uint8_t pin = DIGITAL_PINS[i];
      Serial.print(F("Sortie active (5V) -> Broche D"));
      Serial.println(pin);
      digitalWrite(pin, HIGH);
      delay(1500);
      digitalWrite(pin, LOW);
    }
  }
}

/*
 =========================================================================================
                      GUIDE DE TEST ET BRANCHEMENTS UTILISATEUR
 =========================================================================================
 
 PRECAUTION PREALABLE :
 - Tester l'Arduino Nano SEULE sur la table ou sur breadboard (hors du PCB du robot).
 - Si l'Arduino est enfichee sur le PCB : debrancher obligatoirement la batterie XT30
   et laisser l'interrupteur d'alimentation sur OFF pour eviter toute commande moteur
   intempestive du L293D.
 
 -----------------------------------------------------------------------------------------
 1. TELEVERSEMENT ET CONFIGURATION DE BASE
 -----------------------------------------------------------------------------------------
 - Brancher l'Arduino Nano au PC uniquement avec le cable USB (Mini-USB ou Type-C).
 - Dans l'Arduino IDE :
     * Outils > Carte > Arduino AVR Boards > Arduino Nano
     * Outils > Processeur > "ATmega328P (Old Bootloader)"
       (Si erreur de televersement 'stk500_getsync', basculer sur "ATmega328P")
     * Outils > Port > Selectionner le port COM correspondant
 - Televerser le script.
 - Ouvrir le Moniteur Serie (Ctrl + Maj + M) et regler la vitesse sur 115200 bauds.
 - Verification :
     * La LED L (sur la broche D13) clignote en rythme.
     * Des lignes de donnees "DIG [...] | ADC : [...]" defilent toutes les 400 ms.
 
 -----------------------------------------------------------------------------------------
 2. CONTROLE DES RAILS D'ALIMENTATION (AU MULTIMETRE)
 -----------------------------------------------------------------------------------------
 - Multimetre regle en mode voltmetre continu (DC 20V) :
     * Pointe noire sur une broche GND de la Nano.
     * Pointe rouge sur la broche 5V -> Resultat attendu : entre 4.7V et 5.1V.
     * Pointe rouge sur la broche 3V3 -> Resultat attendu : 3.3V (+/- 0.1V).
 
 -----------------------------------------------------------------------------------------
 3. MODE 1 : TEST DES ENTREES NUMERIQUES D2 A D12 (AVEC 1 FIL VOLANT)
 -----------------------------------------------------------------------------------------
 - Par defaut au demarrage (ou taper '1' + Entree dans le Moniteur Serie).
 - Au repos, toutes les broches D2 a D12 indiquent "1" dans le Moniteur Serie
   (resistances de tirage internes INPUT_PULLUP actives).
 - Brancher une extremite d'un fil Dupont sur la broche GND de la Nano.
 - Avec l'autre extremite, toucher brievement chaque broche :
     D2, D3, D4, D5, D6, D7, D8, D9, D10, D11, D12
 - Verification :
     * La broche touchee doit passer immediatement a '0' a l'ecran.
     * Les broches voisines doivent rester a '1'.
 
 -----------------------------------------------------------------------------------------
 4. MODE 1 : TEST DES ENTREES ANALOGIQUES A0 A A7 (AVEC LE MEME FIL)
 -----------------------------------------------------------------------------------------
 - Prendre l'extremite libre du fil relie a GND et toucher les broches A0 a A7 :
     * La valeur correspondante doit tomber exactement a 0 dans le Moniteur Serie.
 - Deplacer la base du fil de GND vers la broche 5V, puis toucher A0 a A7 :
     * La valeur correspondante doit monter entre 1015 et 1023.
 - Note sur A6 et A7 :
     * Ces deux broches ne possedent pas de circuit logique interne (pas de pull-up) ;
       il est normal que leurs valeurs flottent aleatoirement quand rien n'y est connecte.
 
 -----------------------------------------------------------------------------------------
 5. MODE 2 : TEST DE PUISSANCE DES SORTIES D2 A D13 (AU MULTIMETRE OU A LA LED)
 -----------------------------------------------------------------------------------------
 - Dans le champ d'envoi du Moniteur Serie, envoyer le caractere '2'.
 - Le script force chaque sortie a 5V pendant 1,5 seconde, l'une apres l'autre.
 - Placer la pointe rouge du voltmetre sur la broche annoncee dans la console
   ("Sortie active (5V) -> Broche Dx") et la pointe noire sur GND :
     * Resultat attendu : la tension monte a ~5V pendant 1,5s puis retombe a 0V.
 - Verification :
     * Valide que les etages de commande vers le pont en H (D2-D5, D9, D10) et vers le
       transistor des LED IR Q1 (D13) sont operationnels.
 =========================================================================================
*/


