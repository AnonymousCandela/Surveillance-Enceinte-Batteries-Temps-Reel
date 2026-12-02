# Modèle de tâches et ordonnançabilité (Annexe B)

Zephyr : un nombre de priorité plus petit signifie une priorité plus élevée. Toutes les tâches sont préemptibles. Pour les tâches sporadiques, T est l'intervalle minimal entre deux activations (imposé par le logiciel).

## Tâches

| Tâche | Type | C (ms) | T / Tmin (ms) | D (ms) | Prio | B (ms) | Pile (o) | IPC / ressource | Réaction au dépassement |
|-------|------|--------|---------------|--------|------|--------|----------|-----------------|-------------------------|
| T_SECURITE | S | 0,5 | 50 | 10 | 1 | 0 | 512 | `sem_securite` ; CAN async | Compteur + journal ; ventilateur maintenu ; ÉTAT SÛR |
| T_WATCHDOG | P | 0,2 | 100 | 100 | 2 | 0 | 512 | Heartbeats ; WDT matériel | ÉTAT SÛR ou reset par watchdog |
| T_ACQUISITION | P | 1,0 | 50 | 20 | 3 | 0 | 768 | `q_mesures` (écrit) ; ADC | Période manquée comptée ; 3 consécutives → DÉGRADÉ |
| T_CONTROLE | P | 0,8 | 50 | 30 | 4 | 0,1 | 768 | `q_mesures` (lu) ; `m_etat` (écrit) | Dernière commande sûre maintenue |
| T_CAN_RX | S | 0,4 | 20 | 20 | 5 | 0,1 | 640 | Callback CAN → `q_cmd` | Trame rejetée et comptée |
| T_CAN_TX | P | 0,6 | 100 | 100 | 6 | 0,1 | 640 | `m_etat` (lu) ; `can_send` | Trame sautée et comptée |
| T_SUPERVISION | P | 2,0 | 1000 | 1000 | 7 | 0 | 1024 | `m_etat` (lu) ; lien Linux | Cycle sauté et compté |
| T_JOURNAL | A | 1,0 | 100 | 500 | 8 | 0 | 1024 | `q_journal` (lue) | Événements perdus comptés |

P = périodique, S = sporadique, A = apériodique. Une tâche de test `T_CHARGE` (boucle bornée, hors production) génère une charge CPU reproductible pour CFG-1.

## Analyse d'ordonnançabilité

Hypothèses : un cœur, ordonnancement préemptif à priorité fixe, instant critique, Tmin imposé pour les sporadiques. Les C du Jalon 2 sont des estimations de conception.

- Facteur d'utilisation : U = Σ Cᵢ/Tᵢ = 0,086 (8,6 %)
- Temps de réponse : Rᵢ = Cᵢ + Bᵢ + Σ⌈Rᵢ/Tⱼ⌉·Cⱼ (tâches plus prioritaires)

| Tâche | C | B | Rᵢ | Dᵢ | Rᵢ ≤ Dᵢ |
|-------|---|---|----|----|---------|
| T_SECURITE | 0,5 | 0 | 0,5 | 10 | Oui |
| T_WATCHDOG | 0,2 | 0 | 0,7 | 100 | Oui |
| T_ACQUISITION | 1,0 | 0 | 1,7 | 20 | Oui |
| T_CONTROLE | 0,8 | 0,1 | 2,6 | 30 | Oui |
| T_CAN_RX | 0,4 | 0,1 | 3,0 | 20 | Oui |
| T_CAN_TX | 0,6 | 0,1 | 3,6 | 100 | Oui |
| T_SUPERVISION | 2,0 | 0 | 5,5 | 1000 | Oui |
| T_JOURNAL | 1,0 | 0 | 6,5 | 500 | Oui |

Même avec les C multipliés par 3, les tâches critiques (SÉCURITÉ, ACQUISITION, CONTRÔLE) restent sous leur échéance.

**Sur la carte (Jalon 3)** : RTA mesurée en CFG-0 et en CFG-1 (charge, U = 50,5 %), aucune échéance manquée.

## IPC et ressource partagée

- Files de messages : `q_mesures` (T_ACQUISITION → T_CONTROLE), `q_cmd` (T_CAN_RX → T_CONTROLE), `q_journal`
- Sémaphore `sem_securite` → T_SECURITE
- Mutex unique `m_etat` (`k_mutex`, héritage de priorité) qui protège l'état / mode courant ; sections critiques courtes (copie de quelques octets, aucune opération bloquante). T_SECURITE et T_ACQUISITION n'utilisent jamais ce mutex.

**Inversion de priorité (scénario S3)** : si T_SUPERVISION tient `m_etat` et qu'une tâche intermédiaire la préempte, T_CONTROLE peut attendre. Mesuré au Jalon 3, 5 conflits par version :

| Version | Verrou | Blocage de T_CONTROLE |
|---------|--------|-----------------------|
| `build_s3_sans` | `k_sem` (sans héritage) | **15,96 ms** |
| `build_s3` | `k_mutex` (héritage de priorité) | **0,019 ms** |
