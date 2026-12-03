#!/usr/bin/env python3
"""
supervision.py - Cote Linux (QRB2210) de l'UNO Q. Domaine NON critique.
 - Lit les lignes d'etat "S,..." envoyees par le MCU (1 par seconde) et les enregistre en CSV horodate.
 - Envoie "PING" toutes les 500 ms : c'est le message de vie que le MCU surveille (LINUX_ABSENT apres 2 s).
 - Ne prend AUCUNE decision de securite.

Prerequis : version Zephyr compilee avec linux.conf (CONFIG_APP_LIEN_LINUX=y).
Port interne Linux <-> STM32 : /dev/ttyHS1 (cote STM32 : lpuart1), 115200 bauds.
N'utilise que la bibliotheque standard de Python (pas besoin d'installer pyserial).
Le service arduino-router utilise normalement ce port : l'arreter avant
    sudo systemctl stop arduino-router

Utilisation (sur la carte, via adb shell) :
    python3 supervision.py --port /dev/ttyHS1 --sortie journal_supervision.csv
Arret : Ctrl+C (le MCU passe en LINUX_ABSENT apres 2 s, la protection continue).
"""
import argparse
import csv
import datetime
import os
import termios
import time

ENTETE = ["horodatage_linux", "t_mcu_ms", "mode", "temp_x10", "qualite", "source",
          "ventilateur_pct", "porte", "can_ok", "echeances_manquees", "fautes"]


def ouvrir_port(nom):
    """Ouvre le port serie en mode brut, 115200 bauds, 8N1, sans controle de flux."""
    fd = os.open(nom, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    att = termios.tcgetattr(fd)
    att[0] = 0                                                   # entrees : rien de special
    att[1] = 0                                                   # sorties : brut
    att[2] = termios.CS8 | termios.CREAD | termios.CLOCAL        # 8 bits, reception active
    att[3] = 0                                                   # pas d'echo, pas de mode ligne
    att[4] = att[5] = termios.B115200                            # vitesse entree / sortie
    termios.tcsetattr(fd, termios.TCSANOW, att)
    termios.tcflush(fd, termios.TCIOFLUSH)
    return fd


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--port", default="/dev/ttyHS1")
    p.add_argument("--sortie", default="journal_supervision.csv")
    a = p.parse_args()

    fd = ouvrir_port(a.port)
    with open(a.sortie, "a", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        if f.tell() == 0:
            w.writerow(ENTETE)
        dernier_ping = 0.0
        tampon = b""
        print(f"Supervision active sur {a.port}, journal : {a.sortie} (Ctrl+C pour arreter)")
        try:
            while True:
                maintenant = time.monotonic()
                if maintenant - dernier_ping >= 0.5:          # message de vie vers le MCU
                    os.write(fd, b"PING\n")
                    dernier_ping = maintenant
                try:
                    tampon += os.read(fd, 256)
                except BlockingIOError:
                    pass                                      # rien de recu pour l'instant
                while b"\n" in tampon:
                    ligne, tampon = tampon.split(b"\n", 1)
                    champs = ligne.decode(errors="ignore").strip().split(",")
                    if len(champs) == 11 and champs[0] == "S":
                        horo = datetime.datetime.now().isoformat(timespec="milliseconds")
                        w.writerow([horo] + champs[1:])
                        f.flush()
                        t = int(champs[3]) / 10
                        print(f"{horo}  mode={champs[2]:<14} T={t:5.1f} C  ventil={champs[6]:>3} %  "
                              f"porte={'ouverte' if champs[7] == '1' else 'fermee'}  "
                              f"CAN={'OK' if champs[8] == '1' else 'PERDU'}")
                time.sleep(0.02)
        except KeyboardInterrupt:
            print("\nSupervision arretee : le MCU doit journaliser LINUX_ABSENT dans 2 s.")
        finally:
            os.close(fd)


if __name__ == "__main__":
    main()
