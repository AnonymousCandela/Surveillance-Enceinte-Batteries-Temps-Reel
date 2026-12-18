# Cahier des charges (Annexe A) – version consolidée

Exigences de la variante 1 (enceinte de batteries / armoire électronique simulée).
Version de référence : Jalon 2. Les statuts suivent le verdict du rapport final (annexe E, Table 21).

## Exigences fonctionnelles (EF)

| ID | Exigence | Méthode de vérification | Critère d'acceptation | Statut (rapport final) |
|----|----------|-------------------------|-----------------------|-------------|
| EF-01 | Acquérir la température (A0, toutes les 50 ms) et l'état de la porte (D2) | Inspection + test capteur | Lecture valide à chaque période (N = 50) | **Conforme** |
| EF-02 | Valider chaque mesure : plage −20 à 100 °C, saut ≤ 5 °C | Injection de valeurs hors plage | 100 % des valeurs hors plage rejetées et signalées | **Conforme** |
| EF-03 | Commander le ventilateur (0 / 50 / 100 %) et la DEL d'état | Test fonctionnel mesuré | Rapport cyclique conforme au mode | **Conforme** (PWM 50 Hz, D6) |
| EF-04 | Gérer les modes Initialisation, Autotest, Nominal, Avertissement, Dégradé, État sûr, Maintenance | Revue de la machine à états + tests | Chaque transition couverte par ≥ 1 scénario | **Conforme** (T1 à T11, codes `MODE`) |
| EF-05 | Journaliser les événements horodatés | Journal console | Fichiers `console_*.txt` | **Conforme** |
| EF-06 | Émettre l'état (0x180) et les mesures (0x200) toutes les 100 ms | Trace du second nœud CAN | 100 ± 5 ms | **Conforme** (console du nœud B) |
| EF-07 | Recevoir et valider les commandes CAN (0x100) | Commandes invalides injectées | 100 % des invalides rejetées | **Conforme** (`COMMANDE_OK`) |
| EF-08 | Fonctionner sans Linux ni CAN | Scénario S5 | Protection inchangée | **Conforme** (`LINUX,0` / `LINUX,1`) |

## Exigences temporelles (ET)

| ID | Exigence | Méthode | Critère | Statut (rapport final) |
|----|----------|---------|---------|-------------|
| ET-01 / ET-04 | Acquisition toutes les 50 ms | Marqueur GPIO à l'oscilloscope (N = 50) | Moyenne 50 ± 0,5 ms, gigue ≤ 2 ms | **Conforme** : 50,03 ms, gigue ≤ 0,07 ms (CFG-0/1/2) |
| ET-02 / ET-06 | Aucune échéance manquée | Mesures `dump` (CFG-0 / CFG-1) | R ≤ D | **Conforme** : 0 dépassement ; ET-06 partiel (compteur d’échéances jamais déclenché) |
| **ET-03** | **Latence détection → ventilateur 100 % ≤ 200 ms** | Oscilloscope A1 → D6, N = 20 par configuration | max(L) ≤ 200 ms | **Conforme** : max 129,3 / 124,6 / 101,2 ms, 0 / 60 dépassement |
| ET-05 | Période des trames CAN 0x180 / 0x200 | Trace CAN | 100 ± 5 ms | **Conforme** (console du nœud B) |

## Exigences de sûreté (ES)

| ID | Exigence | Méthode | Critère | Statut (rapport final) |
|----|----------|---------|---------|-------------|
| ES-01 | Capteur absent ou hors plage détecté avant la commande | Retrait du fil de l'entrée active | Mode DÉGRADÉ en ≤ 100 ms | **Conforme** (`FAUTE,5`) |
| ES-02 | Faute gérable → DÉGRADÉ ; faute critique → ÉTAT SÛR | Scénarios S4 / S6 | Transitions correctes et journalisées | **Conforme** (codes `MODE`) |
| ES-03 | Perte du CAN ou de Linux sans perte de la protection locale | Scénario S5 | Protection maintenue | **Conforme** (`MODE,1029`, `LINUX,0`) |
| ES-04 | Watchdog : tâche critique bloquée → ÉTAT SÛR | Blocage contrôlé | ≤ 150 ms (IWDG 500 ms) | **Conforme** (S6, 5 déc. : 10 blocages → ÉTAT SÛR puis redémarrage par l’IWDG, `CAUSE_RESET,17` × 10) |
| ES-05 / ES-06 | Commandes externes validées (type, plage, mode, séquence, fraîcheur) | Commandes invalides | Rejet + journal | **Partiel** : rejet d’une commande périmée (code 5) non provoqué ; codes 1 à 4 et 6 observés |
| ES-07 | Priorité de l'alarme 0x080 sur le bus | Latence sous trafic | ≤ 2 ms | **Partiel** : 26 alarmes reçues sous trafic, latence sur le bus non chiffrée |
| ES-08 | Redémarrage propre (AUTOTEST → NOMINAL) | Redémarrages | Séquence journalisée | **Conforme** (`CAUSE_RESET`) |
| ES-09 | Réarmement sûr (nouvel appui après relâchement) | S6-b | 0 arrêt parasite | **Conforme** (17 réarmements, 0 arrêt parasite) |

## Seuils retenus

| Paramètre | Valeur | Justification |
|-----------|--------|---------------|
| Avertissement | 40 °C, retour sous 37 °C | Marge contre les fausses alarmes avant le seuil critique |
| Critique | 55 °C, sortie sous 52 °C | Atteignable en simulation, représentatif d'une limite d'équipement |
| Hystérésis | 3 °C | Supérieure au bruit estimé, évite l'oscillation du ventilateur |
| Confirmation | 2 échantillons consécutifs (100 ms) | Élimine un parasite isolé sans retarder la détection |
| Retour au nominal | T < 37 °C pendant ≥ 5 s | Évite un retour prématuré |
| Pente (dT/dt) | ≥ 1,0 °C/s sur 1 s, confirmée 2 fois | Alerte précoce (question de conception) |
| Tolérance de confirmation d'un saut | 3,0 °C (`SAUT_CONFIRM_X10 = 30`) | Corrigée au J4 (voir `tests/resultats_et03.md`) |

## Simulé ou mesuré

Chaque donnée porte un champ `SRC` dans les trames, le journal et les fichiers de résultats.

| Élément | Nature | Marquage |
|---------|--------|----------|
| Température capteur TMP36 (A0) | Mesurée | `SRC = MES` |
| Température simulée (potentiomètre, A1) | Simulée | `SRC = SIM` |
| Contact de porte (D2) | Mesuré (simulé par un fil tant que le contact manque) | — |
| Commande ventilateur (D6) | Mesurée | Seule preuve physique de la réponse |
