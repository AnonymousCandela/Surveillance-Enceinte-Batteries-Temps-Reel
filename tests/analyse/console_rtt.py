#!/usr/bin/env python3
"""
console_rtt.py - Console interactive de l'UNO Q par RTT (port TCP 9090), avec enregistrement.

 - Affiche tout ce que le programme envoie (journal "J,...", reponses du shell, mesures).
 - Enregistre TOUT dans un fichier (preuve pour le Jalon 3).
 - Ce que vous tapez (ex. "etat", "mesures dump") est envoye au shell de la carte.

Prerequis (Guide commun Zephyr natif) : GDB connecte, "monitor rtt server start 9090 0" fait,
et sur le poste : adb forward tcp:9090 tcp:9090
Utilisation (Terminal C, depuis la racine du projet) :
    python .\\tests\\analyse\\console_rtt.py .\\donnees_brutes\\console_2026-11-16.txt
Quitter : taper "quitter" (ou Ctrl+C).
"""
import datetime
import socket
import sys
import threading

HOTE, PORT = "127.0.0.1", 9090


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
            print(ligne)
            fichier.write(ligne + "\n")
            fichier.flush()


def main():
    if len(sys.argv) != 2:
        raise SystemExit("Usage : python console_rtt.py <fichier_console.txt>")
    with open(sys.argv[1], "a", encoding="utf-8") as f:
        f.write(f"# Console RTT ouverte le {datetime.datetime.now().isoformat(timespec='seconds')}\n")
        s = socket.create_connection((HOTE, PORT), timeout=10)
        s.settimeout(None)
        threading.Thread(target=lecteur, args=(s, f), daemon=True).start()
        print(f"Connecte a {HOTE}:{PORT}. Enregistrement dans {sys.argv[1]}. Tapez 'quitter' pour sortir.")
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
