# GEN1483 – Projet intégrateur de conception

Système distribué temps réel de surveillance et de mise en sécurité d’une enceinte critique
UQO – DII – GEN1483 Systèmes en temps réel – Automne 2026

## Équipe
| Nom | Rôle principal |
|-----|----------------|
| [Nom 1] | |
| [Nom 2] | |

## Variante retenue
[À compléter : contexte, fonction critique, limites]

## Matériel
- Arduino UNO Q – STM32U585 (Zephyr) + QRB2210 (Linux)
- [Capteurs, actionneurs, transceiver CAN, instruments de mesure…]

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
