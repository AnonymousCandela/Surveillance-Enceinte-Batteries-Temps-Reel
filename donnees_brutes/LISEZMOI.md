# Données brutes

Fichiers tels qu'enregistrés pendant les séances (console de la carte, oscilloscope, photos). Journal de la carte : `J,<heure ms>,<événement>,<valeur>` ; `MODE = ancien × 256 + nouveau`.

## Résultats finaux (version gelée, décembre 2026)

| Fichier / dossier | Contenu |
|---|---|
| `resultats_cahier.csv` | Tableau des statistiques demandées au cahier (section 8.2) pour ET-01, ET-03, ET-02/ET-06, S3, S5, S6 |
| `et01_cfg0/`, `et01_cfg1/`, `et01_cfg2/` | ET-01 / ET-04 : capture de l'oscilloscope (période de T_CONTROLE sur A2) et résumé CSV |
| `et03_cfg0/`, `et03_cfg1/`, `et03_cfg2/` | ET-03 : 20 essais par configuration, un CSV et une capture par essai, plus `resume_et03_*.csv` (retard lu à l'écran et recalculé depuis le CSV) |
| `console_A_CFG0_2026-12-03.txt` | Premiers essais à deux nœuds : perte et retour du CAN, porte, seuils, réarmement |
| `console_A_CFG0_2026-12-04.txt` | ET-03 en CFG-0 (`LATENCE_US`), commandes acceptées et rejetées (S5), perte du CAN |
| `console_A_CFG0_2026-12-05.txt` | S6 : 10 blocages (`bloquer ctl` / `bloquer acq`) → `CAUSE_RESET,17` ; S4 capteur absent (`FAUTE,5`) ; perte du CAN |
| `console_A_CFG1_2026-12-06.txt` | CFG-1 (50 % de charge) : ET-03, compteur d'échéances |
| `console_A_CFG2_2026-12-05.txt`, `..._2026-12-06.txt` | CFG-2 (trafic 0x300) : comportement du bus sous trafic, ET-03 (`LATENCE_US`) |
| `console_A_DEMO_2026-12-06.txt`, `..._2026-12-07.txt` | Version de démonstration (CAN + Linux) : perte et retour de Linux (`LINUX,0` / `LINUX,1`), répétition |
| `../can/noeud_B_projet/console_B_*.txt` | Console du nœud B pour les mêmes séances (trames reçues, alarmes, bilan) |

## Temps d'exécution et scénario S3 (séance du 16 novembre 2026)

| Fichier | Contenu |
|---|---|
| `console_2026-11-16.txt` | Console complète : blocs `mesures dump` (CFG0, CFG1, S3 sans et avec héritage) |
| `dump_CFG0.csv`, `dump_CFG1.csv` | C, B et sections critiques de chaque tâche (100 valeurs), extraits par `tests/analyse/extraire_dump.py` |
| `dump_S3_SANS_HERITAGE.csv`, `dump_S3_AVEC_HERITAGE.csv` | Mêmes mesures pour S3 |
| `oscilloscope/scope_0_S3_sans_heritage.csv` | A2 / A3 : attente de T_CONTROLE de 15,95 ms sans héritage |
| `oscilloscope/scope_2_S3_avec_heritage.csv` | Avec héritage : impulsion A2 de moins de 10 µs |
| `oscilloscope/scope_1_controle_nominal.csv` | Version normale : impulsion A2 de 2 µs |
| `photos/S3_sans_heritage_photo_essai1a.jpg`, `…1b.jpg` | Écran : +Width 15,971 et 15,972 ms |
| `photos/controle_nominal_A2_photo.jpg` | Écran : +Width moyenne 1,90 µs |
| `photos/maquette_vue_dessus.jpg`, `photos/armoire_interieur.jpg` | Maquette complète et intérieur de l'armoire (Figures 2 et 3 du rapport) |
| `photos/montage_test_multimetre_point_A_0V8016.jpg` | 0,8016 V au point A (30 °C) |

## Jalon 4 (23 novembre 2026)

Premiers essais ET-03 : CSV dans `oscilloscope/jalon4_ET03/`, photos d'écran `photos/photo_oscillo_ET03_essai01.jpg` à `…20.jpg`, `ET03_essais_console.csv`, `et03_latences_affichees_cfg0.csv`, console ET-03 (`console_ET03_cfg0.txt`), console S6 (`console_S6b_final.txt`) et photo du montage (`photos/photo_montage_J4_2026-11-23.jpg`). Ces essais ont été refaits sur la version finale (dossiers `et03_*`) ; ils sont gardés comme trace.

## Photos du montage final

| Fichier | Contenu |
|---|---|
| `photos/montage_final_vue_dessus.jpg` | Les deux UNO Q reliés en CAN |
| `photos/montage_final_vue_ensemble.jpg` | Banc complet, enceinte fermée |
| `photos/montage_final_enceinte_ouverte.jpg` | Enceinte ouverte, vue de dessus |
| `photos/montage_final_interieur_enceinte.jpg` | Intérieur de l’enceinte imprimée en 3D |
| `photos/montage_final_ventilateur.jpg` | Ventilateur fixé sur la paroi de l’enceinte |
| `photos/montage_final_oscillo_ET03_83ms.jpg` | Oscilloscope : retard ET-03 de 83,312 ms |
| `photos/montage_final_multimetre_A1_0V7997.jpg` | Multimètre : 0,7997 V sur A1 (≈ 30 °C) |
| `photos/montage_vue_ensemble.jpg` | Montage de la séance du 16 novembre |

## Refaire les tableaux du rapport

Depuis `tests/analyse` :
```
python stats.py ../../donnees_brutes/dump_CFG0.csv
python rta.py ../../donnees_brutes/dump_CFG0.csv
python rta.py ../../donnees_brutes/dump_CFG1.csv --charge
```
