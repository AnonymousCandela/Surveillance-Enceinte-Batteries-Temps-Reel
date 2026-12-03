# Résultats ET-03 – latence détection → protection (CFG-0)

**Exigence** : du passage de la température au-dessus de 55 °C jusqu'à la commande du ventilateur à 100 %, en ≤ 200 ms.

## Montage de mesure

| Paramètre | Valeur |
|-----------|--------|
| Stimulus | Inverseur : A1 passe de 0,80 V (30 °C) à 1,18 V (68 °C) ; 100 nF entre A1 et GND |
| Départ | Front montant voie 1 (A1) à 1,05 V = 55 °C |
| Fin | Front montant voie 2 (D6) : ventilateur à 100 % |
| Oscilloscope | Keysight DSO-X 2022A, 500 kSa/s, 20 ms/div, déclenchement Normal + Single, mesure Retard(1→2) à 50 % |
| Mesure interne | `LATENCE_US` : compteur de cycles (160 MHz, résolution 1 µs) entre la 1re lecture ≥ 55 °C et `fan_forcer_max()` |
| Conditions | `build_nominal`, CFG-0, source simulée (A1) |

## Résultats

| Essai | Retard (ms) | Essai | Retard (ms) |
|-------|-------------|-------|-------------|
| 01 | 82,128 | 11 | 58,876 |
| 02 | 98,432 | 12 | 57,768 |
| 03 | 88,836 | 13 | 80,692 |
| 04 | 74,936 | 14 | 70,472 |
| 05 | 72,956 | 15 | 95,844 |
| 06 | 88,364 | 16 | 68,572 |
| 07 | 63,148 | 17 | 54,284 |
| 08 | 92,996 | 18 | 80,568 |
| 09 | 100,16 | 19 | 98,904 |
| 10 | 68,368 | 20 | 68,672 |

Les 20 essais ont une photo de l'écran ; 16 ont aussi une trace CSV (2 000 points, pas de 0,1 ms). Les essais 07, 16, 17 et 18 n'ont que la photo.

| Statistique | Externe A1 → D6 (N = 20) | Interne m1 → commande (N = 33) |
|-------------|--------------------------|--------------------------------|
| Minimum | 54,284 ms | 50,066 ms |
| Moyenne | 78,249 ms | 50,072 ms (31 cas) ; 2 cas à 100,07 ms |
| Médiane | 77,752 ms | 50,067 ms |
| Maximum | 100,16 ms | 100,072 ms |
| Gigue crête-à-crête | 45,876 ms | 14 µs (31 cas à 2 lectures) |
| Écart-type | 14,621 ms | — |
| Dépassements de 200 ms | **0 / 20** | **0 / 33** |
| Marge minimale | 99,84 ms | — |

**Verdict : conforme** sur les 20 essais en CFG-0 (source simulée, échelon 30 → 68 °C). Restent à tester : CFG-1, CFG-2 et le capteur TMP36 réel.

## Interprétation

- **Latence interne ≈ 50,07 ms** : une période d'acquisition (confirmation à la 2e lecture) + 66 à 80 µs de traitement (ADC, T_CONTROLE, T_SECURITE).
- **Latence externe 54 à 100 ms** : on y ajoute le délai entre le basculement et la lecture suivante (0 à 50 ms selon la phase). La moyenne de 78,2 ms est proche du milieu attendu (75 ms).
- **Modèle** : latence théorique de 50 à 100,1 ms. L'essai 09 (100,16 ms) dépasse de 0,06 ms à cause de la mesure à mi-front et du condensateur de 100 nF ; il reste sous la borne du modèle avec 1 ms de traitement (101 ms).

### Pourquoi les latences du Jalon 3 valaient toutes 50 ms

Le journal du J3 mesurait l'écart entre deux réveils de T_ACQUISITION (lecture « SAUT » puis lecture de confirmation), horodatés à 1 ms près avec `k_uptime_get_32()`. Cet écart est par construction la période de la tâche (50 ms). Ce n'était donc pas la latence ET-03 : l'instant du basculement (t0) n'était pas enregistré.

### Écart trouvé par la mesure interne (corrigé, à re-mesurer)

2 confirmations sur 33 ont demandé 3 lectures (`SAUT,679` puis `SAUT,691` puis `FAUTE,1`) : la 1re lecture tombait pendant le basculement (67,9 °C puis 69,1 °C), et l'écart de 1,2 °C dépassait la tolérance de 1,0 °C. Pire cas : 150,1 ms, toujours sous 200 ms mais au-delà du modèle.

Correction : tolérance portée à 3,0 °C (`SAUT_CONFIRM_X10 = 30` dans `config.h`). Un pic isolé reste rejeté. Les 20 essais seront refaits pour vérifier qu'aucune `LATENCE_US` ne dépasse 50,1 ms.

## Fichiers bruts

- [`donnees_brutes/oscilloscope/jalon4_ET03/`](../donnees_brutes/oscilloscope/jalon4_ET03) : `et03_essaiXX.csv` (16 traces)
- [`donnees_brutes/oscilloscope/et03_latences_affichees_cfg0.csv`](../donnees_brutes/oscilloscope/et03_latences_affichees_cfg0.csv) : les 20 retards affichés
- [`donnees_brutes/photos/`](../donnees_brutes/photos) : `photo_oscillo_ET03_essai01…20.jpg`
- [`donnees_brutes/console_ET03_cfg0.txt`](../donnees_brutes/console_ET03_cfg0.txt) : 33 lignes `LATENCE_US`
- Figures : [`rapport/figures/jalon4/`](../rapport/figures/jalon4) (`trace_essai09.png`, `distribution_latences.png`, `chronogramme_et03_j4.png`)
