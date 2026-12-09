# Plan d'essais et scénarios S1 à S6 (Annexe D)

## Conditions communes

| Paramètre | Valeur |
|-----------|--------|
| Version du code | Étiquette `jalon4` ; builds `build_nominal`, `build_cfg1`, `build_s3`, `build_s3_sans` |
| Configurations | **CFG-0** nominal ; **CFG-1** charge `T_CHARGE` 25 ms toutes les 50 ms ; **CFG-2** trafic CAN 0x300 toutes les 1 ms + Linux arrêté |
| Source de température | SIM (A1) tant que le TMP36 manque ; MES dès son arrivée (chaque fichier indique `SRC`) |
| Instruments | Oscilloscope 2 voies (CSV + PNG), journal horodaté (ms) + `LATENCE_US` (µs), outil de trace du second nœud CAN |
| Données brutes | Un fichier par série dans `donnees_brutes/` |
| Verdict | **Conforme** : tous les critères respectés sur tout l'effectif. **Non conforme** : au moins une mesure valide viole un critère. **Non démontré** : preuve manquante ou incomplète |

## Critères temporels

| Grandeur | Unité | N | Critère | Instrument |
|----------|-------|---|---------|------------|
| Latence ET-03 (A1 → D6) | ms | 20 / config | max ≤ 200 ms (attendu 50 à 100,1) | Oscilloscope |
| Latence interne m1 → commande | µs | 20 / config | ≈ 50 000 µs + traitement ≤ 100 µs | `LATENCE_US` |
| Période d'acquisition | ms | 50 | 50 ± 0,5 ms ; gigue ≤ 2 ms | Oscilloscope (marqueur) |
| C et R des tâches | µs | 100 | R ≤ D ; 0 échéance manquée | `mesures dump` |
| Blocage S3 | µs | 5 conflits | avec héritage ≤ 0,1 ms | dump + oscilloscope |
| Détection faute capteur | ms | 20 | ≤ 100 ms | Journal |
| Watchdog tâche critique | ms | 5 | ≤ 150 ms → ÉTAT SÛR | Journal |
| Période trames 0x180 / 0x200 | ms | 50 | 100 ± 5 ms | Trace CAN |
| Latence alarme 0x080 sous trafic | ms | 20 | ≤ 2 ms | Oscilloscope D12 → D4 |

## Scénarios

| Scénario | Exigences | Essai | Résultat obtenu | Verdict |
|----------|-----------|-------|-----------------|---------|
| **S1** Nominal + ET-03 (CFG-0) | EF-01, EF-03, EF-04, EF-05, ET-01 à ET-04, ES-08 | 5 démarrages ; seuils 39/40/41 et 54/55/56 °C ; 20 échelons 30 → 68 °C | AUTOTEST 2 s puis NOMINAL ; ET-03 : 54,3 à 100,2 ms (moy. 78,2) | **Conforme** pour ET-03 (20 essais) ; période d'acquisition à re-mesurer |
| **S2** Surcharge CPU (CFG-1) | ET-02, ET-03, ET-06, ET-08 | `mesures dump` après 60 s ; 20 latences ET-03 | J3 : RTA mesurée, U = 50,5 %, toutes les tâches OK | RTA conforme ; ET-03 CFG-1 **conforme** (déc. : max 124,6 ms) |
| **S3** Inversion de priorité | IPC, ET-02 | 5 conflits par version (`k_sem` puis `k_mutex`) | 15,96 ms sans héritage → 0,019 ms avec | **Conforme** |
| **S4** Défaillance capteur | EF-02, ES-01, ES-02 | 20 retraits du fil ; 20 pics isolés | J3 : 64 passages en DÉGRADÉ ; retour ≥ 5,35 s | **Conforme** (J3) ; série J4 prévue |
| **S5** Communication / supervision (CFG-2) | EF-06 à EF-08, ES-03, ES-05 à ES-07 | 50 trames ; 25 commandes invalides ; 20 alarmes sous trafic ; perte 0x600 ; Linux arrêté | Bus réel à deux nœuds (déc.) : 0x080 reçues, commandes acceptées / rejetées, perte du CAN ; ET-03 CFG-2 max 101,2 ms | ET-03 CFG-2 **conforme** ; reste du S5 à chiffrer |
| **S6** Blocage logiciel et réarmement | ES-02, ES-04, ES-09 | a) blocage de T_CONTROLE / T_ACQUISITION ; b) 10 réarmements ; c) arrêt juste après réarmement | b) 17 réarmements, 0 arrêt parasite ; c) aucun arrêt bouton tenu | S6-b **Conforme** ; S6-a (watchdog) prévu |

## Fautes injectées et reprise

| Faute | Injection (sans risque) | Mode attendu | Délai | Reprise |
|-------|-------------------------|--------------|-------|---------|
| Température critique | Inverseur sur 68 °C (A1) | ÉTAT SÛR, 100 %, isolement, 0x080 | ≤ 200 ms (attendu ≤ 100,1) | Nouvel appui de 3 s, T < 37 °C depuis 5 s |
| Arrêt manuel | Bouton D3 | ÉTAT SÛR | ≤ 10 ms | Idem ; arrêt réarmé après 500 ms de relâchement |
| Capteur absent / hors plage | Retrait du fil de l'entrée active | DÉGRADÉ, 100 % | ≤ 100 ms | Automatique après 5 s sans faute |
| Tâche critique bloquée | Commande `bloquer ctl` / `bloquer acq` | ÉTAT SÛR | ≤ 150 ms | Réarmement local |
| T_WATCHDOG bloquée | Arrêt du rafraîchissement IWDG | Redémarrage → AUTOTEST | ≤ 500 ms | Démarrage journalisé |
| Ventilateur inefficace | Retrait du fil de vitesse (tachymètre actif) | DÉGRADÉ si T < 40 °C, sinon ÉTAT SÛR | 2 s | Retour 5 s après le fil remis |
| Perte du CAN | Arrêt du message de vie 0x600 | DÉGRADÉ ; protection locale active | ≤ 500 ms | Retour 5 s après reprise du 0x600 |
| Linux absent | Arrêt du programme de supervision | Aucun changement | — | — |

## Démonstration

1. Banc hors tension : câblage, alimentation 5 V limitée à 0,5 A (CAN : 60 Ω au multimètre)
2. Mise sous tension : AUTOTEST 2 s (ventilateur 100 %) puis NOMINAL
3. Potentiomètre 30 → 45 °C : DEL jaune, ventilateur 50 %, retour après 5 s sous 37 °C
4. ET-03 : inverseur sur 68 °C, oscilloscope A1 / D6 → DEL rouge + bleue, ventilateur 100 %
5. Réarmement : relâchement, nouvel appui de 3 s, aucun arrêt parasite
6. Faute capteur : DÉGRADÉ en ≤ 100 ms puis retour automatique
7. Blocage de T_CONTROLE : watchdog → ÉTAT SÛR
8. CAN (si matériel) : arrêt du 0x600 → DÉGRADÉ, puis ÉTAT SÛR sur surchauffe
9. Linux arrêté + surchauffe : protection identique
