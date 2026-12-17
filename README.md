# Surveillance temps réel d’une enceinte de batteries

Système distribué temps réel qui surveille une enceinte de batteries (ou armoire électronique) et la met en sécurité en cas d’anomalie : STM32U585 sous Zephyr pour la protection, QRB2210 sous Linux pour la supervision.

*Projet intégrateur – GEN1483 Systèmes en temps réel, UQO – Automne 2026*

## English summary

Distributed real-time system that monitors a battery enclosure or electronics cabinet (internal temperature, door opening) and puts it in a safe state when something goes wrong. An STM32U585 running Zephyr handles 50 ms acquisition, decisions, fan control, watchdog and CAN, and keeps protecting even if the Linux side (QRB2210: supervision, logging, interface) or the CAN bus fails. The final bench uses two Arduino UNO Q boards linked over CAN.

Overheat → protection: 52 to 129 ms measured on an oscilloscope against a 200 ms requirement, 0 overruns in 60 trials.
Timing: 50.03 ms average period with jitter ≤ 0.07 ms and no missed deadlines, even under 50 % CPU load.
Priority inversion: blocking reduced from 15.96 ms to 0.019 ms with a priority-inheritance mutex.
Formal verification: 15 safety/liveness queries on UPPAAL timed automata, checked against measurements.

Team project (2 students), Real-Time Systems (GEN1483), Université du Québec en Outaouais, Fall 2026.

## Équipe

| Membre | Contributions principales |
|--------|---------------------------|
| **Léa Durrice Tahoc Wokam** ([@AnonymousCandela](https://github.com/AnonymousCandela)) | Domaine temps réel STM32U585 / Zephyr, modèle de tâches et ordonnançabilité, IPC, stratégie de mesure ET-03, automate temporisé et requêtes, plan d’essais, traçabilité |
| **Armel Tigue Fopa** | Architecture MCU–Linux et broches, plan CAN, supervision Linux, correction du réarmement, interface de commande du ventilateur, scénarios de faute, procédure de démonstration |


## Résultats

| Ce qui est vérifié | Résultat | Conditions |
|--------------------|----------|------------|
| **ET-03** : surchauffe → protection en ≤ 200 ms | **CFG-0 : 58,2 à 129,3 ms** (moy. 87,6) · **CFG-1 : 52,1 à 124,6 ms** (moy. 74,2) · **CFG-2 : 57,2 à 101,2 ms** (moy. 79,9) — **0 / 60 dépassement** | Oscilloscope, 20 essais par configuration (déc. 2026) |
| **ET-01** : période d’acquisition 50 ± 0,5 ms, gigue ≤ 2 ms | Moyenne **50,03 ms**, gigue **≤ 0,07 ms**, 0 échéance manquée | CFG-0 (343 périodes), CFG-1 (≥ 4 800), CFG-2 (≥ 3 900) |
| ET-03, première campagne (Jalon 4) | 54,3 à 100,2 ms, 0 / 20 dépassement | CFG-0, ventilateur D6 |
| CAN réel à deux nœuds | Alarmes 0x080 reçues par le nœud B, commandes 0x100 acceptées (`COMMANDE_OK`) ou rejetées, perte et retour du CAN journalisés | Consoles du 3 au 6 déc. (`donnees_brutes/`, `can/noeud_B_projet/`) |
| Réarmement sûr (ES-09) | **17 réarmements, 0 arrêt parasite** | Bouton KY-004 (Jalon 4) |
| Inversion de priorité (S3) | Blocage **15,96 ms → 0,019 ms** avec `k_mutex` (héritage) | 5 conflits par version |
| Ordonnançabilité | 0 échéance manquée, y compris sous 50 % de charge CPU | RTA mesurée + ET-01 |
| Automates temporisés (UPPAAL) | 15 requêtes de sûreté / vivacité, confrontées aux mesures | `et03_latence.xml`, `rearmement.xml` |

Résumé chiffré : [`donnees_brutes/resultats_cahier.csv`](donnees_brutes/resultats_cahier.csv) · détails : [`tests/resultats_et03.md`](tests/resultats_et03.md) · bilan par exigence : [`modeles/tracabilite.md`](modeles/tracabilite.md)

**Reste à faire** : rapport final.

## Montage final

| Vue d’ensemble du banc | Mesure ET-03 à l’oscilloscope | Tension du capteur au multimètre |
|:---:|:---:|:---:|
| ![Montage final vu de dessus](donnees_brutes/photos/montage_final_vue_dessus.jpg) | ![Oscilloscope : retard surchauffe → protection de 83,3 ms](donnees_brutes/photos/montage_final_oscillo_ET03_83ms.jpg) | ![Multimètre : 0,7997 V sur A1](donnees_brutes/photos/montage_final_multimetre_A1_0V7997.jpg) |
| Les deux UNO Q reliés par le bus CAN (câble violet), DEL d’état, ventilateur et enceinte imprimée en 3D | Retard mesuré de **83,3 ms** entre la surchauffe et la protection (exigence ≤ 200 ms) | **0,7997 V** sur l’entrée A1, soit environ 30 °C |

| Banc complet, enceinte fermée | Enceinte ouverte, vue de dessus | Intérieur de l’enceinte | Ventilateur monté sur l’enceinte |
|:---:|:---:|:---:|:---:|
| ![Banc complet, enceinte fermée](donnees_brutes/photos/montage_final_vue_ensemble.jpg) | ![Enceinte ouverte, vue de dessus](donnees_brutes/photos/montage_final_enceinte_ouverte.jpg) | ![Intérieur de l’enceinte imprimée en 3D](donnees_brutes/photos/montage_final_interieur_enceinte.jpg) | ![Ventilateur fixé sur la paroi de l’enceinte](donnees_brutes/photos/montage_final_ventilateur.jpg) |

## Variante 1 – Enceinte de stockage de batteries / armoire électronique industrielle

Petite armoire contenant des équipements électroniques ou des batteries **simulées**. Le système surveille la température interne et l’ouverture de la porte, détecte une dérive anormale et maintient une protection locale même si la supervision Linux ou le réseau CAN tombe.

**Chaîne fonctionnelle** : grandeur physique → acquisition (50 ms) → validation / filtrage → décision → ventilation / alarme → surveillance de santé → CAN / journalisation

| Domaine | Rôle |
|---------|------|
| STM32U585 (Zephyr) | Acquisition, décision, sécurité, commande du ventilateur, watchdog, CAN |
| QRB2210 (Linux) | Historique, interface, statistiques, configuration non critique |

> La fonction de sécurité ne dépend jamais de Linux.

### Architecture

```mermaid
flowchart LR
    subgraph NA["Nœud A · Arduino UNO Q"]
        subgraph MCU["STM32U585 · Zephyr : chaîne de sécurité"]
            ACQ["Acquisition 50 ms<br/>température · porte"] --> VAL["Validation<br/>filtrage"] --> DEC["Décision<br/>machine à états"] --> ACT["Ventilateur PWM · DEL<br/>isolement · alarme"]
            WD["Watchdog"] -.-> DEC
        end
        LNX["QRB2210 · Linux<br/>journal · interface · statistiques"]
        MCU <-.->|"lien non bloquant, sans rôle de sécurité"| LNX
    end
    BTN["Bouton arrêt / réarmement"] --> DEC
    MCU <-->|"CAN : alarmes 0x080 · commandes 0x100"| NB["Nœud B · Arduino UNO Q<br/>supervision"]
```

### Machine à états

```mermaid
stateDiagram-v2
    state "ÉTAT SÛR" as ETAT_SUR
    state "DÉGRADÉ" as DEGRADE
    [*] --> INITIALISATION
    INITIALISATION --> AUTOTEST
    AUTOTEST --> NOMINAL : 2 s, ventilateur 100 %
    NOMINAL --> AVERTISSEMENT : T ≥ 40 °C, pente ou porte ouverte > 30 s
    AVERTISSEMENT --> NOMINAL : T < 37 °C pendant 5 s
    NOMINAL --> DEGRADE : faute gérable
    AVERTISSEMENT --> DEGRADE : faute capteur
    DEGRADE --> NOMINAL : 5 s sans faute
    NOMINAL --> ETAT_SUR : faute critique ou arrêt manuel
    AVERTISSEMENT --> ETAT_SUR : T ≥ 55 °C confirmée ou arrêt manuel
    DEGRADE --> ETAT_SUR : faute critique ou arrêt manuel
    ETAT_SUR --> AUTOTEST : réarmement local seulement
    NOMINAL --> MAINTENANCE : commande CAN validée
    MAINTENANCE --> NOMINAL : commande CAN validée
```

**Modes** : AUTOTEST → NOMINAL (ventilateur 0 %) → AVERTISSEMENT à 40 °C (50 %) → ÉTAT SÛR à 55 °C confirmé (100 % + isolement, réarmement local seulement). Une faute capteur, CAN ou de période mène au mode DÉGRADÉ (100 %). Voir [`modeles/machine_etats.md`](modeles/machine_etats.md).

## Documentation

| Document | Contenu |
|----------|---------|
| [`modeles/exigences.md`](modeles/exigences.md) | Exigences EF / ET / ES, seuils, simulé vs mesuré |
| [`modeles/architecture.md`](modeles/architecture.md) | Partition MCU–Linux, broches, commande du ventilateur (KSP2222A), versions |
| [`modeles/modele_taches.md`](modeles/modele_taches.md) | 8 tâches Zephyr, RTA, IPC, inversion de priorité |
| [`modeles/machine_etats.md`](modeles/machine_etats.md) | Modes, priorité des gardes, réarmement, automates temporisés et requêtes |
| [`modeles/tracabilite.md`](modeles/tracabilite.md) | Exigence → modèle → code → essai → preuve |
| [`modeles/risques_et_conception.md`](modeles/risques_et_conception.md) | Registre des risques, comparaison hystérésis vs pente |
| [`can/plan_can.md`](can/plan_can.md) | Identifiants, contenu des trames, codes de mode et de rejet, vérification du bus |
| [`can/configuration_finale.md`](can/configuration_finale.md) | Câblage CAN Pal, terminaisons, second nœud |
| [`can/noeud_B_projet/`](can/noeud_B_projet) | Programme Zephyr du second nœud (message de vie, commandes, réception) |
| [`modeles/jalon4/`](modeles/jalon4) | Automates temporisés UPPAAL (`.xml`) et requêtes (`.q`) |
| [`donnees_brutes/`](donnees_brutes) | Consoles RTT, dumps CSV, traces et photos d’oscilloscope |
| [`presentation/`](presentation) | Présentation du 8 décembre et procédure du banc de démonstration |
| [`rapport/`](rapport) | Rapport (version actuelle, en cours), jalons remis, figures |
| [`tests/plan_essais.md`](tests/plan_essais.md) | Scénarios S1 à S6, critères, fautes injectées, démonstration |
| [`tests/resultats_et03.md`](tests/resultats_et03.md) | Mesures de latence ET-03 |

## 1. Matériel

| Élément | Modèle | Broche(s) UNO Q |
|---|---|---|
| Carte | Arduino UNO Q (STM32U585 + QRB2210) | — |
| Capteur de température | TMP36 (+ 100 kΩ vers la masse) | A0 |
| Source simulée / stimulus | Potentiomètre 10 kΩ ou interrupteur DPDT + diviseurs | A1 |
| Contact de porte | Interrupteur à lame ou micro-interrupteur vers la masse | D2 |
| Bouton d'arrêt / réarmement | Bouton-poussoir vers la masse | D3 |
| Ventilateur | Delta ASB0305HA 5 V 0,2 A (3 fils), transistor NPN KSP2222A (base 470 Ω, tirage 2,2 kΩ côté D6 vers 3,3 V), diode 1N5818 | D6 (PWM 50 Hz), D7 (fil de vitesse, tirage 10 kΩ vers 3,3 V) |
| DEL | Verte, jaune, rouge, bleue (isolement) + 330 Ω | D8, D9, D10, D11 |
| Marqueurs de mesure | Sondes d'oscilloscope | D12, D13, A2, A3 |
| Console | Câble USB-C (RTT) | aucune broche |
| Matériel CAN | Adafruit CAN Pal 5708 (TJA1051T/3) alimenté en 3,3 V, terminaison ON ; second nœud = deuxième UNO Q (`can/noeud_B_projet`) | D4 (TX), D5 (RX) |

D0 et D1 restent libres (la console passe par RTT).

## 2. Environnement (postes du labo)

| Élément | Valeur |
|---|---|
| Poste | Windows PowerShell du labo, qualifié au TP0 (Référence UQO `C:\ProgramData\UQO\Zephyr\Reference`) |
| Cible | `arduino_uno_q/stm32u585xx` |
| Chargement | GDB par `adb` + `arduino-debug` (port 3333) |
| Console et shell | RTT (port 9090), lus avec `tests/analyse/console_rtt.py` |
| Vérifié aussi avec | Zephyr v4.3.2 + SDK 0.17.4 (compilation sans avertissement des 4 versions) |

## 3. Compiler (depuis le dossier `zephyr`, terminal initialisé comme dans le guide commun)

```
west build -p always -b arduino_uno_q/stm32u585xx -d build_nominal .
west build -p always -b arduino_uno_q/stm32u585xx -d build_cfg1 . -- -DEXTRA_CONF_FILE=charge.conf
west build -p always -b arduino_uno_q/stm32u585xx -d build_s3 . -- -DEXTRA_CONF_FILE=s3.conf
west build -p always -b arduino_uno_q/stm32u585xx -d build_s3_sans . -- -DEXTRA_CONF_FILE=s3_sans.conf
west build -p always -b arduino_uno_q/stm32u585xx -d build_linux . -- -DEXTRA_CONF_FILE=linux.conf
west build -p always -b arduino_uno_q/stm32u585xx -d build_can . -- -DEXTRA_CONF_FILE=can_reel.conf
west build -p always -b arduino_uno_q/stm32u585xx -d build_demo . -- -DEXTRA_CONF_FILE="can_reel.conf;linux.conf"
west build -p always -b arduino_uno_q/stm32u585xx -d build_cfg1_can . -- -DEXTRA_CONF_FILE="can_reel.conf;charge.conf"
```

CFG-0 et CFG-2 utilisent `build_can` (CFG-2 = le nœud B envoie en plus 0x300 toutes les 1 ms, Linux arrêté) ; CFG-1 sur le vrai bus utilise `build_cfg1_can`. `linux.conf` active le lien de supervision vers Linux (lpuart1 ↔ `/dev/ttyHS1`) ; `can_reel.conf` retire la boucle interne du CAN pour le vrai bus. Sans eux, le CAN reste en boucle interne et le lien Linux est désactivé.

Le code de test (`charge.c`, `test_s3.c`) n'est compilé que dans ses versions : **la version nominale n'en contient aucune ligne.**

## 4. Charger et ouvrir la console

```
# Terminal B (laisser ouvert)
adb forward --remove tcp:3333
adb forward tcp:3333 tcp:3333
adb shell arduino-debug

# Terminal A (dossier zephyr) : load + main + RTT sur 9090 en une commande
& $GDB ".\build_nominal\zephyr\zephyr.elf" -x charger_rtt.gdb

# Terminal C (racine du projet) : console interactive enregistrée
adb forward --remove tcp:9090
adb forward tcp:9090 tcp:9090
python .\tests\analyse\console_rtt.py .\donnees_brutes\console_<date>.txt

# Puis dans GDB : continue
```

Fin de session dans GDB : Ctrl+C, `monitor rtt server stop 9090`, `monitor rtt stop`, `detach`, `quit`.

## 5. Commandes du shell (à taper dans la console RTT)

| Commande | Rôle |
|---|---|
| `etat` | Mode, température, source, ventilateur, porte, compteurs |
| `source sim` / `source mes` | Choisir A1 (simulé) ou A0 (capteur) |
| `mesures reset` / `resume` / `dump` / `cout` | Campagne de mesure de C et B |
| `bloquer acq` / `bloquer ctl` | Bloque une tâche critique 2 s (watchdog) |
| `kernel thread list`, `kernel thread stacks` | Tâches, priorités, piles |
| `device list`, `can show <nom>` | Périphériques, état du contrôleur CAN |

Le journal s'affiche tout seul : `J,<temps ms>,<événement>,<valeur>`. `tests/analyse/extraire_dump.py` extrait les mesures de la console en CSV.

## 6. Modes et réarmement

INIT → AUTOTEST (2 s, ventilateur 100 %) → NOMINAL (ventilateur 0 %) ↔ AVERTISSEMENT (50 %).
Faute gérable → DÉGRADÉ (100 %). Faute critique → ÉTAT SÛR (100 %, verrouillé, isolement, DEL rouge, trame 0x080).
**Réarmement :** relâcher le bouton, puis un **nouvel** appui de 3 s, quand la température est sous 37 °C depuis 5 s et que le capteur est valide. Le système repasse alors par l'AUTOTEST. L'arrêt manuel n'est ré-armé qu'après 500 ms de relâchement.

## 7. Scénario de démonstration (8 décembre)

1. Mise sous tension : le ventilateur tourne, l'AUTOTEST dure 2 s, puis NOMINAL (DEL verte).
2. Potentiomètre vers 45 °C : AVERTISSEMENT (DEL jaune, ventilateur à 50 %).
3. Inverseur sur « 68 °C » : ÉTAT SÛR en 200 ms au plus (mesure ET-03 à l'oscilloscope).
4. Réarmement : relâcher, nouvel appui de 3 s, retour en NOMINAL.
5. Faute capteur (fil retiré) : DÉGRADÉ, puis retour automatique.
6. Blocage d'une tâche (`bloquer ctl`) : le watchdog met le système en ÉTAT SÛR.
7. Supervision : `supervision.py` affiche l'état sur Linux ; on l'arrête : LINUX_ABSENT, le mode ne change pas.
8. CAN : le nœud B affiche les trames 0x180 / 0x200 et l'alarme 0x080 ; `vie off` : passage en DÉGRADÉ ; la protection locale continue (chauffe → ÉTAT SÛR).

## 8. Arborescence

| Dossier | Contenu |
|---|---|
| `zephyr/` | Code Zephyr, `prj.conf`, overlay et fichiers `.conf` des versions de test |
| `linux_supervision/` | Supervision côté Linux (non critique) |
| `can/` | Plan CAN (identifiants, priorités), configuration finale et programme du second nœud (`noeud_B_projet`) |
| `modeles/` | Machine à états, séquence critique, chronogramme ; automates temporisés et requêtes (`jalon4/*.xml`, `*.q`) |
| `tests/` | Console RTT (`console_rtt.py`), extraction des mesures (`extraire_dump.py`), statistiques et RTA (`stats.py`, `rta.py`), modèle de fiche de scénario |
| `donnees_brutes/` | Console, CSV et photos de la séance (voir son LISEZMOI) |
| `rapport/` | Rapport (version actuelle, en cours), jalons remis, figures |
| `contributions/` | Journal des contributions et déclaration des outils numériques |

## Jalons

| Étape | Date | Contenu | Statut |
|-------|------|---------|--------|
| Jalon 1 – Planification et exigences | 2026-09-29 | Variante, exigences EF / ET / ES, stratégie de mesure, risques | ✅ Remis |
| Jalon 2 – Architecture et modèle de tâches | 2026-10-27 | Architecture MCU–Linux, broches, 8 tâches, RTA, IPC, plan CAN | ✅ Remis |
| Jalon 3 – Modèle comportemental | 2026-11-17 | Machine à états, séquence critique, premières mesures sur la carte | ✅ Remis |
| Jalon 4 – Vérification et validation | 2026-11-24 | Automates temporisés, traçabilité, S1–S6, ET-03 à l’oscilloscope, réarmement corrigé | ✅ Remis |
| Présentation / démonstration | 2026-12-08 | Défense du système et des preuves | ✅ Présenté |
