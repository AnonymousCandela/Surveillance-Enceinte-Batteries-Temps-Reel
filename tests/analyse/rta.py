#!/usr/bin/env python3
"""
rta.py - Refait l'analyse des temps de reponse (RTA) avec les C et B MESURES sur la carte.
Correction 2 du prof : "Mesurer C/B puis refaire la RTA avec les memes hypotheses de test."

Hypotheses (identiques au Jalon 2) : un coeur, ordonnancement preemptif a priorite fixe,
instant critique, Tmin garanti pour les taches sporadiques, un seul mutex a heritage.

Utilisation :
    python3 rta.py ../../donnees_brutes/C_B_CFG0.csv
    python3 rta.py ../../donnees_brutes/C_B_CFG1.csv --charge
    python3 rta.py ../../donnees_brutes/C_B_CFG0.csv --marge 20      # + 20 % sur chaque C
    python3 rta.py --jalon2                                          # valeurs estimees du Jalon 2

Le fichier CSV est la sortie de la commande shell "mesures dump" (copiee depuis la console).
Les lignes qui ne sont pas des mesures (invite du shell, journal "J,...") sont ignorees.
"""
import argparse
import csv
import math
import sys

# Modele de taches du Jalon 2 : nom, T (ms), D (ms), priorite, B estime (ms), C estime (ms)
TACHES = [
    ("T_SECURITE",    10,   10,   1, 0.0, 0.5),
    ("T_WATCHDOG",    100,  100,  2, 0.0, 0.2),
    ("T_ACQUISITION", 50,   20,   3, 0.0, 1.0),
    ("T_CONTROLE",    50,   30,   4, 0.1, 0.8),
    ("T_CAN_RX",      20,   20,   5, 0.1, 0.4),
    ("T_CAN_TX",      100,  100,  6, 0.1, 0.6),
    ("T_CHARGE",      50,   50,   7, 0.1, 25.0),   # CFG-1 seulement
    ("T_SUPERVISION", 1000, 1000, 8, 0.0, 2.0),
    ("T_JOURNAL",     100,  500,  9, 0.0, 1.0),
]


def lire_csv(chemin):
    """Retourne {('C'|'B'|'CS', tache): [ns, ...]} et le nom de configuration."""
    valeurs, config = {}, "?"
    with open(chemin, newline="", encoding="utf-8", errors="ignore") as f:
        for ligne in csv.reader(f):
            if len(ligne) != 6 or ligne[0] not in ("C", "B", "CS"):
                continue
            try:
                ns = int(ligne[5])
            except ValueError:
                continue
            valeurs.setdefault((ligne[0], ligne[1]), []).append(ns)
            config = ligne[2]
    return valeurs, config


def rta(taches):
    """taches : liste triee par priorite de (nom, C, T, D, B). Retourne [(nom, R, D, ok)]."""
    res = []
    for i, (nom, c, t, d, b) in enumerate(taches):
        r = c + b
        for _ in range(1000):
            rn = c + b + sum(math.ceil(r / tj) * cj for (_, cj, tj, _, _) in taches[:i])
            if abs(rn - r) < 1e-9 or rn > d:
                break
            r = rn
        res.append((nom, rn, d, rn <= d))
    return res


def main():
    p = argparse.ArgumentParser()
    p.add_argument("csv", nargs="?", help="sortie de 'mesures dump'")
    p.add_argument("--charge", action="store_true", help="inclure T_CHARGE (CFG-1)")
    p.add_argument("--marge", type=float, default=0.0, help="marge en %% ajoutee aux C mesures")
    p.add_argument("--jalon2", action="store_true", help="utiliser les C/B estimes du Jalon 2")
    a = p.parse_args()

    mesures, config = ({}, "JALON2") if a.jalon2 or not a.csv else lire_csv(a.csv)
    lignes, modele = [], []
    for nom, t, d, prio, b_est, c_est in TACHES:
        if nom == "T_CHARGE" and not (a.charge or config.startswith("CFG1")):
            continue
        c_mes = max(mesures.get(("C", nom), [0])) / 1e6 if mesures else 0.0
        b_mes = max(mesures.get(("B", nom), [0])) / 1e6 if mesures else 0.0
        if mesures and c_mes == 0.0:
            print(f"ATTENTION : aucune mesure de C pour {nom}, valeur du Jalon 2 utilisee", file=sys.stderr)
        c = (c_mes if c_mes > 0 else c_est) * (1 + a.marge / 100.0)
        # B : on garde la plus grande valeur entre la mesure et la plus longue section critique
        cs = max(mesures.get(("CS", "T_SUPERVISION"), [0]) + mesures.get(("CS", "T_CONTROLE"), [0])) / 1e6 if mesures else 0.0
        b = b_est if not mesures else (max(b_mes, cs) if b_est > 0 else 0.0)
        modele.append((nom, c, t, d, b))
        lignes.append((nom, c_est, c_mes, b, t, d))

    resultats = rta(modele)
    print(f"Configuration : {config}   marge sur C : {a.marge:.0f} %")
    print("| Tache | C estime J2 (ms) | C max mesure (ms) | B retenu (ms) | R (ms) | D (ms) | Marge D-R (ms) | Verdict |")
    print("| --- | --- | --- | --- | --- | --- | --- | --- |")
    for (nom, c_est, c_mes, b, t, d), (_, r, _, ok) in zip(lignes, resultats):
        cm = f"{c_mes:.3f}" if c_mes > 0 else "-"
        print(f"| {nom} | {c_est:.1f} | {cm} | {b:.3f} | {r:.3f} | {d} | {d - r:.3f} | {'OK' if ok else 'ECHEC'} |")
    u = sum(c / t for (_, c, t, _, _) in modele)
    print(f"\nU = {u:.3f} ({u * 100:.1f} %)")
    print("Rappel : un maximum observe n'est pas un WCET garanti (cahier, section 8.2).")


if __name__ == "__main__":
    main()
