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

# Traduction des lignes du journal "J,<ms>,<evenement>,<valeur>" en texte clair.
# Seul l'affichage est traduit : le fichier garde la ligne brute.
MODES = ["INIT", "AUTOTEST", "NOMINAL", "AVERTISSEMENT", "DEGRADE", "ETAT SUR", "MAINTENANCE"]
FAUTES = {1: "temperature critique", 2: "arret manuel (bouton)", 3: "watchdog",
          4: "ventilateur inefficace (tachymetre)", 5: "capteur hors plage",
          6: "CAN perdu", 7: "periodes manquees", 8: "Linux absent"}
TACHES = ["T_ACQUISITION", "T_CONTROLE", "T_CAN_TX", "T_SUPERVISION"]
REJETS = {1: "longueur incorrecte", 2: "type inconnu", 3: "valeur hors plage",
          4: "interdite dans ce mode", 5: "commande perimee", 6: "sequence incoherente"}
ETATS_CAN = {0: "error-active", 1: "error-warning", 2: "error-passive", 3: "bus-off",
             100: "CAN PERDU", 101: "CAN retrouve"}


def mode(n):
    return MODES[n] if 0 <= n < len(MODES) else str(n)


def traduire(ligne):
    p = ligne.split(",")
    if len(p) != 4 or p[0] != "J":
        return ""
    evt = p[2]
    try:
        v = int(p[3])
    except ValueError:
        return ""
    if evt == "MODE":
        return f"{mode(v >> 8)} -> {mode(v & 0xFF)}"
    if evt == "FAUTE":
        if v >= 300:
            return f"tache {TACHES[v - 300] if v - 300 < len(TACHES) else v} sans signe de vie"
        if v >= 100:
            return "verrou non obtenu a temps"
        return FAUTES.get(v, "")
    if evt == "LATENCE_US":
        return f"reaction a la surchauffe en {v / 1000:.2f} ms"
    if evt == "SAUT":
        return f"lecture {v / 10:.1f} C mise de cote (saut > 5 C)"
    if evt == "CAN_ETAT":
        return ETATS_CAN.get(v, "")
    if evt == "COMMANDE_OK":
        return f"commande acceptee : type {v >> 8}, valeur {v & 0xFF}"
    if evt == "COMMANDE_REJETEE":
        if v >= 200:
            return f"commande type {v - 200} refusee dans ce mode"
        return REJETS.get(v, "")
    if evt == "PORTE":
        return "porte ouverte" if v else "porte fermee"
    if evt == "REARMEMENT":
        return "rearmement demande"
    if evt == "BOUTON_ARME":
        return "bouton relache" if v else "bouton appuye"
    if evt == "LINUX":
        return "Linux present" if v else "LINUX ABSENT"
    if evt == "CAUSE_RESET":
        return "redemarrage par WATCHDOG" if v & 0x10 else "redemarrage normal"
    if evt == "ECHEANCE_MANQUEE":
        return "ECHEANCE MANQUEE"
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
            texte_clair = traduire(ligne)
            print(f"{ligne:<28}  <- {texte_clair}" if texte_clair else ligne)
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
