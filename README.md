# robot-f1

Robot suiveur de ligne — **Club Robotique Esisar**, engagé au **TNRS (Catégorie Formule 1, Règlement v2.11)**.

## Installation

1. Cloner le dépôt dans `Arduino/libraries/` :
   ```bash
   git clone https://github.com/hiiiiiiiiiboux/robot-f1 robot-f1
   ```
2. Installer la librairie **`NewPing`** depuis le gestionnaire de librairies de l'Arduino IDE.

## Check-list sécurité avant mise sous tension / insertion Nano

- [ ] Orientation Nano : **USB** dirigé vers le connecteur jaune **XT30** et le module vert `U1`.
- [ ] Sens batterie : **`+`** en bas, **`-`** en haut.
- [ ] Continuité vérifiée entre les broches `GND` de la Nano et la borne négative du **XT30**.
- [ ] Tension `OUT+` du `MP1584EN` (`U1`) mesurée à **`+5.0 V`** au voltmètre **avant** d'insérer la Nano (jamais **`> 5.5 V`**).
- [ ] Si besoin, câbler les composants supplémentaires en suivant +[documentation/hardware.md](documentation/hardware.md)

## Documentation

- [Spécifications & architecture](documentation/specs.md)
- [ICD matériel & pinout](documentation/hardware.md)
- [État du projet & jalons](documentation/status.md)
- [Plans de test](documentation/tests.md)
- [Décisions techniques (ADR)](documentation/decisions.md)
