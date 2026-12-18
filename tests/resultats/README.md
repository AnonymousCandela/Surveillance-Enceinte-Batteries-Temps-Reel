# Résultats

| Fichier | Contenu |
|---|---|
| `stats_CFG0.md`, `stats_CFG1.md` | Min / moyenne / max des temps C et B de chaque tâche (sortie de `stats.py` sur `donnees_brutes/dump_CFG*.csv`) |
| `rta_CFG0.md`, `rta_CFG1.md` | Analyse des temps de réponse R ≤ D (sortie de `rta.py`) |

## ET-01 / ET-04
| Config. | N | Min. (ms) | Moy. (ms) | Max. (ms) | Gigue c-à-c (ms) | Écart à 50 ms | Échéances manquées |
|---|---|---|---|---|---|---|---|
| CFG-0 | 343 | 50,000 | 50,032 | 50,064 | 0,064 | +0,032 ms | 0 (0 %) |
| CFG-1 | ≥ 4 800 | 50,004 | 50,029* | 50,053 | 0,049 | +0,029 ms | 0 sur ≈ 76 400 (0 %) |
| CFG-2 | ≥ 3 900 | 49,992 | 50,027* | 50,062 | 0,070 | +0,027 ms | 0 (0 %) |

## ET-03 (20 essais par configuration)
| Config. | Sortie | N | Min. (ms) | Moy. (ms) | Max. (ms) | Gigue c-à-c (ms) | Marge sous 200 ms | Dépassements |
|---|---|---|---|---|---|---|---|---|
| CFG-0 | D6 | 20 | 58,2 | 87,6 | 129,3 | 71,1 | 70,7 ms | 0 (0 %) |
| CFG-1 | D11 | 20 | 52,1 | 74,2 | 124,6 | 72,5 | 75,4 ms | 0 (0 %) |
| CFG-2 | D11 | 20 | 57,2 | 79,9 | 101,2 | 44,0 | 98,8 ms | 0 (0 %) |

Fichiers par essai (CSV + capture d'écran de l'oscilloscope) : `donnees_brutes/et03_cfg0`, `et03_cfg1`, `et03_cfg2`, chacun avec son `resume_*.csv`.
