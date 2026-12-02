# Surveillance temps réel d’une enceinte de batteries

Système distribué temps réel qui surveille une enceinte de batteries (ou armoire électronique) et la met en sécurité en cas d’anomalie : STM32U585 sous Zephyr pour la protection, QRB2210 sous Linux pour la supervision.

*Projet intégrateur – GEN1483 Systèmes en temps réel, UQO – Automne 2026*

## Équipe

| Membre | Contributions principales |
|--------|---------------------------|
| **Léa Durrice Tahoc Wokam** ([@AnonymousCandela](https://github.com/AnonymousCandela)) | Domaine temps réel STM32U585 / Zephyr, modèle de tâches et ordonnançabilité, IPC, stratégie de mesure ET-03, automate temporisé et requêtes, plan d’essais, traçabilité |
| **Armel Tigue Fopa** | Architecture MCU–Linux et broches, plan CAN, supervision Linux, correction du réarmement, interface de commande du ventilateur, scénarios de faute, procédure de démonstration |

> **Statut : en cours.** Jalons 1 à 4 remis ; démonstration finale le 8 décembre 2026. Le volet CAN physique attend le matériel du laboratoire.

## Résultats à ce jour

| Ce qui est vérifié | Résultat | Conditions |
|--------------------|----------|------------|
| **ET-03** : surchauffe → ventilateur à 100 % en ≤ 200 ms | **54,3 à 100,2 ms**, moyenne 78,2 ms, **0 / 20 dépassement** | Oscilloscope, CFG-0, température simulée |
| Latence interne (résolution 1 µs) | 50,07 ms pour 31 / 33 confirmations | Explique les « 50 ms » du Jalon 3 |
| Réarmement sûr (ES-09) | **17 réarmements, 0 arrêt parasite** | Bouton KY-004, après correction du Jalon 3 |
| Inversion de priorité (S3) | Blocage **15,96 ms → 0,019 ms** avec `k_mutex` (héritage) | 5 conflits par version |
| Faute capteur (ES-01) | 64 passages en DÉGRADÉ détectés | Jalon 3 |
| Ordonnançabilité | 0 échéance manquée, y compris sous 50,5 % de charge CPU | RTA mesurée (J3) |
| Automates temporisés (UPPAAL) | 15 requêtes de sûreté / vivacité, confrontées aux mesures | `et03_latence.xml`, `rearmement.xml` |

Détails : [`tests/resultats_et03.md`](tests/resultats_et03.md) · bilan par exigence : [`modeles/tracabilite.md`](modeles/tracabilite.md)

**Pas encore démontré** : essais CAN sur bus réel (S5), charge CPU et trafic CAN pour ET-03 (CFG-1 / CFG-2), capteur TMP36 réel, watchdog (S6-a).

## Variante 1 – Enceinte de stockage de batteries / armoire électronique industrielle

Petite armoire contenant des équipements électroniques ou des batteries **simulées**. Le système surveille la température interne et l’ouverture de la porte, détecte une dérive anormale et maintient une protection locale même si la supervision Linux ou le réseau CAN tombe.

**Chaîne fonctionnelle** : grandeur physique → acquisition (50 ms) → validation / filtrage → décision → ventilation / alarme → surveillance de santé → CAN / journalisation

| Domaine | Rôle |
|---------|------|
| STM32U585 (Zephyr) | Acquisition, décision, sécurité, commande du ventilateur, watchdog, CAN |
| QRB2210 (Linux) | Historique, interface, statistiques, configuration non critique |

> La fonction de sécurité ne dépend jamais de Linux.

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
| [`can/plan_can.md`](can/plan_can.md) | Identifiants, priorités, vérification du bus |
| [`tests/plan_essais.md`](tests/plan_essais.md) | Scénarios S1 à S6, critères, fautes injectées, démonstration |
| [`tests/resultats_et03.md`](tests/resultats_et03.md) | Mesures de latence ET-03 |

## Matériel

- Arduino UNO Q – STM32U585 (Zephyr) + QRB2210 (Linux)
- Ventilateur 5 V Delta ASB0305HA commandé par transistor NPN KSP2222A (PWM 50 Hz sur D6) + diode de roue libre 1N5818
- Stimulus de température : potentiomètre + inverseur sur A1 (capteur TMP36 sur A0 à l’arrivée)
- Bouton arrêt / réarmement KY-004 (D3), contact de porte (D2)
- DEL d’état verte / jaune / rouge / bleue (D8 à D11), marqueurs de mesure D12 / D13
- CAN : FDCAN1 (D4 / D5), 500 kbit/s, transceiver 3,3 V + 2 × 120 Ω (matériel du laboratoire)
- Instruments : oscilloscope Keysight DSO-X 2022A, multimètre Amprobe AM-140-A

> Basse tension uniquement : aucune vraie batterie ni source de chaleur dangereuse.

## Versions des outils

| Outil | Version |
|-------|---------|
| Zephyr | v4.5.0-rc3 (référence UQO) ; aussi compilé en v4.3.2 |
| Zephyr SDK | 0.17.4 |
| Vérification formelle | UPPAAL |
| Analyse des mesures | Python |

## Compilation (domaine Zephyr)

```bash
west build -b <carte> zephyr          # build_nominal
west flash
```

Builds de test : `build_cfg1` (charge CPU), `build_s3` / `build_s3_sans` (inversion de priorité, avec / sans héritage).

## Lancement (supervision Linux)

[Voir `linux_supervision/` – à compléter]

## Scénario de démonstration

1. Mise sous tension : AUTOTEST 2 s puis NOMINAL
2. 30 → 45 °C : AVERTISSEMENT, ventilateur 50 %
3. Échelon à 68 °C : ÉTAT SÛR, latence mesurée à l’oscilloscope (A1 → D6)
4. Réarmement : nouvel appui de 3 s après relâchement
5. Faute capteur : DÉGRADÉ puis retour automatique
6. Blocage de tâche : watchdog → ÉTAT SÛR
7. Linux arrêté (et CAN coupé si disponible) : protection inchangée

Procédure détaillée : [`tests/plan_essais.md`](tests/plan_essais.md#démonstration)

## Organisation du dépôt

| Dossier | Contenu |
|---------|---------|
| `rapport/` | Rapport technique final (PDF) |
| `presentation/` | Présentation (PDF) |
| `zephyr/` | Sources Zephyr, CMakeLists.txt, prj.conf, overlays, en-têtes |
| `linux_supervision/` | Scripts, interface, journaux de supervision |
| `can/` | Plan CAN, configuration, traces |
| `modeles/` | Exigences, architecture, tâches, machine à états, automates, traçabilité |
| `tests/` | Plan d’essais, résultats, scripts d’analyse |
| `donnees_brutes/` | CSV, journaux, captures oscilloscope |
| `videos/` | Démonstration nominale, mesure temporelle, injection de faute |
| `contributions/` | Contributions et déclaration d’usage des outils numériques |

## Jalons

| Étape | Date | Contenu | Statut |
|-------|------|---------|--------|
| Jalon 1 – Planification et exigences | 2026-09-29 | Variante, exigences EF / ET / ES, stratégie de mesure, risques | ✅ Remis |
| Jalon 2 – Architecture et modèle de tâches | 2026-10-27 | Architecture MCU–Linux, broches, 8 tâches, RTA, IPC, plan CAN | ✅ Remis |
| Jalon 3 – Modèle comportemental | 2026-11-17 | Machine à états, séquence critique, premières mesures sur la carte | ✅ Remis |
| Jalon 4 – Vérification et validation | 2026-11-24 | Automates temporisés, traçabilité, S1–S6, ET-03 à l’oscilloscope, réarmement corrigé | ✅ Remis |
| Présentation / démonstration | 2026-12-08 | Défense du système et des preuves | ⏳ À venir |
