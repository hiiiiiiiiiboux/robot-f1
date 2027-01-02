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
    ├── test_IR/
    │   └── test_IR.ino          <-- Tests capteurs de ligne/marques
    └── test_US/
        └── test_US.ino          <-- Tests capteur ultrason

```

## 2. Architecture Matérielle/Logicielle

### 2.1 Chaîne fonctionnelle
Pour plus d'informations, voir `Schéma_électronique.png`
1. **Alimentation (`U1` - Module `MP1584EN`) :** Convertisseur à découpage abaisseur (*Step-Down Buck*) relié à la batterie LiPo via le connecteur XT30 (`J1`) et l'interrupteur général (`SW1`). Il régule une tension de $+5\text{ V}$ qui alimente la logique (`Arduino Nano` via sa broche 27 `+5V`, le pont en H `L293D` sur `VCC1` et les capteurs). La tension batterie brute (`+BATT`) alimente directement la puissance moteur (`VCC2` du `L293D`), épaulée par un condensateur réservoir `C3` de $470\,\mu\text{F}$.
2. **Acquisition Infrarouge (`J101` à `J107`) :** 7 capteurs optiques réflexifs. Chaque entrée analogique (`A0` à `A6`) possède une résistance de tirage (*pull-up*) de $5\text{ k}\Omega$ (`R1` à `R7`) reliée au $+5\text{ V}$. Chaque LED émettrice possède une résistance de limitation de $100\,\Omega$ (`R101` à `R107`).
3. **Activation synchrone des LEDs (`Pilote Led`) :** Toutes les cathodes des LEDs infrarouges rejoignent le collecteur d'un transistor NPN `2N2222` (`Q1`), piloté sur sa base via une résistance de $220\,\Omega$ (`R201`) par la broche **`D13`** (`PB5`, label `Pilote`).
4. **Puissance Moteur (`U101` - `L293D`) :** Double pont en H pilotant les deux moteurs à courant continu via les borniers `J110` et `J111`.


### 2.2 Architecture logicielle en 3 couches (parallélisation)

Pour ne jamais dépendre du matériel pendant le développement, le code est découpé en trois couches strictes :

```text
+-------------------------------------------------------------------+
| COUCHE 3 — APPLICATION (examples/f1_main/f1_main.ino)             |
| Machine d'états : IDLE_CALIB -> LINE_FOLLOW -> AVOID_CUBE         |
|                              -> WALL_FOLLOW -> HARD_STOP          |
+-------------------------------------------------------------------+
        |                       |                       |
        v                       v                       v
+---------------+      +------------------+      +------------------+
| COUCHE 2      |      | COUCHE 2         |      | COUCHE 2         |
| Interpréteur  |      | Régulateurs PID  |      | Stratégie        |
| de ligne      |      | (ligne & mur)    |      | d'évitement Q2   |
| (poids,       |      | + profil vitesse |      | (séquence temps) |
|  marques)     |      |                  |      |                  |
+---------------+      +------------------+      +------------------+
   ^ (valeurs               ^ (erreur,                ^ (dist_front,
   |  0..1000)              |  dist_left)             |  dt)
+-------------------------------------------------------------------+
| COUCHE 1 — HAL / PILOTES MATÉRIELS (src/config.h + .cpp)          |
| line_sensor | obstacle_sensor | moteurs |                         |
| (Seule couche qui touche aux broches Arduino, PWM et ADC)         |
+-------------------------------------------------------------------+
```

**Règle d'or :** la couche 2 (calculs purs) n'appelle jamais `analogRead()`, `digitalWrite()` ni `millis()`. Elle prend des nombres en entrée et retourne des nombres en sortie.


---

### 2.3 Pinout de référence

| Broche Arduino | Port / Bit AVR | Label KiCad | Connecteur / Composant | Rôle fonctionnel dans le robot |
| :--- | :--- | :--- | :--- | :--- |
| **`A0`** | `PC0` (ADC0) | `A0` | `J101` (`Line_sensor_1`) | **Capteur `C0` (Externe Droit)** : Détection marques Départ/Arrivée ($40\text{ mm}$) et croisements |
| **`A1`** | `PC1` (ADC1) | `A1` | `J102` (`Line_sensor_2`) | **Capteur `C1` (Ligne Droit)** : Suivi de ligne | 
| **`A2`** | `PC2` (ADC2) | `A2` | `J103` (`Line_sensor_3`) | **Capteur `C2` (Ligne Centre-Droit)** : Suivi de ligne  |
| **`A3`** | `PC3` (ADC3) | `A3` | `J104` (`Line_sensor_4`) | **Capteur `C3` (Ligne Centre)** : Suivi de ligne (Référence $0$) |
| **`A4`** | `PC4` (ADC4) | `A4` | `J105` (`Line_sensor_5`) | **Capteur `C4` (Ligne Centre-Gauche)** : Suivi de ligne |
| **`A5`** | `PC5` (ADC5) | `A5` | `J106` (`Line_sensor_6`) |  **Capteur `C5` (Ligne Gauche)** : Suivi de ligne |
| **`A6`** | `ADC6` | `A6` | `J107` (`Line_sensor_7`) |**Capteur `C6` (Externe Gauche)** : Détection des croisements perpendiculaires ($90^\circ$)  |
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

**Disposition physique des capteurs IR (vue de dessus, sens de la marche vers le haut ↑) :**

```text
          ▲  Avant du robot (sens de marche)  ▲

   [A5]     [A4]     [A3]     [A2]     [A1]             [A6]    [A0]
   Ligne    Centre   Centre   Centre   Ligne            Ext.     Ext.
   Gauche   Gauche            Droit    Droit            Gauche   Droit
   (C5)     (C4)     (C3)     (C2)     (C1)             (C6)     (C0)

                        <--------- Barrette de suivi ---------->
```

> **Note :** Les 5 capteurs centraux (`A5` à `A1`) servent au calcul du barycentre (suivi de ligne). Les 2 capteurs externes (`A6` gauche et `A0` droit) sont espacés du bloc de suivi et servent à la détection des croisements $90^\circ$ et des marques Départ/Arrivée.

---


## 3. Analyse du Règlement F1 et Solutions Techniques

| Contrainte du règlement | Impact sur le robot | Solution technique implémentée |
| :--- | :--- | :--- |
| **Ligne noire de $19\text{ mm}$, chicanes et rayon min de $20\text{ cm}$** | Risque d'oscillation et de décrochage à haute vitesse. | Asservissement **PD discret à $100\text{ Hz}$** sur barycentre des 5 capteurs centraux (`A1` à `A5`) + réduction automatique de la vitesse de base lorsque $\|\text{Erreur}\|$ est forte. |
| **Croisements perpendiculaires à $90^\circ$** | Le robot a l'interdiction absolue de tourner à un croisement. | Si les deux capteurs externes détectent du noir, ce n'est pas la ligne d'arrivée mais un croisement. |
| **Marques Départ / Arrivée ($40\text{ mm}$ à droite) et arrêt $< 1\text{ m}$** | Le robot doit s'arrêter tout seul entre la ligne d'arrivée et la ligne de départ ($1\text{ m}$) pendant $\ge 5\text{ s}$. | Si le capteur externe droit détecte du noir **sans** que le capteur externe gauche n'en détecte : 1re impulsion = Départ ; 2e impulsion = Arrivée $\rightarrow$ **Freinage actif par inversion de polarité ($150\text{ ms}$) puis court-circuit magnétique**. |
| **Qualification Q2 : Cube de $100\text{ mm}$ sur la piste** | Tout contact avec le cube invalide l'essai. Situé à $\ge 1\text{ m}$ d'un virage. | L'ultrason avant (`D6`/`D7`) scrute en tâche de fond . Si $\text{distance} \le $ `DISTANCE_SECURITE_OBSTACLE_CM` sur 2 mesures consécutives : passage dans l'état `AVOID_OBSTACLE`. |
| **Qualification Q1 : Disparition de la piste en virage gauche + Mur à $15\text{ cm}$** | Plus aucune ligne noire au sol ; un mur de $10\text{ cm}$ de haut longe la gauche à $15\text{ cm}$. | Si les 5 capteurs centraux lisent du blanc (`total_activation < seuil`) **ET** que l'ultrason gauche (`D11`/`D12`) mesure entre $8\text{ cm}$ et $25\text{ cm}$ : basculement automatique sur un **PID de suivi de mur** ($\text{consigne} = 150\text{ mm}$) jusqu'au retour de la ligne noire. |
| **Chapitre 10 : Éclairage ambiant non uniforme** | Les ombres ou spots lumineux faussent les seuils des phototransistors. | **Détection synchrone via `D13` (`Q1`)** : pour chaque cycle, on mesure `ADC_ON` (`D13 = HIGH`), puis `ADC_OFF` (`D13 = LOW`). La différence `Δ = ADC_ON - ADC_OFF` permet de soustraire la composante de lumière ambiante. | |
| **Chapitre 5 : Aucun PC autorisé pendant les 3 min d'essais** | Impossible de recompiler pour ajuster la vitesse ou recalibrer les capteurs. | Routine d'auto-calibration au démarrage + utilisation d'un potentiomètre réglable au tournevis sur la broche libre `A7` pour ajuster la vitesse maximale sur le terrain. |

---


## 4. Protocole pour tester le code

1. **Orientation de l'Arduino Nano :** Le connecteur **USB** doit impérativement pointer vers le **connecteur jaune XT30 et le module abaisseur vert `U1`**.(On peut aussi vérifier que les broches `GND` de l'Arduino sont connectées avec la borne négative du connecteur `XT30`) Sens de la batterie: `+` en bas, `-` en haut.
2. **Réglage préalable du convertisseur Buck `U1` (`MP1584EN`) :** La sortie `OUT+` du régulateur est reliée directement à la broche `+5V` de l'Arduino **ne jamais l'insérer avant d'avoir mesuré $+5.0\text{ V}$ au voltmètre**. Une tension supérieure à $5.5\text{ V}$ détruirait instantanément le microcontrôleur.
3. **Emplcaement du code  :** Le code doit être placé dans le dossier `Arduino/libraries`. Faire git clone dans ce dossier.
4. **Librairies/dépendances :** Installer à partir de l'Arduino IDE la librairie `NewPing`

---

## 5. Spécification et plan de test — Module `line_sensor`

### 1. Rôle et contrat du module
Le module transforme la lecture électrique des capteurs infrarouges en informations directement exploitables par l'asservissement et la machine d'états :
* **Une seule acquisition par cycle** (`line_sensor_update()`), pour que toutes les grandeurs (valeurs brutes, normalisées, erreur, flags) soient synchronisées sur le même instant.
* **Immunité à la lumière ambiante** : les différentes teintes de blanc/noir n'affectent pas le suivi de ligne
* **Découplage matériel** : le code fonctionne avec et sans les capteurs de ligne d'arrivée. 

### 2. Hypothèses physiques à vérifier au premier test
* **Emplacement des capteurs** : Fixer l'ordre et la distances des capteurs entre eux dans `config.h`.
* **Comportement du phototransistor** : Déterminer la correspondance entre l'état haut/bas et le blanc/noir des capteurs.
* **Temps d'établissement** : Vérifier que le délai de commutation de `D13` (ex. `150 µs`) suffit pour atteindre une chute franche sans fausser la mesure.

### 3. Matrice des cas de test (critères PASS / FAIL)

| ID | Catégorie | Scénario testé | Entrée / Condition | Résultat attendu | Validation (PASS/FAIL) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`IR-01`** | Matériel | État statique et dynamique de chaque capteur | Robot immobile sur surface blanche | Chute franche `off - on` sur chaque capteur (pas de LED éteinte, pas de piste coupée, et temps de réponse OK à la vitesse nominale). | FAIL *(matériel réel requis)* |
| **`IR-02`** | Limite / Bug | **État non calibré** | Appel de `update()` juste après `init()` ou `reset_calibration()` | Aucun underflow `uint16_t` ni division par zéro ; comportement déterministe et alerte de calibration absente. | PASS (Wokwi) — `min:1023 max:0`, `is_calibrated == false`, `raw` `[0..1023]`, `norm` `[0..1000]` |
| **`IR-03`** | Calibration | Balayage blanc / noir | Passage complet de tous les capteurs sur la piste | `cal_min` < `cal_max` et amplitude `>= SEUIL_AMP_MIN` sur chaque capteur ; bilan consultable via l'API. | PASS (Wokwi) |
| **`IR-04`** | Limite | Bruit ou saturation lumineuse | Lumière ambiante forte (`off` bas) ou `lecture_on > lecture_off` | La valeur brute reste bornée dans `[0, 1023]`, sans bascule artificielle vers un faux blanc (`0`). | FAIL *(matériel réel requis)* |
| **`IR-05`** | Règlement Ch.10 | Immunité éclairage externe | Lampe externe rapprochée sur surface fixe | La composante ambiante bouge mais la réflectance utile (`diff`) reste stable tant que le capteur ne sature pas. | FAIL *(matériel réel requis)* |
| **`IR-06`** | Normalisation | Cohérence d'échelle | Capteur sur blanc puis sur noir après calibration | Valeur normalisée proche de `0` sur blanc et de `1000` sur noir, bornée dans `[0, 1000]`. | PASS (Wokwi) |
| **`IR-07`** | Guidage (Q3) | Barycentre et signe d'erreur | Ligne déplacée de gauche à droite sous les capteurs centraux | `0` centré, signe cohérent gauche/droite (convention documentée dans `.h`), variation monotone sans saut. | PASS (Wokwi) |
| **`IR-08`** | Limite | Perte de piste | Tous les capteurs centraux sur du blanc | `piste_perdue == true` et erreur saturée dans la direction de la dernière vue (pas de valeur arbitraire incohérente). | PASS (Wokwi) |
| **`IR-09`** | Règlement Q3 | Distinction **Croisement 90°** vs **Marque Départ/Arrivée** | Capteurs externes `A0` et `A6` actifs ensemble vs `A0` (droit) seul | `A0 + A6` → `CROISEMENT_90` (ne jamais arrêter le robot). Marque droite seule → `MARQUE_DROITE`. | PASS (Wokwi) |
| **`IR-10`** | Temps réel | Durée d'exécution | Mesure de `line_sensor_update()` sur `N` cycles | Durée connue en `µs`, très inférieure au budget de la boucle d'asservissement (`10 000 µs` à `100 Hz`). | PASS (Wokwi) — 200 cycles : min `2200 µs`, moy `2207 µs`, max `2276 µs` (~22 % du budget) |


### 4. Contraintes d'architecture pour `line_sensor.h` / `.cpp`
* Aucun calcul de marque ni de `min`/`max` ne doit être dupliqué dans `test_line_sensor.ino` : le module expose des accesseurs en lecture seule (`cal_min`, `cal_max`, `raw_off`, `raw_on`, `norm`, `erreur`, `piste_perdue`, `marque`).
* Le fichier de test ne fait que : lire les commandes Série, appeler les fonctions du module et afficher l'état.

### 5. Critère de sortie du module
Le module `line_sensor` est considéré comme **validé** uniquement lorsque les tests `IR-01` à `IR-10` sont `PASS` sur le matériel réel (et non seulement en simulation).


## 6. Spécification et plan de test — Module `moteurs`

### 1. Rôle et contrat du module
Le module pilote le double pont en H `L293D` (`U101`) via `analogWrite()` sur `D9`/`D10` et les broches de direction `D2` à `D5`. On pourra plus tard remplacer les fonctions `analogWrite()` par une manipulation directe des registres si cela s'avère nécessaire :
* **Initialisation** sûre des broches (sorties à l'arrêt, PWM à `0`).
* **Application brute de la consigne** à chaque roue (sans gestion du seuil `VITESSE_MIN_DECOLLEMENT`, laissée à la couche 2).
* **Freinage actif** à l'arrivée (inversion de polarité pendant `150 ms`, puis court-circuit magnétique).

> **Précaution avant les tests :** Vérifier que le `L293D` ne s'échauffe pas avec l'inversion des polarités

### 2. Changements à faire après le premier test
* **Définir les constantes** : de la partie 2: réglages dynamiques de propulsion, dans `config.h`.
* **Sens de rotation des roues** : Inverser si besoin dans le code 

### 3. Matrice des cas de test (critères PASS / FAIL)

| ID | Catégorie | Scénario testé | Entrée / Condition | Résultat attendu | Validation (PASS/FAIL) |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **`MOT-01`** | Matériel / Sécurité | **État initial sûr (`init`)** | Initialisation des moteurs, aucun mouvement | `PWM_R` (`D9`) et `PWM_L` (`D10`) à `0`, broches `D2` à `D5` en sortie à l'arrêt : aucun sursaut ni rotation parasite des roues. | À tester *(matériel réel requis)* |
| **`MOT-02`** | Matériel / Câblage | **Isolation et sens — moteur droit** | Robot sur cale ; consigne droite `+130` (`VITESSE_BASE_VIRAGE`), gauche `0` | Seule la roue droite tourne, dans le sens avant du robot (pas d'effet sur le moteur gauche ; sinon inverser `D2`/`D3` ou le câblage du bornier correspondant). | À tester *(matériel réel requis)* |
| **`MOT-03`** | Matériel / Câblage | **Isolation et sens — moteur gauche** | Robot sur cale ; consigne gauche `+130`, droite `0` | Seule la roue gauche tourne, dans le sens avant du robot (aucun couplage avec le moteur droit). | À tester *(matériel réel requis)* |
| **`MOT-04`** | Direction | **Marche arrière et rotations sur place** | Robot sur cale ; séquences `(-130, -130)`, `(+130, -130)`, `(-130, +130)` | Recul synchrone pour `(-, -)` et rotations opposées cohérentes pour les signes croisés, sans inversion gauche/droite ni erreur logique sur `D2`–`D5`. | À tester *(matériel réel requis)* |
| **`MOT-05`** | Contrat / Couche 1 | **Application brute sans seuil min** | Envoi de commandes| Le rapport cyclique demandé peut être mesuré à l'oscilloscope | À tester *(Wokwi / multimètre ou oscillo)* |
| **`MOT-06`** | Limite / Bug | **Saturation hors plage et débordement** | Envoi de consignes hors `[-255, +255]` (ex. `+300`, `-300`, `+1000`, `-1000`) | Commandes écrêtées à `±VITESSE_MAX_AUTORISEE` (`255`) sans overflow entier ni inversion brutale de sens (ex. `+300` ne devient jamais `+44` ni négatif). | À tester *(Wokwi / matériel)* |
| **`MOT-07`** | Dynamique / Terrain | **Décollement réel et progressivité** | Robot posé au sol sur piste ; paliers `0`, `65`, `130`, `180` (`VITESSE_BASE_LIGNE_DROITE`), `255` | Vitesse monotone à chaque palier et relevé du seuil réel de démarrage au sol (permet de valider ou d'ajuster `VITESSE_MIN_DECOLLEMENT` côté couche 2). | À tester *(matériel réel requis)* |
| **`MOT-08`** | Mécanique / Symétrie | **Dérive en ligne droite sans PID** | Robot posé au sol, consigne symétrique sur une distance mesurée | Trajectoire sensiblement rectiligne ; mesure de l'écart latéral reproductible pour diagnostiquer un moteur plus lent ou un frottement mécanique avant de régler le PID. | À tester *(matériel réel requis)* |
| **`MOT-09`** | Règlement (Arrivée) | **Freinage et arrêt** | Robot lancé au sol à sa vitesse maximale, déclenchement de la fonction de freinage | Inversion effective de polarité pendant `150 ms` puis court-circuit magnétique (`IN1 == IN2` avec `EN` actif à `255`, et non `EN = 0`) ; arrêt en moins de `1 m`, sans repartir en marche arrière. | À tester *(matériel réel requis)* |
| **`MOT-10`** | Arrêt / Sécurité | **Frein magnétique vs roue libre** | Robot sur cale lancé à `+180` : comparaison entre arrêt roue libre (`EN = 0`) et court-circuit magnétique (`IN1 == IN2`, `EN = 255`) | En roue libre la roue continue sur son inertie ; en frein magnétique la décélération est nettement plus franche et l'axe résiste davantage à la rotation manuelle. | À tester *(matériel réel requis)* |
| **`MOT-11`** | Matériel / Énergie | **Inversion brutale et stabilité alim** | Robot posé au sol, alternance rapide `+255` vers `-255` puis freinage | Aucun reset de l'Arduino Nano (chute de `+BATT` amortie par `C3` de `470 µF`, `5 V` stable), pas de surchauffe anormale du `L293D`, aucune bascule parasite des LEDs IR (`D13`). | À tester *(matériel réel requis)* |
| **`MOT-12`** | Temps réel | **Budget CPU et isolation des broches** | Mesure de durée d'exécution (`micros()`) sur `N` appels de commande ; contrôle des broches voisines | Durée très inférieure à `PERIODE_BOUCLE_MS` (`10 000 µs` à `100 Hz`) ; `D6`–`D8` et `D11`–`D13` inchangées. Si le freinage bloque `150 ms`, vérifier qu'il n'est appelé qu'à l'arrêt final. | À tester *(Wokwi / matériel)* |

### 4. Critère de sortie du module
Le module `moteurs` est considéré comme **validé** uniquement lorsque les tests `MOT-01` à `MOT-12` sont `PASS` sur le matériel réel (en complément des vérifications logiques sur Wokwi).

## 7. Spécification et plan de test — Module `ultrason - obstacle_sensor`

> Pour l'instant, seul le capteur ultrason **avant** est codé

### 1. Rôle et contrat du module
Le module pilote le capteur ultrason avant `HC-SR04` à l'aide de la librairie externe **`NewPing`** (`_sonar.ping_cm()`). Il expose une mesure de distance filtrée et cadencée sans imposer un tir ultrason à chaque itération de la boucle d'asservissement :

 **Unité** : toutes les distances sont exprimées en **centimètres (`cm`)**.

### 2. Cas de test

Les tests devront vérifier les différents points :

- **Conflits:** non interférece des capteurs [ ]
- **mesure précise** : distance fiable, faire un tableau [ ]
- **Temps d'exécution :** Temps processeur suffisament court pour ne pas perturber le robot [ ]


### 3. Avancement
Les codes ont été testé sur Wokwi, pour un seul capteur. Dans le pire cas le temps d'un tir US est de 3000 µs (champ libre), avec un temps moyen par appel de 10 à 20 µs. Les distances mesurées sont fiables (sur Wokwi), et les seuils de détection d'obstacle sont respectés.


## 8. État actuel du projet

- **PCB :** ancienne version (brancher manuellement les 2 capteurs US, +2 capteurs IR)
- **Alimentation 5.0 V (`MP1584EN`) :** [X] Validée à 5.15 V
- **Matériel vérifié :** [ ] 7 IR  [ ] 2 HC-SR04  [ ] Moteurs/L293D  [ ] Switch D8  [ ] D13/Q1

### Fichiers `src/`
- `config.h` : constantes et pinout quasiment fixées sous résèrve de changements
- `moteurs.{h,cpp}` : [écrit non testé]
- `line_sensor.{h,cpp}` : [écrit, pré-validé sur Wokwi : `IR-02`, `IR-03`, `IR-06`, `IR-08`, `IR-09`, `IR-10`]
- `obstacle_sensor.{h,cpp}` : [écrit testé sur Wokwi]
- `asservissement_pid.{h,cpp}` : [non écrit]

### Fichiers `examples/`
- `f1_main` : machine à état [non écrit]
- `test_moteurs` : [écrit non testé]
- `test_IR` : [écrit, pré-validé sur Wokwi — reste validation sur matériel réel]
- `test_US` : [écrit pré-validé sur Wokwi]
- `arduino_nano_fonctionnement` : [écrit non testé]

### Plan du projet
1. Alim 5 V + continuité [Non Fait]
2. Tests unitaires: définition des objectifs et écriture des fichiers de test [Fait]
3. `f1_main` Q3 (suivi ligne + croisements + arrêt) [Non Fait]
4. Q2 : procédure d'évitement d'obstacle [Non Fait]
5. Q1 : procédure de contournement (virage avec mur pour se repérer) [Non Fait]
6. Optimisation du code avec registres/interruptions [Non Fait]



## 9. Pistes d'amélioration

1. **line_sensor.cpp:** `digitalWrite` et `analogRead` sont encore utilisés, on peut utiliser les registres du microcontrôleur. Changer le délai actuel de 150µs (temps de commutation du transistor Pilote) peut rendre le robot plus rapide. Changer le tableau des poids des capteurs centraux.
2. **obstacle_sensor.cpp:** Implémenter le capteur latéral gauche (`D11`/`D12`, suivi de mur Q1) avec alternance temporelle des tirs pour éviter les interférences acoustiques entre les deux `HC-SR04`, puis envisager une mesure par interruptions (au lieu des appels bloquants de `NewPing`).