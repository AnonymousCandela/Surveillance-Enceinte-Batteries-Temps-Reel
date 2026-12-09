# Plan CAN (Jalon 2, section 9 – à jour)

500 kbit/s, ID standard 11 bits, 8 octets. Plus l'ID est petit, plus la trame est prioritaire.

| ID | Flux | Sens | Activation | Contenu (octets) |
|---|---|---|---|---|
| 0x080 | Alarme critique | TX | Événementiel, ≤ 1 trame / 100 ms | 0 cause, 1 mode, 2 compteur, 3 séquence, 4-7 heure ms |
| 0x100 | Commande | RX | Événementiel, ≥ 20 ms entre deux | 0 type (1 forcer ventil., 2 acquitter, 3 maintenance), 1 valeur, 2 séquence |
| 0x180 | État | TX | 100 ms | 0 mode, 1 santé, 2-3 échéances manquées, 4-5 fautes, 6 séquence, 7 verrou |
| 0x200 | Mesures | TX | 100 ms | 0-1 température ×10, 2 qualité, 3 SRC (0 MES / 1 SIM), 4 porte, 5 ventilateur %, 6 séquence |
| 0x400 | Diagnostic | TX | 1000 ms | 2-3 commandes rejetées, 4-5 erreurs TX, 6 files pleines, 7 séquence |
| 0x600 | Message de vie du second nœud | RX | 100 ms | 0 compteur |

Codes de mode : 0 INIT, 1 AUTOTEST, 2 NOMINAL, 3 AVERTISSEMENT, 4 DÉGRADÉ, 5 ÉTAT SÛR, 6 MAINTENANCE.
Codes de rejet (journal `COMMANDE_REJETEE`) : 1 trop courte, 2 type inconnu, 3 valeur hors plage, 4 interdite dans ce mode, 5 périmée (> 50 ms), 6 séquence incohérente, 2xx refusée par T_CONTROLE.

## Matériel et vérification du bus

Configuration détaillée : [`configuration_finale.md`](configuration_finale.md). Second nœud : [`noeud_B_projet/`](noeud_B_projet) (deuxième UNO Q).

| Point | Exigence | Vérification |
|-------|----------|--------------|
| Transceiver | Un CAN Pal (TJA1051T/3) par nœud, alimenté en 3,3 V ; jamais D4 / D5 reliés directement à CANH / CANL | Marquage de la puce ; CANH − CANL ≈ 2 V dominant, 0 V récessif |
| Terminaisons | Interrupteur *Termination* sur ON sur les deux modules, aucune résistance externe | Chaque module seul, hors tension : ≈ 120 Ω |
| Bus assemblé | Exactement 2 × 120 Ω | Hors tension : **60 Ω ± 5 Ω** entre CANH et CANL (≈ 40 Ω = une de trop ; ≈ 120 Ω = une manquante) |
| Liaison physique | Échange réel entre deux nœuds (`build_can`, sans la boucle interne) | Trames 0x180 / 0x200 / 0x080 affichées par le nœud B ; commande 0x100 → `COMMANDE_OK` au journal |
| Faute autorisée | Perte du message de vie | `vie off` sur le nœud B → DÉGRADÉ en ≤ 500 ms ; jamais de court-circuit CANH / CANL, câblage modifié hors tension |

**État (3 au 6 décembre 2026)** : bus réel à deux UNO Q en service (`build_can`, sans boucle interne). Les consoles montrent les alarmes 0x080 reçues par le nœud B, des commandes 0x100 acceptées (`COMMANDE_OK`) ou rejetées (`COMMANDE_REJETEE`), et la perte puis le retour du CAN (`CAN_ETAT`). Données : `donnees_brutes/console_A_*_2026-12-0*.txt` et `noeud_B_projet/console_B_2026-12-0*.txt`. Le bilan chiffré du scénario S5 (périodes des trames, latence de 0x080 sous trafic) reste à faire.
