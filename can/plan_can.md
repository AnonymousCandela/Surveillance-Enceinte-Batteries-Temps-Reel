# Plan CAN

## Configuration

- FDCAN1 sous Zephyr natif, D4 (TX) / D5 (RX)
- 500 kbit/s, identifiants standard 11 bits, 8 octets de données
- Deux terminaisons de 120 Ω, une à chaque extrémité du bus
- Un identifiant plus petit gagne l'arbitrage : les ID reflètent la criticité

## Messages

| ID | Flux | Sens | Activation | Priorité |
|----|------|------|------------|----------|
| 0x080 | Alarme critique | TX | Événementiel ; rappel limité à 1 trame / 100 ms | Très haute |
| 0x100 | Commande de protection | RX | Événementiel ; validée avant application | Haute |
| 0x180 | État du système | TX | 100 ms | Moyenne |
| 0x200 | Mesures | TX | 100 ms | Moyenne / faible |
| 0x300 | Trafic de charge (essai CFG-2) | — | 1 ms | Test seulement |
| 0x400 | Diagnostic | TX | 1000 ms | Faible |
| 0x600 | Message de vie du second nœud | RX | Périodique | Perte → DÉGRADÉ en ≤ 500 ms |

Une condition persistante ne produit jamais de rafale. Les commandes 0x100 sont validées (type, plage, mode courant, séquence, fraîcheur) avant toute action ; les rejets sont journalisés avec un code de 1 à 6.

## État actuel

Aucun essai CAN physique n'a encore été réalisé : le matériel commun commandé par le laboratoire (transceiver 3,3 V, second nœud) n'est pas arrivé. La boucle interne testée au Jalon 3 (`CONFIG_APP_CAN_BOUCLE`, `COMMANDE_OK` et 14 rejets code 4) valide seulement le logiciel, pas le bus.

## Vérification prévue à la réception du matériel

| Point | Exigence | Vérification |
|-------|----------|--------------|
| Références | Matériel commun défini par l'enseignant | Référence et version de chaque module (photo) |
| Transceiver | Un transceiver physique par nœud ; jamais D4 / D5 reliés directement à CANH / CANL | Marquage de la puce ; CANH − CANL ≈ 2 V dominant, 0 V récessif |
| Terminaisons | Une 120 Ω à chaque extrémité | Chaque module seul, hors tension : ≈ 120 Ω si présente |
| Bus assemblé | Exactement 2 × 120 Ω | Hors tension : **60 Ω ± 5 Ω** entre CANH et CANL (≈ 40 Ω = une de trop ; ≈ 120 Ω = une manquante) |
| Liaison physique | Échange réel entre deux nœuds | Trames 0x180 / 0x200 tracées sur le second nœud ; commande 0x100 reçue → `COMMANDE_OK`, avec `CONFIG_APP_CAN_BOUCLE` désactivé |

Essais associés : scénario S5 dans [`tests/plan_essais.md`](../tests/plan_essais.md).
