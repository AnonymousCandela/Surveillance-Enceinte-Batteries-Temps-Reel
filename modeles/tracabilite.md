# Matrice de traçabilité (Annexe C)

Verdicts repris du rapport final (Table 15 et annexe E, Table 21). « Partiel » = preuve incomplète, pas un défaut.

| Exigence | Modèle | Implantation | Essai | Preuve | Verdict (rapport final) |
|----------|--------|--------------|-------|--------|---------------|
| EF-01 acquisition A0 / porte D2 | Machine à états : entrées de CONTROLE | `acquisition.c` ; `materiel.c` `porte_fermee()` | S1 | Journal, 50 lectures, 20 ouvertures | **Conforme** |
| EF-02 validation (plage, saut) | Ctl : Suspect / SAUT | `acquisition.c` `lire_et_valider()` | S4 | `SAUT`, `FAUTE,5` au journal | **Conforme** |
| EF-03 commande 0 / 50 / 100 % | Actions des modes | `controle.c` `commande_mode()` ; `fan_appliquer()` | S1 | Journal + D6 à l'oscilloscope | **Conforme** : 0 %, 50 % (PWM 50 Hz), 100 % |
| EF-04 modes et transitions | T1–T11, priorité des gardes | `controle.c` `un_cycle()` | S1, S4, S6 | Codes `MODE` | **Conforme** (T1 à T11) |
| EF-05 journal | — | `journal.c` | S1–S6 | `console_*.txt` | **Conforme** |
| EF-06 / ET-05 CAN 0x180 / 0x200 | — | `can_app.c` `t_can_tx()` | S1, S5 | `console_B_2026-12-0*.txt` | **Conforme** (console du nœud B) |
| EF-07 / ES-05 / ES-06 commandes | T10, T11 ; règle de rejet | `can_app.c` `t_can_rx()`, codes 1 à 6 | S5 | `COMMANDE_OK` / `REJETEE` | EF-07 **Conforme** ; ES-05 / ES-06 **Partiel** (code 5 non provoqué) |
| EF-08 / ES-03 sans Linux ni CAN | Obs. ET-03 sans CAN | Aucune dépendance (`securite.c`) | S5 | ET-03 avec Linux et CAN arrêtés | **Conforme** (`MODE,1029`, `LINUX,0`) |
| ET-01 / ET-04 période 50 ms | Acq : y == 50 | `acquisition.c` (réveil absolu) | S1, S2 | `donnees_brutes/et01_cfg*/` | **Conforme** : 50,03 ms, gigue ≤ 0,07 ms (CFG-0/1/2) |
| ET-02 / ET-06 échéances | RTA | `mesures.c` ; `ECHEANCE_MANQUEE` | S1, S2 | dump CFG-0 / CFG-1 | **Conforme** : 0 dépassement (ET-06 partiel : non provoqué) |
| **ET-03 latence ≤ 200 ms** | `et03_latence.xml` Q1–Q4 | `acquisition.c` ; `controle.c` ; `securite.c` | S1, S2, S5 | `donnees_brutes/et03_cfg*/` + `LATENCE_US` | **Conforme** : 0 / 60 dépassement (max 129,3 ms) |
| ES-01 capteur absent / hors plage | T6 | `controle.c` `n_invalide` | S4 | `FAUTE,5` + `MODE,516` ≤ 100 ms | **Conforme** (`FAUTE,5`) |
| ES-02 réaction graduée | T6 / T8 | `controle.c` | S4, S6 | Journal | **Conforme** |
| ES-04 watchdog | T8 (cause 3) | `watchdog.c` (150 ms, IWDG 500 ms) | S6 | `CAUSE_RESET,17` × 10 ([`console_A_CFG0_2026-12-05.txt`](../donnees_brutes/console_A_CFG0_2026-12-05.txt)) | **Conforme** |
| ES-07 priorité de 0x080 | — | `can_app.c` | S5 | Latence 0x080 sous trafic | **Partiel** : 26 alarmes sous trafic, latence non chiffrée |
| ES-08 redémarrage | T1 → T2 | `main.c` | S1 | 5 redémarrages | **Conforme** (`CAUSE_RESET`) |
| **ES-09 réarmement sûr** | `rearmement.xml` R1–R7 | `controle.c` (`relache_vu`, `bouton_arme`) | S6-b | `console_S6b_final.txt` | **Conforme** : 17 réarmements, 0 arrêt parasite |
| IPC / inversion de priorité | — | `etat.c` (`k_mutex`) | S3 | dump S3 + oscilloscope | **Conforme** : 15,96 ms → 0,019 ms |
