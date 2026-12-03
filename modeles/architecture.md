# Architecture matérielle et logicielle

## Partition MCU – Linux

La chaîne de protection (acquisition → validation → décision → commande du ventilateur / alarme) s'exécute entièrement sur le STM32U585 sous Zephyr. Linux ne prend jamais de décision de sécurité : sa perte ne change rien à la protection locale.

| Composant | Responsabilité | Comportement en cas de défaillance |
|-----------|----------------|------------------------------------|
| STM32U585 / Zephyr | Acquisition, validation, décision, commande ventilateur et DEL, alarme, watchdog, CAN | Perte de Linux ou du CAN : la protection locale continue (ES-03) |
| QRB2210 / Linux | Interface opérateur, journal horodaté, statistiques, paramètres non critiques | Linux absent : le MCU journalise dans un tampon circulaire et signale `LINUX_ABSENT` |
| Lien MCU–Linux | Échange non bloquant de l'état et des paramètres (≤ 1 s) | Délai borné (≤ 10 ms), sans effet sur la chaîne critique |

## Affectation des broches

| Signal | Broche | Type | Remarque |
|--------|--------|------|----------|
| FDCAN1 TX / RX | D4 (PA12) / D5 (PA11) | Fonction alternée | Réservées au CAN, jamais en GPIO |
| Capteur de température TMP36 | A0 | ADC | Échantillonné toutes les 50 ms |
| Température simulée | A1 | ADC | Potentiomètre + inverseur (stimulus ET-03) |
| Contact de porte | D2 | Entrée + IRQ | Pull-up interne, anti-rebond 20 ms |
| Bouton arrêt / réarmement (KY-004) | D3 | Entrée + IRQ | Arrêt manuel → ÉTAT SÛR |
| Commande ventilateur | D6 | PWM (50 Hz) | Point de mesure « réponse » d'ET-03 |
| DEL verte / jaune / rouge | D8 / D9 / D10 | GPIO | NOMINAL / AVERTISSEMENT (DÉGRADÉ clignotant) / ÉTAT SÛR |
| Isolement simulé (DEL bleue) | D11 | GPIO | DEL ou relais signal |
| Marqueur début de mesure | D12 | GPIO | Basculé par T_ACQUISITION |
| Marqueur fin de mesure | D13 | GPIO | Basculé par T_SECURITE |
| Marqueurs S3 | A2 / A3 | GPIO | Mesure du blocage (scénario S3) |
| Fil de vitesse du ventilateur | D7 | Entrée | Non branché pour l'instant |
| Console | USB-C (RTT) | — | D0 / D1 restent libres |

## Matériel

| Élément | Modèle | Statut (J4) |
|---------|--------|-------------|
| Carte | Arduino UNO Q (STM32U585 + QRB2210) | En main |
| Ventilateur 5 V | Delta ASB0305HA (30 × 30 mm, 0,2 A, 3 fils) | En main |
| Interface de commande | Transistor NPN KSP2222A + diode 1N5818 | En main |
| Stimulus ET-03 | Potentiomètre 10 kΩ + diviseur 10 kΩ / 5,6 kΩ + inverseur à levier | En main |
| Bouton | Module KY-004 | En main |
| Capteur de température | TMP36 | Commandé par le labo (repli : source simulée A1) |
| Contact de porte | Contact à lame + aimant | Commandé (repli : fil D2–GND) |
| CAN | 2 × Adafruit CAN Pal 5708 (TJA1051T/3, alimentés en 3,3 V, terminaison ON) + second Arduino UNO Q (`can/noeud_B_projet`) | Configuration retenue ; essais sur le bus à faire |
| Instruments | Oscilloscope Keysight DSO-X 2022A, multimètre Amprobe AM-140-A | Laboratoire |

## Commande du ventilateur (KSP2222A)

Le MOSFET à niveau logique prévu au Jalon 2 n'était pas disponible : il a été remplacé par un transistor NPN KSP2222A (0,6 A max pour un ventilateur de 0,2 A).

| Composant | Justification |
|-----------|---------------|
| Résistance de base 470 Ω | Ib ≈ (3,3 − 0,8) / 470 ≈ 5,3 mA, sous les 8 mA conseillés par broche ; il faut au moins Ic/β = 2 mA, donc bonne saturation |
| 2,2 kΩ vers 3,3 V côté D6 | Si la carte redémarre et que D6 flotte, ≈ 0,9 mA dans la base fait tourner le ventilateur : défaillance vers l'état sûr |
| Diode 1N5818 aux bornes du ventilateur | Roue libre : protège le transistor à chaque coupure du PWM (cathode côté +5 V) |
| Dissipation | ≈ 0,3 V × 0,2 A = 60 mW pour 625 mW admissibles |

Vérification au multimètre : ≈ 0,2 V au collecteur en ÉTAT SÛR (ventilateur à 100 %).

**PWM à 50 Hz** : à 25 kHz, l'électronique interne du ventilateur lissait les coupures et il tournait à pleine vitesse en AVERTISSEMENT. Le PWM a été abaissé à 50 Hz (`app.overlay`). Le ventilateur ralentit alors nettement à 50 % et revient à 100 % en ÉTAT SÛR.

**Fil tachymètre** : comme la coupure se fait côté masse, le signal de vitesse n'est fiable qu'à 100 %. Il est débranché pour l'instant (`CONFIG_APP_TACHYMETRE=n`).

## Versions logicielles

- Zephyr v4.5.0-rc3 (référence UQO du laboratoire), cible `arduino_uno_q/stm32u585xx`
- Compilé aussi en Zephyr v4.3.2 (SDK 0.17.4) : 0 avertissement sur les 4 builds (`build_nominal`, `build_cfg1`, `build_s3`, `build_s3_sans`)
