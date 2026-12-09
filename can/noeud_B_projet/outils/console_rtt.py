#!/usr/bin/env python3
"""
console_rtt.py - Console RTT d'une UNO Q, avec enregistrement (version a deux cartes : carte projet + noeud B).
Noeud A : port 9090 ; noeud B : port 9091.

 - Affiche tout ce que le programme imprime (mesures, bilans).
 - Enregistre TOUT dans un fichier : c'est la donnee brute de l'essai.
 - Ce que vous tapez est envoye a la carte (le noeud B a un shell).

Prerequis : GDB connecte avec charger_A.gdb ou charger_B.gdb, et sur le poste :
    adb -s $SERIAL_A forward tcp:9090 tcp:9090
    adb -s $SERIAL_B forward tcp:9091 tcp:9090
Utilisation :
    python console_rtt.py 9090 console_A.txt     (carte projet)
    python console_rtt.py 9091 console_B.txt     (noeud B)
Quitter : taper "quitter" (ou Ctrl+C).
"""
import datetime
import socket
import sys
import threading

HOTE = "127.0.0.1"

# Explications ajoutees a l'affichage (le fichier garde la ligne brute).
CAUSES = {1: "temperature critique", 2: "arret manuel (bouton)", 3: "watchdog"}
COMMANDES = {1: "forcer le ventilateur a {v} %", 3: "maintenance : {e}"}


def expliquer(ligne):
    if ligne.startswith("ALARME 0x080"):
        try:
            c = int(ligne.split("cause=")[1].split()[0])
        except (IndexError, ValueError):
            return ""
        return "alarme recue : " + CAUSES.get(c, f"cause {c}")
    if ligne.startswith("0x100 envoyee"):
        try:
            champs = dict(x.split("=") for x in ligne.split(":")[1].split())
            t, v = int(champs["type"]), int(champs["valeur"])
        except (IndexError, KeyError, ValueError):
            return ""
        if t == 1:
            return COMMANDES[1].format(v=v)
        if t == 3:
            return COMMANDES[3].format(e="entrer" if v else "sortir")
        return f"type {t} inconnu (doit etre rejete)"
    if ligne.startswith("Recues"):
        return "bilan des trames recues de A"
    return ""


def lecteur(s, fichier):
    tampon = ""
    while True:
        try:
            data = s.recv(4096)
        except OSError:
            break
        if not data:
            print("\n[connexion RTT fermee]")
            break
        texte = data.decode("utf-8", errors="replace")
        tampon += texte
        while "\n" in tampon:
            ligne, tampon = tampon.split("\n", 1)
            ligne = ligne.rstrip("\r")
            explication = expliquer(ligne)
            print(f"{ligne}   <- {explication}" if explication else ligne)
            fichier.write(ligne + "\n")
            fichier.flush()


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Usage : python console_rtt.py <port 9090|9091> <fichier_console.txt>")
    PORT = int(sys.argv[1])
    with open(sys.argv[2], "a", encoding="utf-8") as f:
        f.write(f"# Console RTT ouverte le {datetime.datetime.now().isoformat(timespec='seconds')}\n")
        s = socket.create_connection((HOTE, PORT), timeout=10)
        s.settimeout(None)
        threading.Thread(target=lecteur, args=(s, f), daemon=True).start()
        print(f"Connecte a {HOTE}:{PORT}. Enregistrement dans {sys.argv[2]}. Tapez 'quitter' pour sortir.")
        try:
            while True:
                cmd = input()
                if cmd.strip() == "quitter":
                    break
                f.write(f"> {cmd}\n")
                s.sendall((cmd + "\r").encode())
        except (KeyboardInterrupt, EOFError):
            pass
        s.close()


if __name__ == "__main__":
    main()
