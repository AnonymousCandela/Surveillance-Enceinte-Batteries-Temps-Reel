# Configuration CAN

Matériel : deux Arduino UNO Q (option A du laboratoire), chacune avec un transceiver Adafruit CAN Pal 5708 (TJA1051T/3).

| Paramètre | Configuration |
|---|---|
| Contrôleur | STM32U585, FDCAN1, CAN classique |
| Broches | D4 / PA12 = FDCAN_TX → TX du CAN Pal ; D5 / PA11 = FDCAN_RX ← RX du CAN Pal |
| Alimentation du CAN Pal | Vcc au 3,3 V de la carte (le module produit son 5 V), GND au GND |
| Bus | 500 kbit/s, identifiants standard 11 bits, 8 octets ; H↔H, L↔L, GND↔GND entre les deux modules |
| Terminaison | interrupteur Termination sur ON sur les deux CAN Pal, aucune résistance externe ; hors tension, environ 60 Ω entre CANH et CANL |
| Second nœud | deuxième UNO Q avec `can/noeud_B_projet` : message de vie 0x600 toutes les 100 ms, commandes 0x100, réception de 0x080, 0x180, 0x200 et 0x400 |
| Compilation du projet sur le bus réel | `-DEXTRA_CONF_FILE=can_reel.conf` (retire la boucle interne, active les statistiques CAN) |
| Faute autorisée | arrêt du message de vie 0x600 (`vie off`) ou nœud B en écoute seule ; jamais de court-circuit CANH/CANL ; câblage modifié hors tension seulement |
