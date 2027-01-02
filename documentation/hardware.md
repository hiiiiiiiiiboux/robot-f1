# ICD Matériel & Pinout
ICD = Interface Control Document

> **Source de vérité réglages :** [`src/config.h`](../src/config.h) fait seul foi pour toutes les valeurs numériques (seuils, poids, délais, gains PID, périodes).  
> **PCB actuel (ancienne version) :** brancher manuellement les 2 capteurs US et `+2` capteurs IR avec leurs résistances sur les broches `A5` et `A6` (ou utilier un autre PCB).
> **Schéma de référence :** [Schéma_électronique.png](Schéma_électronique.png).

## Correspondance matérielle

| Broche Arduino | Port / Bit AVR | Label KiCad | Connecteur / Composant | Rôle fonctionnel dans le robot |
| :--- | :--- | :--- | :--- | :--- |
| **`A0`** | `PC0` (ADC0) | `A0` | `J101` (`Line_sensor_1`) | **Capteur `C0` (Externe Droit)** : marques Départ/Arrivée (`40 mm`) et croisements |
| **`A1`** | `PC1` (ADC1) | `A1` | `J102` (`Line_sensor_2`) | **Capteur `C1` (Ligne Droit)** : suivi de ligne |
| **`A2`** | `PC2` (ADC2) | `A2` | `J103` (`Line_sensor_3`) | **Capteur `C2` (Ligne Centre-Droit)** : suivi de ligne |
| **`A3`** | `PC3` (ADC3) | `A3` | `J104` (`Line_sensor_4`) | **Capteur `C3` (Ligne Centre)** : suivi de ligne (référence `0`) |
| **`A4`** | `PC4` (ADC4) | `A4` | `J105` (`Line_sensor_5`) | **Capteur `C4` (Ligne Centre-Gauche)** : suivi de ligne |
| **`A5`** | `PC5` (ADC5) | `A5` | `J106` (`Line_sensor_6`) | **Capteur `C5` (Ligne Gauche)** : suivi de ligne |
| **`A6`** | `ADC6` | `A6` | `J107` (`Line_sensor_7`) | **Capteur `C6` (Externe Gauche)** : croisements perpendiculaires (`90°`) |
| **`A7`** | `ADC7` | *Non connecté* | Libre (Broche 26 Nano) | Réservé : potentiomètre de réglage de vitesse sur piste |
| **`D2`** | `PD2` | `IN_R1` | `U101` (`L293D` - Pin 7 `2A`) | Commande direction 1 — Moteur Droit |
| **`D3`** | `PD3` | `IN_R2` | `U101` (`L293D` - Pin 2 `1A`) | Commande direction 2 — Moteur Droit |
| **`D4`** | `PD4` | `IN_L1` | `U101` (`L293D` - Pin 15 `4A`) | Commande direction 1 — Moteur Gauche |
| **`D5`** | `PD5` | `IN_L2` | `U101` (`L293D` - Pin 10 `3A`) | Commande direction 2 — Moteur Gauche |
| **`D6`** | `PD6` | `Ultrason1_trig` | `J108` (`Ultrason_Front`) | Impulsion Trigger — Ultrason Avant (détection cube Q2) |
| **`D7`** | `PD7` (`PCINT23`) | `Ultrason1_echo` | `J108` (`Ultrason_Front`) | Retour Echo — Ultrason Avant |
| **`D8`** | `PB0` | `Switch` | `SW101` | Interrupteur départ / mode (relié à `GND`, `INPUT_PULLUP`) |
| **`D9`** | `PB1` (`OC1A`) | `PWM_R` | `U101` (`L293D` - Pin 1 `EN1,2`) | Signal PWM matériel (Timer 1 Canal A) — Vitesse Moteur Droit |
| **`D10`** | `PB2` (`OC1B`) | `PWM_L` | `U101` (`L293D` - Pin 9 `EN3,4`) | Signal PWM matériel (Timer 1 Canal B) — Vitesse Moteur Gauche |
| **`D11`** | `PB3` | `Ultrason2_trig` | `J109` (`Ultrason_Side`) | Impulsion Trigger — Ultrason Gauche (suivi de mur Q1) |
| **`D12`** | `PB4` (`PCINT4`) | `Ultrason2_echo` | `J109` (`Ultrason_Side`) | Retour Echo — Ultrason Gauche |
| **`D13`** | `PB5` | `Pilote` | `R201` -> Base `Q1` (`2N2222`) | Commande globale des LEDs infrarouges |

> **`[À vérifier]` Borniers moteurs sur `Schéma_électronique.png` :** `J110` est étiqueté `Motor_L` mais câblé sur `OUT_R1`/`OUT_R2` (`EN1,2` = `PWM_R`), et `J111` est étiqueté `Motor_R` mais câblé sur `OUT_L1`/`OUT_L2` (`EN3,4` = `PWM_L`).

## Disposition physique des capteurs IR `[À vérifier]`

Vue du dessus :

```text
          ▲  Avant du robot (sens de marche)  ▲

   [A5]     [A4]     [A3]     [A2]     [A1]             [A6]    [A0]
   Ligne    Centre   Centre   Centre   Ligne            Ext.     Ext.
   Gauche   Gauche            Droit    Droit            Gauche   Droit
   (C5)     (C4)     (C3)     (C2)     (C1)             (C6)     (C0)

                        <--------- Barrette de suivi ---------->
```
