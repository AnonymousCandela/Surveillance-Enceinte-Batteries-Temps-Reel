# Scripts d'analyse (Python 3)

| Script | Rôle |
|---|---|
| `console_rtt.py` | Ouvre la console RTT de la carte (port 9090 pour A, 9091 pour B) et enregistre tout dans un fichier texte |
| `extraire_dump.py` | Extrait un bloc `mesures dump` d'une console vers un CSV (C, B, sections critiques) |
| `stats.py` | Calcule min / moyenne / max / gigue d'un CSV de mesures |
| `rta.py` | Analyse des temps de réponse avec les C et B mesurés (`--charge` ajoute T_CHARGE) |

Exemple, depuis ce dossier :
```
python extraire_dump.py ../../donnees_brutes/console_2026-11-16.txt CFG0 ../../donnees_brutes/dump_CFG0.csv
python stats.py ../../donnees_brutes/dump_CFG0.csv
python rta.py ../../donnees_brutes/dump_CFG1.csv --charge
```
