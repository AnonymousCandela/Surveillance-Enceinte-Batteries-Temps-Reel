#!/usr/bin/env python3
"""
stats.py - Statistiques demandees par le cahier (section 8.2) sur un fichier de mesures :
min, moyenne, max, gigue crete-a-crete, nombre d'echantillons.

Deux formats acceptes :
 1) sortie de "mesures dump" (type,tache,config,i,cycles,ns)  -> stats par (type, tache)
 2) un CSV a une colonne de valeurs (ex. largeurs mesurees a l'oscilloscope, en ms ou en s)
    -> python3 stats.py fichier.csv --colonne 1 --unite ms

Exemples :
    python3 stats.py ../../donnees_brutes/C_B_CFG0.csv
    python3 stats.py ../../donnees_brutes/S3_sans_heritage.csv --filtre B,T_CONTROLE
    python3 stats.py ../../donnees_brutes/oscilloscope/S3_largeurs.csv --colonne 0 --unite ms
"""
import argparse
import csv
import statistics


def resume(nom, v, unite):
    if not v:
        return
    print(f"| {nom} | {len(v)} | {min(v):.4f} | {statistics.mean(v):.4f} | {max(v):.4f} | "
          f"{max(v) - min(v):.4f} | {unite} |")


def main():
    p = argparse.ArgumentParser()
    p.add_argument("csv")
    p.add_argument("--filtre", help="ex. B,T_CONTROLE")
    p.add_argument("--colonne", type=int, help="CSV simple : numero de colonne (0 = premiere)")
    p.add_argument("--unite", default="ms")
    a = p.parse_args()

    print("| Mesure | N | min | moyenne | max | gigue crete-a-crete | unite |")
    print("| --- | --- | --- | --- | --- | --- | --- |")
    with open(a.csv, newline="", encoding="utf-8", errors="ignore") as f:
        lignes = list(csv.reader(f))

    if a.colonne is not None:
        v = []
        for l in lignes:
            try:
                v.append(float(l[a.colonne]))
            except (ValueError, IndexError):
                pass
        resume(a.csv, v, a.unite)
        return

    groupes = {}
    for l in lignes:
        if len(l) == 6 and l[0] in ("C", "B", "CS"):
            try:
                groupes.setdefault(f"{l[0]},{l[1]},{l[2]}", []).append(int(l[5]) / 1e6)
            except ValueError:
                pass
    for nom, v in sorted(groupes.items()):
        if a.filtre and not nom.startswith(a.filtre):
            continue
        resume(nom, v, "ms")


if __name__ == "__main__":
    main()
