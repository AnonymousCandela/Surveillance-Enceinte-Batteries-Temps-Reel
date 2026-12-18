# Modèles

| Fichier | Contenu |
|---|---|
| `architecture.png` | Architecture matérielle et logicielle (STM32/Zephyr, Linux, CAN, nœud B, entrées et sorties) |
| `modele_taches.md` | Modèle de tâches C/T/D, priorités, piles, IPC, analyse des temps de réponse |
| `machine_etats.png` + `machine_etats_transitions.md` | Machine à états : 7 modes, transitions T1 à T11 avec leur condition |
| `sequence_critique.png` | Diagramme de séquence de la mise en sécurité (surchauffe → sorties) |
| `chronogramme_et03.png` | Chronogramme de la latence ET-03 |
| `automate_temporise_et03.png` | Automate temporisé simple de la propriété ET-03 (Normal → Danger → Protégé ; Erreur si x > 200 ms) |
| `matrice_tracabilite.md` | Matrice de traçabilité : exigence → modèle → code → essai → preuve → verdict |

Les figures sont expliquées dans le rapport (sections 4, 5 et 9).
