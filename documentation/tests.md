# Plans de test

Référence constantes : [`src/config.h`](../src/config.h) · État global : [status.md](status.md).

## `line_sensor`

Hypothèses physiques à vérifier au premier test réel :
- Ordre physique et entraxe réel des capteurs à figer dans `src/config.h`.
- Correspondance électrique état haut/bas ↔ blanc/noir des phototransistors.
- Suffisance du délai de commutation `LINE_DELAI_ETABLISSEMENT_US` sur `PIN_LINE_PILOTE`.

| ID | Scénario / Condition | Critère PASS | État |
| :--- | :--- | :--- | :--- |
| `IR-01` | Robot immobile sur surface blanche (statique/dynamique) | Chute franche `raw_off - raw_on` sur chaque capteur (pas de LED éteinte, piste OK, temps de réponse OK) | `FAIL` *(matériel réel requis)* |
| `IR-02` | `update()` juste après `init()` ou `reset_calibration()` | Aucun underflow `uint16_t` ni division par zéro ; alerte `is_calibrated == false` | `PASS` (Wokwi) — `min:1023 max:0`, `is_calibrated == false`, `raw` `[0..1023]`, `norm` `[0..1000]` |
| `IR-03` | Balayage complet blanc / noir de tous les capteurs | `cal_min < cal_max` et amplitude `>= LINE_SEUIL_AMP_MIN` sur chaque capteur | `PASS` (Wokwi) |
| `IR-04` | Lumière ambiante forte ou `raw_on > raw_off` | Valeur brute bornée dans `[0, 1023]`, sans faux blanc (`0`) | `FAIL` *(matériel réel requis)* |
| `IR-05` | Lampe externe rapprochée sur surface fixe (Ch. 10) | Réflectance utile (`diff`) stable hors saturation | `FAIL` *(matériel réel requis)* |
| `IR-06` | Capteur sur blanc puis sur noir après calibration | `norm` proche de `0` (blanc) et `1000` (noir), bornée `[0, 1000]` | `PASS` (Wokwi) |
| `IR-07` | Ligne déplacée gauche → droite sous capteurs centraux | `0` centré, signe cohérent, variation monotone sans saut | `PASS` (Wokwi) *(à confirmer — omis de l'ancienne §8)* |
| `IR-08` | Tous les capteurs centraux sur du blanc | `piste_perdue == true` et erreur saturée dans la dernière direction connue | `PASS` (Wokwi) |
| `IR-09` | Externes `A0` + `A6` actifs ensemble vs `A0` seul | `A0 + A6` → `LINE_MARK_CROISEMENT_90` ; `A0` seul → `LINE_MARK_DROITE` | `PASS` (Wokwi) |
| `IR-10` | Benchmark durée `line_sensor_update()` sur `N` cycles | Durée très inférieure au budget `PERIODE_BOUCLE_MS` | `PASS` (Wokwi) — 200 cycles : min `2200 µs`, moy `2207 µs`, max `2276 µs` (~22 % du budget) |

## `moteurs`

> Précaution : surveiller l'échauffement du `L293D` lors des inversions de polarité.

| ID | Scénario / Condition | Critère PASS | État |
| :--- | :--- | :--- | :--- |
| `MOT-01` | Appel `moteurs_init()`, aucun mouvement | PWM à `0`, directions en sortie à l'arrêt, aucun sursaut | À tester *(matériel réel)* |
| `MOT-02` | Cale ; droite `+VITESSE_BASE_VIRAGE`, gauche `0` | Seule la roue droite tourne en avant, sans couplage gauche | À tester *(matériel réel)* |
| `MOT-03` | Cale ; gauche `+VITESSE_BASE_VIRAGE`, droite `0` | Seule la roue gauche tourne en avant, sans couplage droit | À tester *(matériel réel)* |
| `MOT-04` | Cale ; séquences `(-,-)`, `(+,-)`, `(-,+)` | Recul synchrone et rotations opposées cohérentes | À tester *(matériel réel)* |
| `MOT-05` | Commandes brutes faibles / fixes sans seuil min | Rapport cyclique conforme mesuré à l'oscilloscope | À tester *(Wokwi / oscillo)* |
| `MOT-06` | Consignes hors plage (`±300`, `±1000`) | Écrêtées à `±VITESSE_MAX_AUTORISEE`, aucun overflow ni inversion | À tester *(Wokwi / matériel)* |
| `MOT-07` | Sol ; paliers `0`, `VITESSE_MIN_DECOLLEMENT`, `VITESSE_BASE_VIRAGE`, `VITESSE_BASE_LIGNE_DROITE`, `VITESSE_MAX_AUTORISEE` | Vitesse monotone et relevé du seuil réel de décollement | À tester *(matériel réel)* |
| `MOT-08` | Sol ; consigne symétrique sans PID | Trajectoire sensiblement rectiligne ; écart latéral mesuré | À tester *(matériel réel)* |
| `MOT-09` | Sol à vitesse max ; déclenchement `moteurs_freiner()` | Inversion `MOTEUR_DUREE_FREIN_ACTIF_MS` puis frein magnétique (`IN1 == IN2`, `EN = 255`) ; arrêt `< 1 m` sans recul | À tester *(matériel réel)* |
| `MOT-10` | Cale à `+VITESSE_BASE_LIGNE_DROITE` : roue libre vs frein magnétique | Décélération franche et résistance manuelle en frein magnétique | À tester *(matériel réel)* |
| `MOT-11` | Sol ; alternance rapide `±VITESSE_MAX_AUTORISEE` puis frein | Aucun reset Nano, `+5 V` stable, pas de surchauffe `L293D`, `D13` stable | À tester *(matériel réel)* |
| `MOT-12` | Benchmark `micros()` + contrôle broches voisines | Durée `<< PERIODE_BOUCLE_MS` ; broches non moteur inchangées | À tester *(Wokwi / matériel)* |

## `obstacle_sensor`

Capteur **avant** uniquement (capteur latéral gauche non codé).

| ID | Scénario / Condition | Critère PASS | État |
| :--- | :--- | :--- | :--- |
| `US-01` | Conflits / interférences capteurs | Aucune interférence constatée | À tester *(matériel réel)* |
| `US-02` | Précision de mesure (distances connues) | Tableau distance réelle vs mesurée fiable ; seuils respectés | Pré-validé Wokwi — fiable, seuils respectés *(matériel réel à faire)* |
| `US-03` | Temps d'exécution CPU | Compatible avec la boucle `PERIODE_BOUCLE_MS` | Pré-validé Wokwi (1 capteur) — pire cas `3000 µs` (champ libre), moy. `10-20 µs` |
