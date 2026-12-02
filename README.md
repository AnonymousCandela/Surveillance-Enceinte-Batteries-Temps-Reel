# Surveillance temps réel d’une enceinte de batteries

Système distribué temps réel qui surveille une enceinte de batteries (ou armoire électronique) et la met en sécurité en cas d’anomalie : STM32U585 sous Zephyr pour la protection, QRB2210 sous Linux pour la supervision.

*Projet intégrateur – GEN1483 Systèmes en temps réel, UQO – Automne 2026*

## Variante retenue : Variante 1 – Enceinte de stockage de batteries / armoire électronique industrielle

Petite enceinte contenant des équipements électroniques ou des batteries **simulées**. Le système doit détecter une évolution anormale de la grandeur surveillée (température ou équivalent) et maintenir une protection locale même si la supervision Linux ou le réseau CAN tombe.

**Chaîne fonctionnelle**
Grandeur physique → acquisition → validation / filtrage → décision → ventilation / alarme → surveillance de santé → CAN / journalisation

**Partition des responsabilités**
| Domaine | Rôle |
|---------|------|
| STM32U585 (Zephyr) | Acquisition, décision, sécurité, commande du ventilateur, watchdog, CAN |
| QRB2210 (Linux) | Historique, interface, statistiques, configuration non critique |

> La fonction de sécurité ne dépend jamais de Linux.

**Modes**
- **Nominal** : surveillance et ventilation selon la grandeur mesurée.
- **Dégradé** : capacité réduite + alarme tant qu’une information fiable reste disponible.
- **État sûr** : protection locale maintenue, commandes externes refusées, cause mémorisée.

**Fautes contrôlées prévues**
- Capteur absent ou hors plage
- Ventilateur qui ne répond pas
- Perte du CAN ou du lien MCU–Linux
- Blocage contrôlé d’une tâche (détection par watchdog)

**Question de conception à trancher**
Seuil fixe vs hystérésis vs vitesse d’élévation; diagnostic d’un ventilateur inefficace; reprise stable après alarme.

## Matériel
- Arduino UNO Q – STM32U585 (Zephyr) + QRB2210 (Linux)
- Coffret rigide
- Capteur de température (ou potentiomètre pour simuler la grandeur)
- Contact de porte
- Ventilateur basse tension
- Indicateur local (DEL) et sortie d’isolement simulée (DEL ou relais sans charge)
- Transceiver CAN
- Instruments de mesure : [oscilloscope / analyseur logique]

> Basse tension uniquement : aucune vraie batterie de puissance ni source de chaleur dangereuse.

## Versions des outils
| Outil | Version |
|-------|---------|
| Zephyr SDK / west | |
| Toolchain | |
| Linux (QRB2210) | |

## Compilation (domaine Zephyr)
```bash
west build -b <carte> zephyr
west flash
```

## Lancement (supervision Linux)
[Voir `linux_supervision/` – commandes de lancement]

## Scénario de démonstration
1. [Nominal]
2. [Mesure temporelle]
3. [Injection de faute et mise en sécurité]

## Organisation du dépôt
| Dossier | Contenu |
|---------|---------|
| `rapport/` | GEN1483_Projet_Rapport_Nom1_Nom2.pdf |
| `presentation/` | GEN1483_Projet_Presentation_Nom1_Nom2.pdf |
| `zephyr/` | Sources Zephyr, CMakeLists.txt, prj.conf, overlays, en-têtes |
| `linux_supervision/` | Scripts, interface, journaux de supervision |
| `can/` | Configuration CAN, identifiants, traces, analyse de charge |
| `modeles/` | Architecture, modèle de tâches, machine à états, automate temporisé, séquences, traçabilité |
| `tests/` | Scénarios d’essai, résultats, scripts d’analyse, critères d’acceptation |
| `donnees_brutes/` | CSV, journaux, captures oscilloscope / analyseur logique |
| `videos/` | video_nominale.mp4, video_mesure_temporelle.mp4, video_injection_faute.mp4 |
| `contributions/` | Fiches individuelles, journal de contributions, déclaration d’usage des outils numériques |

## Jalons
| Étape | Date |
|-------|------|
| Jalon 1 – Planification et exigences | 2026-09-29 |
| Jalon 2 – Architecture et modèle de tâches | 2026-10-27 |
| Jalon 3 – Modèle comportemental | 2026-11-17 |
| Jalon 4 – Vérification et validation | 2026-11-24 |
| Présentation / démonstration | 2026-12-08 |
