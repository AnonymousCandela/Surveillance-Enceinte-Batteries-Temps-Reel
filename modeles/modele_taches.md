# Modèle de tâches (version finale)

Ordonnancement préemptif à priorité fixe (Zephyr), plus petit nombre = plus prioritaire. C = maximum mesuré sur la carte (compteur de cycles à 160 MHz, `donnees_brutes/dump_CFG0.csv`) ; ce n'est pas un WCET garanti.

| Tâche | Type | C max | T / Tmin | D | Prio. | Pile | Ressources / IPC | Réaction en cas de problème |
|---|---|---|---|---|---|---|---|---|
| T_SECURITE | Sporadique | 15 µs | Tmin 10 ms | 10 ms | 1 | 1024 o | `sem_securite` (limite 1), atomiques | Ventilateur 100 % verrouillé, isolement, alarme 0x080 |
| T_WATCHDOG | Périodique | 2 µs | 100 ms | 100 ms | 2 | 768 o | Signes de vie, IWDG 500 ms | Tâche critique muette 150 ms → ÉTAT SÛR ; 1 s → redémarrage |
| T_ACQUISITION | Périodique | 45 µs | 50 ms | 20 ms | 3 | 1024 o | `q_mesures` (écrit) | Mesure invalide → FAUTE,5 |
| T_CONTROLE | Périodique | 13 µs | 50 ms | 30 ms | 4 | 1536 o | `q_mesures`, `q_cmd`, mutex `m_etat` | 3 mesures manquées → DÉGRADÉ |
| T_CAN_RX | Sporadique | 8 µs | Tmin 20 ms | 20 ms | 5 | 1024 o | `q_can_rx`, `q_cmd` | Commande invalide rejetée (codes 1 à 6) |
| T_CAN_TX | Périodique | 68 µs | 100 ms | 100 ms | 6 | 1024 o | `m_etat` (lecture) | Erreur TX comptée (0x400) |
| T_SUPERVISION | Périodique | 35 µs | 1000 ms | 1000 ms | 8 | 1536 o | `m_etat`, UART | Linux muet 2 s → LINUX,0 |
| T_JOURNAL | Apériodique | 91 µs | 100 ms | 500 ms | 9 | 1536 o | `q_journal` (32 messages) | File pleine : événement perdu compté |
| T_CHARGE (CFG-1 seulement) | Périodique | 25,0 ms | 50 ms | 50 ms | 7 | 768 o | aucune | — |

Mutex `m_etat` : `k_mutex` de Zephyr (héritage de priorité), attente bornée à 5 ms (au-delà : FAUTE,100+tâche). Un seul verrou, donc aucun ordre d'acquisition n'est nécessaire.

Analyse des temps de réponse avec C et B mesurés : voir `tests/resultats/rta_CFG0.md` et `rta_CFG1.md` (toutes les tâches R ≤ D ; U ≈ 0,5 % en CFG-0, 50,5 % en CFG-1).
