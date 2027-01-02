# Décisions techniques (ADR)
N.B. : ADR = Architecture Decision Record, garde une trace des décisions et des choix techniques.

> **Règle de gouvernance :** seul l'humain valide et enregistre les décisions. Une IA ne propose que des brouillons marqués `[Brouillon — à valider]`.

## Modèle

```text
### JJ/MM/AAAA — Titre
- Décision : ...
- Raison : ...
- Risque / contrepartie : ...
```

---
### 02/01/2027 — Architecture logicielle en 3 couches
- Décision : Séparer strictement HAL (couche 1), calculs purs sans appels Arduino matériels (couche 2) et machine d'états (couche 3).
- Raison : Développer et tester la logique indépendamment du matériel physique.
- Risque / contrepartie : Léger surcoût de structure (accesseurs/structs) à maintenir cohérent entre modules.

### 02/01/2027 — Commutation synchrone des LEDs IR via transistor
- Décision : Piloter les LEDs IR par un transistor NPN `2N2222` et calculer la couleur par `diff = raw_off - raw_on`.
- Raison : Rejeter l'éclairage ambiant non uniforme
- Risque / contrepartie : Double lecture ADC + délai d'établissement `LINE_DELAI_ETABLISSEMENT_US`

### 02/01/2027 — Usage actuel de `NewPing` avec cache temporel
- Décision : Utiliser la librairie `NewPing`
- Raison : Implémentation rapide et pré-validée sur Wokwi
- Risque / contrepartie : Appel bloquant au pire cas ; migration vers interruptions à prévoir lors de l'ajout du capteur latéral Q1.