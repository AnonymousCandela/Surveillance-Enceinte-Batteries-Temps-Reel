# Cahier des charges (Annexe A) – version consolidée

Exigences de la variante 1 (enceinte de batteries / armoire électronique simulée).
Version de référence : Jalon 2. Les statuts viennent du bilan du Jalon 4.

## Exigences fonctionnelles (EF)

| ID | Exigence | Méthode de vérification | Critère d'acceptation | Statut (J4) |
|----|----------|-------------------------|-----------------------|-------------|
| EF-01 | Acquérir la température (A0, toutes les 50 ms) et l'état de la porte (D2) | Inspection + test capteur | Lecture valide à chaque période (N = 50) | Non démontré (contact de porte simulé) |
| EF-02 | Valider chaque mesure : plage −20 à 100 °C, saut ≤ 5 °C | Injection de valeurs hors plage | 100 % des valeurs hors plage rejetées et signalées | Mesuré partiellement |
| EF-03 | Commander le ventilateur (0 / 50 / 100 %) et la DEL d'état | Test fonctionnel mesuré | Rapport cyclique conforme au mode | **Validé** (PWM 50 Hz) |
| EF-04 | Gérer les modes Initialisation, Autotest, Nominal, Avertissement, Dégradé, État sûr, Maintenance | Revue de la machine à états + tests | Chaque transition couverte par ≥ 1 scénario | Validé pour les transitions observées (T10–T11 prévues) |
| EF-05 | Journaliser les événements horodatés | Journal console | Fichiers `console_*.txt` | Mesuré |
| EF-06 | Émettre l'état (0x180) et les mesures (0x200) toutes les 100 ms | Trace du second nœud CAN | 100 ± 5 ms | Bus réel en service (déc.) ; période à chiffrer |
| EF-07 | Recevoir et valider les commandes CAN (0x100) | Commandes invalides injectées | 100 % des invalides rejetées | Bus réel (déc.) : `COMMANDE_OK` et `COMMANDE_REJETEE` observés ; bilan à compléter |
| EF-08 | Fonctionner sans Linux ni CAN | Scénario S5 | Protection inchangée | Non démontré |

## Exigences temporelles (ET)

| ID | Exigence | Méthode | Critère | Statut (J4) |
|----|----------|---------|---------|-------------|
| ET-01 / ET-04 | Acquisition toutes les 50 ms | Marqueur GPIO à l'oscilloscope (N = 50) | Moyenne 50 ± 0,5 ms, gigue ≤ 2 ms | **Validé** (déc.) : 50,03 ms, gigue ≤ 0,07 ms en CFG-0/1/2 |
| ET-02 / ET-06 | Aucune échéance manquée | Mesures `dump` (CFG-0 / CFG-1) | R ≤ D | Mesuré (J3) : 0 dépassement |
| **ET-03** | **Latence détection → ventilateur 100 % ≤ 200 ms** | Oscilloscope A1 → D6, N = 20 par configuration | max(L) ≤ 200 ms | **Validé en CFG-0, CFG-1 et CFG-2** (déc.) : max 129,3 / 124,6 / 101,2 ms, 0 dépassement |
| ET-05 | Période des trames CAN 0x180 / 0x200 | Trace CAN | 100 ± 5 ms | Non démontré |

## Exigences de sûreté (ES)

| ID | Exigence | Méthode | Critère | Statut (J4) |
|----|----------|---------|---------|-------------|
| ES-01 | Capteur absent ou hors plage détecté avant la commande | Retrait du fil de l'entrée active | Mode DÉGRADÉ en ≤ 100 ms | Mesuré (J3, 64 cas) |
| ES-02 | Faute gérable → DÉGRADÉ ; faute critique → ÉTAT SÛR | Scénarios S4 / S6 | Transitions correctes et journalisées | Mesuré partiellement |
| ES-03 | Perte du CAN ou de Linux sans perte de la protection locale | Scénario S5 | Protection maintenue | Non démontré |
| ES-04 | Watchdog : tâche critique bloquée → ÉTAT SÛR | Blocage contrôlé | ≤ 150 ms (IWDG 500 ms) | **Démontré** (S6, 5 déc. : 10 blocages → ÉTAT SÛR puis redémarrage par l’IWDG, `CAUSE_RESET,17` × 10) |
| ES-05 / ES-06 | Commandes externes validées (type, plage, mode, séquence, fraîcheur) | Commandes invalides | Rejet + journal | Boucle interne seulement |
| ES-07 | Priorité de l'alarme 0x080 sur le bus | Latence sous trafic | ≤ 2 ms | Non démontré |
| ES-08 | Redémarrage propre (AUTOTEST → NOMINAL) | Redémarrages | Séquence journalisée | Mesuré (13 démarrages) |
| ES-09 | Réarmement sûr (nouvel appui après relâchement) | S6-b | 0 arrêt parasite | **Validé** (17 réarmements) |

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
