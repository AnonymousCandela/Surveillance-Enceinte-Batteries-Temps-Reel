# Machine à états – transitions (voir `machine_etats.png`)

À chaque cycle de 50 ms, T_CONTROLE teste les conditions dans cet ordre : faute critique, faute gérable, condition propre au mode. Une seule transition par cycle.

| N° | De → vers | Condition (garde) | Action |
|---|---|---|---|
| T1 | INIT → AUTOTEST | Initialisation terminée | Ventilateur 100 % |
| T2 | AUTOTEST → NOMINAL | 2 s écoulées, aucune faute | Ventilateur 0 %, DEL verte |
| T3 | AUTOTEST → DÉGRADÉ | 2 s écoulées, faute gérable présente | Ventilateur 100 % |
| T4 | NOMINAL → AVERTISSEMENT | T ≥ 40 °C sur 2 lectures, ou montée ≥ 1 °C/s, ou porte ouverte > 30 s | Ventilateur 50 %, DEL jaune |
| T5 | AVERTISSEMENT → NOMINAL | T < 37 °C pendant 5 s, montée terminée, porte fermée | Ventilateur 0 % |
| T6 | NOMINAL, AVERTISSEMENT, MAINTENANCE → DÉGRADÉ | Faute gérable : capteur invalide (2 lectures), vie CAN absente > 500 ms, 3 mesures manquées, ventilateur inefficace avec T < 40 °C (en MAINTENANCE : capteur seulement) | Ventilateur 100 %, DEL jaune clignotante |
| T7 | DÉGRADÉ → NOMINAL | 5 s sans faute et T < 40 °C | Ventilateur 0 % |
| T8 | Tout mode → ÉTAT SÛR | Faute critique : T ≥ 55 °C sur 2 lectures, bouton d'arrêt, watchdog (150 ms), ventilateur inefficace avec T ≥ 40 °C | Ventilateur 100 % verrouillé, isolement D11, DEL rouge, alarme 0x080 |
| T9 | ÉTAT SÛR → AUTOTEST | T < 37 °C depuis 5 s, capteur valide, bouton relâché puis tenu 3 s | Verrou levé |
| T10 | NOMINAL → MAINTENANCE | Commande CAN `cmd 3 1` valide | Ventilateur 100 %, porte ignorée |
| T11 | MAINTENANCE → AUTOTEST | Commande `cmd 3 0` ou 10 min écoulées | Nouvel autotest |

Code au journal : `MODE = ancien × 256 + nouveau` (0 INIT, 1 AUTOTEST, 2 NOMINAL, 3 AVERTISSEMENT, 4 DÉGRADÉ, 5 ÉTAT SÛR, 6 MAINTENANCE).
