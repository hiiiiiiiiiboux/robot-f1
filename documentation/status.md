# État du projet & Jalons

Référence tests : [tests.md](tests.md) · Référence matériel : [hardware.md](hardware.md).

## État matériel

| Élément | État | Note |
| :--- | :--- | :--- |
| Alim `MP1584EN` (`5.15 V`) | `[x]` Validée | Mesurée à `5.15 V` |
| Continuité `GND` / `XT30` | `[x]` Validée |  |
| 7 capteurs IR (`A0`–`A6`) | `[ ]` En cours | Ancien PCB : capteur 4 fonctionne mais le lien du GND semble disfonctionner |
| 2 capteurs `HC-SR04` | `[ ]` Non vérifié | Ancien PCB : câblage manuel |
| Moteurs / `L293D` (`U101`) | `[ ]` Non vérifié | Vérifier inversion labels `J110`/`J111` ([hardware.md](hardware.md)) |
| Switch `D8` (`SW101`) | `[ ]` Non vérifié | Pull-up interne requis |
| Pilote LEDs IR `D13` / `Q1` | `[ ]` Non vérifié | Transistor `2N2222` |

## Fichiers `src/`

| Fichier | État | Notes |
| :--- | :--- | :--- |
| `src/config.h` | Fixé (sous réserve) | Constantes et pinout de référence |
| `src/line_sensor.{h,cpp}` | Écrit — pré-validé Wokwi | `IR-02`, `IR-03`, `IR-06`, `IR-07`, `IR-08`, `IR-09`, `IR-10` (`PASS` Wokwi) |
| `src/moteurs.{h,cpp}` | Écrit — non testé | Validation matérielle requise (`MOT-01`–`MOT-12`) |
| `src/obstacle_sensor.{h,cpp}` | Écrit — pré-validé Wokwi | Capteur avant uniquement ; doc `.h` cite `OBSTACLE_DISTANCE_MAX_CM` vs `DISTANCE_SECURITE_OBSTACLE_CM` dans `.cpp` |
| `src/asservissement_pid.{h,cpp}` | Non écrit | Couche 2 (PID ligne et suivi mur) |

## Fichiers `examples/`

| Fichier | État | Notes |
| :--- | :--- | :--- |
| `examples/arduino_nano_fonctionnement` | Écrit — non testé | Auto-diagnostic entrées/sorties Nano |
| `examples/test_IR` | Écrit — pré-validé Wokwi | Validation sur matériel réel restante |
| `examples/test_moteurs` | Écrit — non testé | Banc `MOT-01`–`MOT-12` |
| `examples/test_US` | Écrit — pré-validé Wokwi | En-tête `@file` mentionne `test_obstacle.ino` |
| `examples/f1_main` | Non écrit | Machine d'états principale |

## Jalons ordonnés

1. `[x]` Définition des objectifs, documentation et organisation du projet
2. `[x]` Ecriture des tests unitaires
3. `[ ]` Vérifier continuité `GND`/`XT30`, `D13`/`Q1`, `Switch D8` et valider les bancs unitaires sur matériel réel (`test_IR`, `test_moteurs`, `test_US`).
4. `[ ]` Écrire `src/asservissement_pid.{h,cpp}` et `examples/f1_main/f1_main.ino` pour **Q3** (suivi ligne + croisements + arrêt).
5. `[ ]` Implémenter **Q2** : évitement d'obstacle (`AVOID_OBSTACLE`).
6. `[ ]` Implémenter **Q1** : suivi de mur latéral gauche (`WALL_FOLLOW`).
7. `[ ]` Optimiser registres / interruptions si nécessaire.


## Pistes d'amélioration `[Backlog]`

- `[Backlog]` `src/line_sensor.cpp` : remplacer `digitalWrite`/`analogRead` par accès registres, affiner `LINE_DELAI_ETABLISSEMENT_US` et revoir le tableau des poids des capteurs centraux.
- `[Backlog]` `src/obstacle_sensor.cpp` : ajouter le capteur latéral gauche (`PIN_US_LEFT_*`, Q1) avec alternance temporelle des tirs anti-interférences, puis étudier une mesure par interruptions (à la place des appels bloquants `NewPing`).
