# Registre des risques (Annexe E) et question de conception

## Risques

| Risque | Cause | P | I | Prévention | Plan de repli |
|--------|-------|---|---|------------|---------------|
| Dynamique thermique trop lente | Inertie du coffret et du capteur | Moyen | Moyen | Réduire le volume interne | Source simulée (potentiomètre A1) |
| Capteur instable ou endommagé | Manipulation, câblage | Faible | Moyen | Câblage soigné, vérification avant chaque essai | Capteur de rechange ; bascule en mode simulé |
| Effet du ventilateur peu visible | Ventilateur sous-dimensionné | Faible | Moyen | Tester tôt le débit ; preuve par D6 mesuré | Ventilateur de secours |
| Bus CAN non fonctionnel | Transceiver absent, terminaison erronée | Faible | Élevé | Vérifier ≈ 60 Ω hors tension avant chaque essai | Second transceiver ; essais CAN limités et déclarés |
| Liaison MCU–Linux instable | Configuration, blocage côté Linux | Faible | Moyen | Tester la liaison séparément ; appels non bloquants | Le STM32 continue seul (`LINUX_ABSENT`) |
| Mesure de latence non fiable | Câblage GPIO, échantillon trop petit | Moyen | Moyen | Fronts matériels définis ; N = 20 ; essai à blanc | Augmenter N ; refaire la campagne |
| Incompatibilité électrique du ventilateur | Composant inadapté, courant > 0,3 A | Moyen | Élevé | Vérifier les caractéristiques ; essai à courant limité | Transistor KSP2222A retenu (voir `architecture.md`) |
| Conflit de broches | Pinout non confirmé, PWM absent sur D6 | Faible | Moyen | Valider le pinout officiel avant câblage | Réaffecter la broche |
| Matériel commandé non reçu (TMP36, contact, CAN) | Délais du laboratoire | Moyen | Moyen | Suivi de la commande | Source A1 ; fil D2–GND ; S5 déclaré non réalisé |
| Banc défaillant le jour de la démo | Carte ou poste | Faible | Élevé | Binaires compilés d'avance, 3 répétitions | Vidéo complète + données brutes |

## Question de conception : seuil + hystérésis ou pente ?

Objectif : détecter le plus tôt possible une dérive thermique anormale sans faire osciller le ventilateur près du seuil.

Les deux méthodes reçoivent exactement les mêmes profils rejoués :

| Profil | Description | Rôle |
|--------|-------------|------|
| P0 | Repos avec bruit du capteur, aucune dérive | Fausses alarmes de base |
| P1 | Dérive lente (0,5 °C/s) vers le seuil critique | Délai de détection, dérive lente |
| P2 | Dérive rapide (3 °C/s) vers le seuil critique | Délai de détection, dérive rapide |

- Seuil + hystérésis : 40 °C / retour 37 °C ; 55 °C / sortie 52 °C ; confirmation 2 échantillons
- Pente : ≥ 1,0 °C/s sur 1 s, confirmée 2 fois

**Règle de décision** : retenir la méthode qui détecte le plus vite sur P1 / P2, à condition de **0 fausse alarme sur P0**.

Statut : comparaison à mener dans le dossier final.
