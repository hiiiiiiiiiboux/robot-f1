# Spécifications & Architecture

Références : [Règlement_f1.pdf](Règlement_f1.pdf) · [Schéma_électronique.png](Schéma_électronique.png) · [hardware.md](hardware.md) · [`src/config.h`](../src/config.h) (source unique des constantes numériques).

## Architecture logicielle (3 couches)

```text
+----------------------------------------------------------------------+
| COUCHE 3 — APPLICATION (examples/f1_main/f1_main.ino)                |
| Machine d'états : IDLE_CALIB -> LINE_FOLLOW -> AVOID_OBSTACLE        |
|                              -> WALL_FOLLOW -> HARD_STOP             |
+----------------------------------------------------------------------+
         |                         |                         |
         v                         v                         v
+-----------------+      +-------------------+      +------------------+
| COUCHE 2        |      | COUCHE 2          |      | COUCHE 2         |
| Interpréteur    |      | Régulateurs PID   |      | Stratégie        |
| de ligne        |      | (ligne & mur)     |      | d'évitement Q2   |
| (poids/marques) |      | + profil vitesse  |      | (séquence temps) |
+-----------------+      +-------------------+      +------------------+
   ^ (0..1000)             ^ (erreur,                 ^ (dist_front,
   |                       |  dist_left)              |  dt)
+----------------------------------------------------------------------+
| COUCHE 1 — HAL / PILOTES MATÉRIELS (src/config.h + .cpp)             |
| line_sensor | obstacle_sensor | moteurs                              |
+----------------------------------------------------------------------+
```

**Règle d'or (couche 2) :** aucun appel à `analogRead()`, `digitalWrite()` ni `millis()` (calculs purs : nombres en entrée → nombres en sortie).

## Chaîne fonctionnelle

1. **Alimentation (`U1` — `MP1584EN`) :** Buck abaisseur depuis le XT30 (`J1`) via `SW1`. Rail `+5 V` pour la logique (`Arduino Nano`, `VCC1` du `L293D`, capteurs) ; `+BATT` direct sur `VCC2` (`L293D`) avec découplage réservoir `C3`.
2. **Acquisition IR (`J101`–`J107`) :** 7 capteurs optiques réflexifs avec pull-up au `+5 V` (`R1`–`R7`) et limitation LED (`R101`–`R107`).
3. **Pilote LEDs IR (`Q1` — `2N2222`) :** cathodes IR regroupées sur le collecteur de `Q1`, commandé via `R201`.
4. **Puissance moteur (`U101` — `L293D`) :** double pont en H pilotant les deux moteurs DC via `J110` et `J111`.

## Contraintes règlement F1 → Solutions techniques

| Contrainte règlement F1 | Solution technique retenue |
| :--- | :--- |
| Ligne noire `19 mm`, chicanes, rayon min `20 cm` | PD discret (période `PERIODE_BOUCLE_MS`) sur barycentre des 5 capteurs centraux + réduction vitesse si \|erreur\| forte. |
| Croisements perpendiculaires `90°` | Deux capteurs externes actifs simultanément → `LINE_MARK_CROISEMENT_90` (ne jamais s'arrêter). |
| Marques Départ/Arrivée (`40 mm` à droite), arrêt `< 1 m` (`>= 5 s`) | Capteur externe droit seul : 1re = Départ, 2e = Arrivée → freinage actif (`MOTEUR_DUREE_FREIN_ACTIF_MS`) puis frein magnétique. |
| Q2 : cube `100 mm` sur la piste (à `>= 1 m` d'un virage) | Ultrason avant en tâche de fond ; `distance <= DISTANCE_SECURITE_OBSTACLE_CM` sur 2 mesures consécutives → état `AVOID_OBSTACLE`. |
| Q1 : disparition ligne en virage gauche + mur à `15 cm` | 5 capteurs centraux sur blanc **et** ultrason gauche valide autour de `DISTANCE_CIBLE_MUR_GAUCHE_CM` → `WALL_FOLLOW` (PID mur) jusqu'au retour ligne. |
| Ch. 10 : éclairage ambiant non uniforme | Détection synchrone via `PIN_LINE_PILOTE` (`Q1`) : `diff = raw_off - raw_on` (vérifié dans `src/line_sensor.cpp`) pour soustraire l'ambiant. |
| Ch. 5 : pas de PC pendant les 3 min d'essais | Auto-calibration au démarrage + broche analogique libre pour potentiomètre vitesse (voir [hardware.md](hardware.md)). |
