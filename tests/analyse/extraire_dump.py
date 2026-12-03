#!/usr/bin/env python3
"""
extraire_dump.py - Extrait d'une console enregistree le DERNIER bloc "mesures dump" d'une configuration
et l'ecrit dans un CSV propre (pour rta.py et stats.py).

Exemples (depuis tests/analyse) :
    python extraire_dump.py ..\\..\\donnees_brutes\\console_2026-11-16.txt CFG0 ..\\..\\donnees_brutes\\C_B_CFG0.csv
    python extraire_dump.py ..\\..\\donnees_brutes\\console_2026-11-16.txt CFG1 ..\\..\\donnees_brutes\\C_B_CFG1.csv
    python extraire_dump.py ..\\..\\donnees_brutes\\console_2026-11-16.txt S3_SANS_HERITAGE ..\\..\\donnees_brutes\\S3_sans_heritage.csv
    python extraire_dump.py ..\\..\\donnees_brutes\\console_2026-11-16.txt S3_AVEC_HERITAGE ..\\..\\donnees_brutes\\S3_avec_heritage.csv
"""
import sys

ENTETE = "type,tache,config,i,cycles,ns"


def main():
    if len(sys.argv) != 4:
        raise SystemExit("Usage : python extraire_dump.py <console.txt> <CFG0|CFG1|S3_SANS_HERITAGE|S3_AVEC_HERITAGE> <sortie.csv>")
    console, config, sortie = sys.argv[1:]
    blocs, courant = [], None
    with open(console, encoding="utf-8", errors="ignore") as f:
        for ligne in f:
            ligne = ligne.strip()
            if ligne.endswith(ENTETE):
                courant = []
            elif ligne.endswith("FIN") and courant is not None:
                blocs.append(courant)
                courant = None
            elif courant is not None:
                champs = ligne.split(",")
                if len(champs) == 6 and champs[0] in ("C", "B", "CS") and champs[2] == config:
                    courant.append(ligne)
    blocs = [b for b in blocs if b]
    if not blocs:
        raise SystemExit(f"Aucun bloc 'mesures dump' complet pour {config} dans {console}")
    with open(sortie, "w", encoding="utf-8", newline="\n") as f:
        f.write(ENTETE + "\n")
        f.write("\n".join(blocs[-1]) + "\n")
    print(f"{len(blocs[-1])} mesures ecrites dans {sortie} (dernier bloc {config})")


if __name__ == "__main__":
    main()
