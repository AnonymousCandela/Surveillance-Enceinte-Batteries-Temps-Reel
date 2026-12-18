# Scénarios de test et critères d'acceptation

Les essais finaux ont été faits du 3 au 7 décembre 2026 avec la version finale du code, la même que celle utilisée pour la démonstration du 8 décembre 2026. La température était simulée sur A1 (sauf pour S4) et le bus CAN était réel, avec le nœud B. Seuls les temps d'exécution des tâches et le scénario S3 (avec sa version de test à part) ont été mesurés plus tôt, le 16 novembre 2026.

## Configurations
- **CFG-0** : fonctionnement normal (`build_can`).
- **CFG-1** : tâche T_CHARGE, priorité 7, 25 ms de calcul toutes les 50 ms = 50 % de charge (`build_cfg1_can`).
- **CFG-2** : le nœud B envoie la trame 0x300 toutes les 1 ms (`trafic on`), Linux arrêté (`build_can`).

## Plan
| Test | Exigences | Niveau | Config. | Preuve | Critère |
|---|---|---|---|---|---|
| S1 | EF-01 à EF-06, ET-01 à ET-04, ES-08 | Système | CFG-0 | Oscilloscope (A1, D6, A2), journal | 50 ± 0,5 ms ; gigue ≤ 2 ms ; ET-03 ≤ 200 ms ; 0 échéance |
| S2 | ET-01 à ET-04, ET-06, ET-08 | Système | CFG-1 | Oscilloscope (A1, D11, A2), `dump_CFG1.csv` | Mêmes critères sous 50 % de charge |
| S3 | IPC, inversion de priorité | Intégration | Versions S3 | Oscilloscope (A2, A3), `dump_S3_*.csv` | Blocage avec héritage ≤ 0,1 ms |
| S4 | EF-02, ES-01, ES-02 | Défaut | TMP36 retiré | Journal (FAUTE,5, MODE) | DÉGRADÉ puis retour NOMINAL |
| S5 | EF-06 à EF-08, ES-03, ES-05 à ES-07 | Défaut | CFG-0, CFG-2 | Consoles A et B, journal | Perte CAN → DÉGRADÉ ; Linux absent → mode inchangé ; commandes invalides rejetées ; protection maintenue |
| S6 | ES-04, ES-02, ES-08 | Défaut | CFG-0 | Journal (CAUSE_RESET), DEL | ÉTAT SÛR puis redémarrage, cause 17 |

Verdict : « conforme » si le critère est respecté sur tout l'effectif ; « partiel » si une partie seulement est démontrée.

## Façon de faire (résumé)
- **ET-01 / ET-04 (période et gigue)** : sonde sur A2 (impulsion à chaque cycle de T_CONTROLE), mesure de la période sur au moins 50 périodes. CFG-0 : statistiques de l'oscilloscope DSOX1202A ; CFG-1 et CFG-2 : persistance + curseurs (DSO-X 2022A).
- **ET-03 (mise en sécurité ≤ 200 ms)** : voie 1 sur A1, voie 2 sur la sortie (D6 en CFG-0, D11 en CFG-1 et CFG-2). On bascule l'inverseur de « froid » (0,80 V) à « chaud » (1,18 V) et on lit « Retard 1→2 ». 20 essais par configuration ; la carte affiche aussi `LATENCE_US`. Réarmement entre chaque essai.
- **ET-02 / ET-06 (échéances)** : compteur `echeances` de la commande `etat` à la fin de chaque séance.
- **S3** : versions `s3.conf` / `s3_sans.conf` ; temps de blocage de T_CONTROLE mesuré sur A2/A3 à l'oscilloscope et par `mesures dump`.
- **S4** : TMP36 débranché hors tension avec `source mes` → FAUTE,5 puis DÉGRADÉ ; rebranché → NOMINAL après 5 s.
- **S5** : `vie off` / `vie on` sur B ; arrêt et relance de `supervision.py` ; `trafic on` ; commandes invalides depuis B (codes 1, 2, 3, 4, 6).
- **S6** : `bloquer ctl` et `bloquer acq` dans la console A (5 fois chacun).

## Résultats
| Scénario | n | Mesure principale | Min. / moy. / max. | Gigue / charge | Statut |
|---|---|---|---|---|---|
| S1 nominal (CFG-0) | 343 périodes ; 20 latences | Période ; ET-03 | 50,000 / 50,032 / 50,064 ms ; 58,2 / 87,6 / 129,3 ms | 0,064 ms ; 0 échéance | Conforme |
| S2 charge (CFG-1) | ≈ 4 800 périodes ; 20 latences | Période ; ET-03 | 50,004 / 50,029* / 50,053 ms ; 52,1 / 74,2 / 124,6 ms | 0,049 ms ; 50 % ; 0 échéance sur ≈ 76 400 périodes | Conforme |
| S5 trafic CAN (CFG-2) | ≈ 3 900 périodes ; 20 latences | Période ; ET-03 | 49,992 / 50,027* / 50,062 ms ; 57,2 / 79,9 / 101,2 ms | 0,070 ms ; 0x300 / 1 ms | Conforme |
| S3 inversion | 1 conflit / s | Blocage de T_CONTROLE | 15,95 ms sans héritage ; < 10 µs avec | — | Conforme |
| S4 capteur | ≥ 5 | FAUTE,5 → DÉGRADÉ | Détection en 2 lectures (≈ 100 ms) | — | Conforme |
| S5 perte CAN / Linux | 5 / 3 | Mode et protection | DÉGRADÉ en 0,5 s ; LINUX,0 en 2 s | ÉTAT SÛR maintenu | Conforme |
| S6 watchdog | 10 | Réaction au blocage | ÉTAT SÛR puis redémarrage, cause 17 | — | Conforme |

Détail : `resultats/` et `../donnees_brutes/resultats_cahier.csv`.
