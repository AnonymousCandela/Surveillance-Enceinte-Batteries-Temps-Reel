# Matrice de traçabilité (28 exigences du cahier)

Exigence → modèle → code → essai → preuve → verdict. Même contenu que l'annexe E du rapport.

| Exigence | Arch. / modèle | Implantation | Test | Preuve | Verdict |
|---|---|---|---|---|---|
| EF-01 | Entrées de T_ACQUISITION | `acquisition.c`, `materiel.c` | S1 | Journal, `etat` | Conforme |
| EF-02 | Validation plage + saut | `acquisition.c` | S4, S1 | SAUT, FAUTE,5 | Conforme |
| EF-03 | Actions des modes | `controle.c`, `materiel.c` | S1 | `etat` (ventil.), D6 | Conforme |
| EF-04 | Machine à états T1–T11 | `controle.c` | S1, S4, S5, S6 | Codes MODE | Conforme |
| EF-05 | Journal horodaté | `journal.c` | S1 à S6 | `console_A_*.txt` | Conforme |
| EF-06 | Trames 0x180 / 0x200 | `can_app.c` | S1, S5 | Console B (`trace`) | Conforme |
| EF-07 | Commande 0x100 | `can_app.c`, `controle.c` | S5 | COMMANDE_OK | Conforme |
| EF-08 | Linux non critique | `supervision.c`, `supervision.py` | S5 | LINUX,0 / LINUX,1 | Conforme |
| EF-09 | Injection de fautes | Commandes de la console, `charge.c` | S2, S4 à S6 | Journal | Conforme |
| EF-10 | Indicateurs de santé | `etat`, 0x180, CAUSE_RESET | S1, S6 | `etat`, journal | Conforme |
| ET-01 | Période 50 ms | `acquisition.c` | S1, S2, S5 | (voir rapport) | Conforme |
| ET-02 | D définies, analyse R | `config.h`, `rta.py` | S1, S2 | (voir rapport) | Conforme |
| ET-03 | Séquence, automate | `acquisition.c`, `securite.c` | S1, S2, S5 | (voir rapport) | Conforme |
| ET-04 | Gigue ≤ 2 ms | `acquisition.c` | S1, S2, S5 | (voir rapport) | Conforme |
| ET-05 | Plan CAN | `can_app.c` | S1, S5 | Console B | Conforme |
| ET-06 | Compteur d'échéances | `mesures.c`, `journal.c` | S1, S2 | `echeances=0` | Partiel (non provoqué) |
| ET-07 | Effectifs | — | S1, S2, S5 | (voir rapport), (voir rapport) | Conforme |
| ET-08 | Charge et trafic bornés | `charge.c`, nœud B | S2, S5 | Section 7 | Conforme |
| ES-01 | T6 capteur | `controle.c` | S4 | FAUTE,5 | Conforme |
| ES-02 | T6 / T8 | `controle.c` | S4, S6 | Codes MODE | Conforme |
| ES-03 | Protection locale | `securite.c` | S5 | MODE,1029 | Conforme |
| ES-04 | Watchdog + IWDG | `watchdog.c` | S6 | CAUSE_RESET,17 | Conforme |
| ES-05 | Six contrôles | `can_app.c` | S5 | COMMANDE_REJETEE | Partiel (âge) |
| ES-06 | Rejet journalisé | `can_app.c` | S5 | Codes 1 à 4 et 6 | Partiel (code 5) |
| ES-07 | ID par criticité | `can_app.c` | S5 | 26 alarmes sous trafic | Partiel (latence) |
| ES-08 | T1 → T2, cause | `main.c` | S1, S6 | CAUSE_RESET | Conforme |
| ES-09 | Valeurs par défaut | `config.h`, AUTOTEST 100 % | Inspection | `config.h` | Conforme |
| ES-10 | Limites déclarées | — | Inspection | Section 10 | Conforme |

CFG-0 : version normale ; CFG-1 : 50 % de charge (T_CHARGE) ; CFG-2 : trafic CAN 0x300 toutes les 1 ms.
