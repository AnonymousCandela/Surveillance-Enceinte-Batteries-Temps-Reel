# Plan CAN (version finale)

500 kbit/s, ID standard 11 bits, 8 octets. Plus l'ID est petit, plus la trame est prioritaire.

| ID | Flux | Sens | Activation | Contenu (octets) |
|---|---|---|---|---|
| 0x080 | Alarme critique | TX | Événementiel, ≤ 1 trame / 100 ms | 0 cause, 1 mode, 2 compteur, 3 séquence, 4-7 heure ms |
| 0x100 | Commande | RX | Événementiel, ≥ 20 ms entre deux | 0 type (1 forcer ventil., 2 acquitter, 3 maintenance), 1 valeur, 2 séquence |
| 0x180 | État | TX | 100 ms | 0 mode, 1 santé, 2-3 échéances manquées, 4-5 fautes, 6 séquence, 7 verrou |
| 0x200 | Mesures | TX | 100 ms | 0-1 température ×10, 2 qualité, 3 SRC (0 MES / 1 SIM), 4 porte, 5 ventilateur %, 6 séquence |
| 0x300 | Trafic de test du nœud B (CFG-2 seulement) | Bus | 1 ms, sur commande `trafic on` | Données sans effet, rejetées par le filtre de A |
| 0x400 | Diagnostic | TX | 1000 ms | 2-3 commandes rejetées, 4-5 erreurs TX, 6 files pleines, 7 séquence |
| 0x600 | Message de vie du second nœud | RX | 100 ms | 0 compteur |

Codes de mode : 0 INIT, 1 AUTOTEST, 2 NOMINAL, 3 AVERTISSEMENT, 4 DÉGRADÉ, 5 ÉTAT SÛR, 6 MAINTENANCE.
Codes de rejet (journal `COMMANDE_REJETEE`) : 1 trop courte, 2 type inconnu, 3 valeur hors plage, 4 interdite dans ce mode, 5 périmée (> 50 ms), 6 séquence incohérente, 2xx refusée par T_CONTROLE.
