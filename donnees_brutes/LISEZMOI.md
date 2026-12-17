# Données brutes – séance du 16 novembre 2026 (Jalon 3)

Carte Arduino UNO Q (STM32U585), Zephyr v4.5.0-rc3, poste du laboratoire. Température simulée sur A1 (SRC = SIM), CAN en boucle interne (matériel CAN demandé, pas encore reçu).

| Fichier | Contenu |
|---|---|
| `console_2026-11-16.txt` | Console RTT complète de la séance : 4 blocs `mesures dump` (CFG0, CFG1, S3_SANS_HERITAGE, S3_AVEC_HERITAGE), journal horodaté `J,<ms>,<événement>,<valeur>`, commandes `etat` et `can send` |
| `dump_CFG0.csv`, `dump_CFG1.csv` | C, B et sections critiques extraits par `tests/analyse/extraire_dump.py` (100 valeurs par tâche) |
| `dump_S3_SANS_HERITAGE.csv`, `dump_S3_AVEC_HERITAGE.csv` | Mêmes mesures pour le scénario S3 |
| `ET03_essais_console.csv` | 12 essais ET-03 : heures SAUT, FAUTE,1 et ÉTAT SÛR (ms), écart et borne de latence |
| `oscilloscope/scope_0_S3_sans_heritage.csv` | Keysight DSOX1202A, voie 1 = A2, voie 2 = A3, fenêtre 50 ms : attente de 15,95 ms |
| `oscilloscope/scope_1_controle_nominal.csv` | Version nominale, fenêtre 500 µs : impulsion A2 de 2,0 µs |
| `oscilloscope/scope_2_S3_avec_heritage.csv` | S3 avec héritage, fenêtre 10 ms : impulsion A2 < 10 µs |
| `photos/S3_sans_heritage_photo_essai1a.jpg`, `…1b.jpg` | Écran de l'oscilloscope : +Width 15,971 et 15,972 ms |
| `photos/controle_nominal_A2_photo.jpg` | Écran : +Width moyenne 1,90 µs (N = 492) |
| `photos/montage_vue_ensemble.jpg` | Montage complet de la séance |
| `photos/montage_test_multimetre_point_A_0V8016.jpg` | Multimètre : 0,8016 V au point A (30,2 °C) |
| `photos/montage_final_vue_dessus.jpg` | Montage final : les deux UNO Q reliés en CAN |
| `photos/montage_final_oscillo_ET03_83ms.jpg` | Montage final, oscilloscope : retard ET-03 de 83,312 ms |
| `photos/montage_final_multimetre_A1_0V7997.jpg` | Montage final, multimètre : 0,7997 V sur A1 (≈ 30 °C) |
| `photos/montage_final_vue_ensemble.jpg` | Montage final : banc complet, enceinte fermée |
| `photos/montage_final_enceinte_ouverte.jpg` | Montage final : enceinte ouverte, vue de dessus |
| `photos/montage_final_interieur_enceinte.jpg` | Montage final : intérieur de l’enceinte imprimée en 3D |
| `photos/montage_final_ventilateur.jpg` | Montage final : ventilateur fixé sur la paroi de l’enceinte |
| `console_A_CFG0_2026-12-03.txt` | Séance du 3 décembre, CAN à deux nœuds : perte et retour du CAN, porte, seuils, ÉTAT SÛR, réarmement, 16 LATENCE_US |
| `../can/noeud_B_projet/console_B_2026-12-03.txt` | Nœud B, même séance : alarmes 0x080 reçues |

Reproduire les tableaux du rapport (depuis `tests/analyse`) :
```
python extraire_dump.py ../../donnees_brutes/console_2026-11-16.txt CFG0 ../../donnees_brutes/dump_CFG0.csv
python stats.py ../../donnees_brutes/dump_CFG0.csv
python rta.py ../../donnees_brutes/dump_CFG0.csv
python rta.py ../../donnees_brutes/dump_CFG1.csv --charge
```
