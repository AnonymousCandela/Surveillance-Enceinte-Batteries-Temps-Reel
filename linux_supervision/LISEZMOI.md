# Supervision Linux (QRB2210) – non critique

`supervision.py` tourne sur le Linux de la carte A. Il :
- lit la ligne d'état envoyée par le STM32 une fois par seconde (mode, température, ventilateur, porte, CAN, échéances, fautes) ;
- l'affiche et l'enregistre dans un fichier CSV ;
- envoie « PING » toutes les 500 ms. Sans message pendant 2 s, la carte note `LINUX,0`, sans changer de mode.

Linux n'envoie **aucune commande** à la carte : la protection n'en dépend pas (EF-08, ES-03).

La carte doit avoir été compilée avec `linux.conf` (version `build_demo`).

## Lancement

PowerShell, à la racine du dépôt :
```
$A = (Get-Content .\cartes.txt)[0]
adb -s $A push .\linux_supervision\supervision.py /tmp/supervision.py
adb -s $A shell
```
Dans la carte :
```
sudo systemctl stop arduino-router        # libère /dev/ttyHS1
python3 /tmp/supervision.py --port /dev/ttyHS1 --sortie /tmp/journal_supervision.csv
```
Arrêt : Ctrl+C (la console A affiche `LINUX,0` après 2 s). Relance : même commande (`LINUX,1`).

## Récupérer le journal

`/tmp` est vidé au redémarrage de la carte. Avant de la débrancher, dans PowerShell :
```
adb -s $A pull /tmp/journal_supervision.csv .\donnees_brutes\journal_supervision_<date>.csv
```

## Preuves dans le dépôt

Le côté Linux n'est pas critique. Ses effets se voient dans le journal de la carte A : `LINUX,0` après 2 s sans message et `LINUX,1` à la relance, sans changement de mode (`../donnees_brutes/console_A_DEMO_2026-12-07.txt`).
