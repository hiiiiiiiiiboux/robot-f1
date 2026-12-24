# Robot Suiveur de Ligne — Catégorie Formule 1 (Club Robotique Esisar)

Ce dépôt contient les scripts de code, les fichiers de simulation (Wokwi) du robot engagé au **Tournoi National de Robotique Sumo (TNRS) — Catégorie Formule 1 (Règlement v2.11)**.

---

## 1. Structure du dépôt GitHub

```text
robot-f1/
|__ documentation/
│   ├── Règlement_f1.pdf        <- Le règlement de robot-sumo.fr
│   ├── datasheet_nano.pdf
│   ├── nano_pinout.pdf         <- schémas avec nom des broches
│   ├── Schéma_électronique.png <- schéma fonctionnel du robot (tel que voulu)
│   └── documentation.md
|
├── hardware_kicad/             <-- fichiers KiCad du matériel (PCB, schémas)
│   ├── f1.kicad_pro
│   ├── f1.kicad_sch
│   └── f1.kicad_pcb
|
├── Wokwi/                      <-- Dossiers de simulation pour Wokwi
│   ├── capteur_obstacle
│   ├── ...
│   └── ...
|
├── library.properties           <-- Infos pour arduino ide
├── src/                         <-- Modules/fonctions utiles au robot
│   ├── asservissement_pid.h
│   └── asservissement_pid.cpp
│   ├── config.h                 <-- Contient les pinout et les constantes utilisées
│   ├── line_sensor.h
│   ├── line_sensor.cpp
│   ├── moteurs.h
│   ├── moteurs.cpp
│   ├── obstacle_sensor.h
│   └── obstacle_sensor.cpp
└── examples/                    <-- Programmes exécutables (.ino)
    ├── f1_main/
    │   └── f1_main.ino          <-- Code principal pour la course
    ├── test_moteurs/
    │   └── test_moteurs.ino     <-- Tests moteurs
    └── test_line_sensor/
        └── test_line_sensor.ino <-- Tests capteurs de ligne/marques

```

## 2. Architecture Matérielle

### 2.1 Chaîne fonctionnelle
Pour plus d'informations, voir `Schéma_électronique.png`
1. **Alimentation (`U1` - Module `MP1584EN`) :** Convertisseur à découpage abaisseur (*Step-Down Buck*) relié à la batterie LiPo via le connecteur XT30 (`J1`) et l'interrupteur général (`SW1`). Il régule une tension de $+5\text{ V}$ qui alimente la logique (`Arduino Nano` via sa broche 27 `+5V`, le pont en H `L293D` sur `VCC1` et les capteurs). La tension batterie brute (`+BATT`) alimente directement la puissance moteur (`VCC2` du `L293D`), épaulée par un condensateur réservoir `C3` de $470\,\mu\text{F}$.
2. **Acquisition Infrarouge (`J101` à `J107`) :** 7 capteurs optiques réflexifs. Chaque entrée analogique (`A0` à `A6`) possède une résistance de tirage (*pull-up*) de $5\text{ k}\Omega$ (`R1` à `R7`) reliée au $+5\text{ V}$. Chaque LED émettrice possède une résistance de limitation de $100\,\Omega$ (`R101` à `R107`).
3. **Activation synchrone des LEDs (`Pilote Led`) :** Toutes les cathodes des LEDs infrarouges rejoignent le collecteur d'un transistor NPN `2N2222` (`Q1`), piloté sur sa base via une résistance de $220\,\Omega$ (`R201`) par la broche **`D13`** (`PB5`, label `Pilote`).
4. **Puissance Moteur (`U101` - `L293D`) :** Double pont en H pilotant les deux moteurs à courant continu via les borniers `J110` et `J111`.

---

### 2.2 Pinout de référence

| Broche Arduino | Port / Bit AVR | Label KiCad | Connecteur / Composant | Rôle fonctionnel dans le robot |
| :--- | :--- | :--- | :--- | :--- |
| **`A0`** | `PC0` (ADC0) | `A0` | `J101` (`Line_sensor_1`) | **Capteur `C0` (Externe Droit)** : Détection marques Départ/Arrivée ($40\text{ mm}$) et croisements |
| **`A1`** | `PC1` (ADC1) | `A1` | `J102` (`Line_sensor_2`) | **Capteur `C1` (Externe Gauche)** : Détection des croisements perpendiculaires ($90^\circ$) |
| **`A2`** | `PC2` (ADC2) | `A2` | `J103` (`Line_sensor_3`) | **Capteur `C2` (Ligne Droit)** : Suivi de ligne (Barycentre PID) |
| **`A3`** | `PC3` (ADC3) | `A3` | `J104` (`Line_sensor_4`) | **Capteur `C3` (Ligne Centre-Droit)** : Suivi de ligne (Barycentre PID) |
| **`A4`** | `PC4` (ADC4) | `A4` | `J105` (`Line_sensor_5`) | **Capteur `C4` (Ligne Centre)** : Suivi de ligne (Barycentre PID - Référence $0$) |
| **`A5`** | `PC5` (ADC5) | `A5` | `J106` (`Line_sensor_6`) | **Capteur `C5` (Ligne Centre-Gauche)** : Suivi de ligne (Barycentre PID) |
| **`A6`** | `ADC6` | `A6` | `J107` (`Line_sensor_7`) | **Capteur `C6` (Ligne Gauche)** : Suivi de ligne (Barycentre PID) |
| **`A7`** | `ADC7` | *Non connecté* | Libre (Broche 26 Nano) | *Réservé pour l'ajout d'un potentiomètre de réglage de vitesse sur piste* |
| **`D2`** | `PD2` | `IN_R1` | `U101` (`L293D` - Pin 7 `2A`) | Commande de direction 1 — Moteur Droit |
| **`D3`** | `PD3` | `IN_R2` | `U101` (`L293D` - Pin 2 `1A`) | Commande de direction 2 — Moteur Droit |
| **`D4`** | `PD4` | `IN_L1` | `U101` (`L293D` - Pin 15 `4A`) | Commande de direction 1 — Moteur Gauche |
| **`D5`** | `PD5` | `IN_L2` | `U101` (`L293D` - Pin 10 `3A`) | Commande de direction 2 — Moteur Gauche |
| **`D6`** | `PD6` | `Ultrason1_trig` | `J108` (`Ultrason_Front`) | Impulsion Trigger ($10\,\mu\text{s}$) — Ultrason Avant (Détection cube Q2) |
| **`D7`** | `PD7` (`PCINT23`) | `Ultrason1_echo` | `J108` (`Ultrason_Front`) | Retour Echo (Mesure par interruption) — Ultrason Avant |
| **`D8`** | `PB0` | `Switch` | `SW101` | Interrupteur de départ / mode (Relié à `GND`, nécessite `INPUT_PULLUP`) |
| **`D9`** | `PB1` (`OC1A`) | `PWM_R` | `U101` (`L293D` - Pin 1 `EN1,2`) | Signal PWM matériel (Timer 1 Canal A) — Vitesse Moteur Droit |
| **`D10`** | `PB2` (`OC1B`) | `PWM_L` | `U101` (`L293D` - Pin 9 `EN3,4`) | Signal PWM matériel (Timer 1 Canal B) — Vitesse Moteur Gauche |
| **`D11`** | `PB3` | `Ultrason2_trig` | `J109` (`Ultrason_Side`) | Impulsion Trigger ($10\,\mu\text{s}$) — Ultrason Gauche (Suivi de mur Q1) |
| **`D12`** | `PB4` (`PCINT4`) | `Ultrason2_echo` | `J109` (`Ultrason_Side`) | Retour Echo (Mesure par interruption) — Ultrason Gauche |
| **`D13`** | `PB5` | `Pilote` | `R201` $\rightarrow$ Base `Q1` (`2N2222`) | Alimentation globale des LEDs infrarouges des capteurs de ligne |

---


## 3. Analyse du Règlement F1 et Solutions Techniques

| Contrainte du règlement | Impact sur le robot | Solution technique implémentée |
| :--- | :--- | :--- |
| **Ligne noire de $19\text{ mm}$, chicanes et rayon min de $20\text{ cm}$** | Risque d'oscillation et de décrochage à haute vitesse. | Asservissement **PD discret à $100\text{ Hz}$** sur barycentre des 5 capteurs centraux (`A2` à `A6`) + réduction automatique de la vitesse de base lorsque $\|\text{Erreur}\|$ est forte. |
| **Croisements perpendiculaires à $90^\circ$** | Le robot a l'interdiction absolue de tourner à un croisement. | Si `C1` (`A1`, gauche) **ET** `C0` (`A0`, droite) détectent du noir en même temps que le centre, c'est un croisement : on verrouille la correction à $0$ pendant $60\text{ ms}$. |
| **Marques Départ / Arrivée ($40\text{ mm}$ à droite) et arrêt $< 1\text{ m}$** | Le robot doit s'arrêter tout seul entre la ligne d'arrivée et la ligne de départ ($1\text{ m}$) pendant $\ge 5\text{ s}$. | Si `C0` (`A0`, droite) détecte du noir **sans** que `C1` (`A1`, gauche) ne soit actif : 1re impulsion = Départ ; 2e impulsion = Arrivée $\rightarrow$ **Freinage actif par inversion de polarité ($150\text{ ms}$) puis court-circuit magnétique**. |
| **Qualification Q2 : Cube de $100\text{ mm}$ sur la piste** | Tout contact avec le cube invalide l'essai. Situé à $\ge 1\text{ m}$ d'un virage. | L'ultrason avant (`D6`/`D7`) scrute en tâche de fond. Si $\text{distance} \le 22\text{ cm}$ en ligne droite : passage dans l'état `AVOID_OBSTACLE` (déboîtement, contournement, réacquisition de la ligne). |
| **Qualification Q1 : Disparition de la piste en virage gauche + Mur à $15\text{ cm}$** | Plus aucune ligne noire au sol ; un mur de $10\text{ cm}$ de haut longe la gauche à $15\text{ cm}$. | Si les 5 capteurs centraux lisent du blanc (`total_activation < seuil`) **ET** que l'ultrason gauche (`D11`/`D12`) mesure entre $8\text{ cm}$ et $25\text{ cm}$ : basculement automatique sur un **PID de suivi de mur** ($\text{consigne} = 150\text{ mm}$) jusqu'au retour de la ligne noire. |
| **Chapitre 10 : Éclairage ambiant non uniforme** | Les ombres ou spots lumineux faussent les seuils des phototransistors. | **Détection synchrone via `D13` (`Q1`)** : pour chaque cycle, on mesure `ADC_ON` (`D13 = HIGH`), puis `ADC_OFF` (`D13 = LOW`). La différence `Δ = ADC_ON - ADC_OFF` permet de soustraire la composante de lumière ambiante. | |
| **Chapitre 5 : Aucun PC autorisé pendant les 3 min d'essais** | Impossible de recompiler pour ajuster la vitesse ou recalibrer les capteurs. | Routine d'auto-calibration au démarrage + utilisation d'un potentiomètre réglable au tournevis sur la broche libre `A7` pour ajuster la vitesse maximale sur le terrain. |

---


## 4. Protocole pour tester le code

1. **Orientation de l'Arduino Nano :** Le connecteur **USB** doit impérativement pointer vers le **connecteur jaune XT30 et le module abaisseur vert `U1`**.(On peut aussi vérifier que les broches `GND` de l'Arduino sont connectées avec la borne négative du connecteur `XT30`) Sens de la batterie: `+` en bas, `-` en haut.
2. **Réglage préalable du convertisseur Buck `U1` (`MP1584EN`) :** La sortie `OUT+` du régulateur est reliée directement à la broche `+5V` de l'Arduino **ne jamais l'insérer avant d'avoir mesuré $+5.0\text{ V}$ au voltmètre**. Une tension supérieure à $5.5\text{ V}$ détruirait instantanément le microcontrôleur.
3. **Emplcaement du code  :** Le code doit être placé dans le dossier `Arduino/libraries`. Faire git clone dans ce dossier.
4. **Libraires/dépendances :** Installer à partir de l'Arduino IDE la librairie `Newping`

---
## 5. Pistes d'amélioration du code

1. **line_sensor.cpp:** `digitalWrite` et `analogRead` sont encore utilisés. Le mieux serait une solution avec les registres du processeur. Changer le délai actuel de 150µs peut rendre le robot plus rapide. Changer le tableau des poids des capteurs centraux avec les valeurs réelles selon l'espacement des capteurs.
2. **obstacle_sensor.cpp:** Utiliser des interruptions peut être plus efficace que des fonctions bloquantes.


## 6. État actuel du projet

- **PCB :** ancienne version (brancher manuellement les 2 capteurs US, +2 capteurs IR)
- **Alimentation 5.0 V (`MP1584EN`) :** [ ] Non testée / [ ] Validée à ____ V
- **Matériel vérifié :** [ ] 7 IR  [ ] 2 HC-SR04  [ ] Moteurs/L293D  [ ] Switch D8  [ ] D13/Q1

### Fichiers `src/`
- `config.h` : constantes et pinout fixées
- `moteurs.{h,cpp}` : [non écrit]
- `line_sensor.{h,cpp}` : [non écrit]
- `obstacle_sensor.{h,cpp}` : [non écrit]
- `asservissement_pid.{h,cpp}` : [non écrit]

### Fichiers `examples/`
- `f1_main` : machine à état [non écrit]
- `test_moteurs` : [non écrit]
- `test_IR` : [non écrit]
- `test_US` : [non écrit]

### Plan du projet
1. Alim 5 V + continuité [Non Fait]
2. Tests unitaires (`test_IR`, `test_US`, `test_moteurs`) [Non Fait]
3. `f1_main` Q3 (suivi ligne + croisements + arrêt) [Non Fait]
4. Q2 (obstacle) puis Q1 (mur) [Non Fait]
5. Optimisation du code avec registres/interruptions [Non Fait]