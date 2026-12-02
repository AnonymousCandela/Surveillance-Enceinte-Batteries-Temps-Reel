# Machine à états, automates temporisés et propriétés

## Modes

| Mode | Ventilateur | Voyant | Sortie |
|------|-------------|--------|--------|
| INITIALISATION | — | — | → AUTOTEST |
| AUTOTEST | 100 % (2 s) | — | → NOMINAL (T2) |
| NOMINAL | 0 % | Vert (D8) | T ≥ 40 °C, pente ou porte ouverte > 30 s → AVERTISSEMENT ; faute gérable → DÉGRADÉ ; faute critique → ÉTAT SÛR |
| AVERTISSEMENT | 50 % | Jaune (D9) | T < 37 °C pendant 5 s → NOMINAL |
| DÉGRADÉ | 100 % | Jaune clignotant | 5 s sans faute → NOMINAL |
| ÉTAT SÛR | 100 % + isolement (D11) | Rouge (D10) + bleu | Uniquement par réarmement local (T9) |
| MAINTENANCE | — | — | Commandes CAN validées (T10, T11) |

Les 11 transitions sont repérées T1 à T11 dans les commentaires de `controle.c`. Dans le journal, `MODE,n` code la transition sur 16 bits : (mode de départ × 256) + mode d'arrivée. Exemples : `MODE,258` = AUTOTEST → NOMINAL, `MODE,517` = NOMINAL → ÉTAT SÛR, `MODE,1281` = ÉTAT SÛR → AUTOTEST, `MODE,516` = NOMINAL → DÉGRADÉ.

## Priorité des gardes

À chaque cycle de 50 ms, T_CONTROLE évalue les gardes dans un ordre fixe et ne fait qu'une transition : la première garde vraie gagne.

| Rang | Garde | Transition | Conflit tranché |
|------|-------|------------|-----------------|
| 0 | Arrêt manuel ou watchdog (interruption → T_SECURITE, sans attendre T_CONTROLE) | T8 → ÉTAT SÛR | Bouton pendant AVERTISSEMENT : ÉTAT SÛR immédiat |
| 1 | Faute critique : T ≥ 55 °C confirmée, ou ventilateur inefficace avec T ≥ 40 °C | T8 → ÉTAT SÛR | Capteur en faute et température critique : ÉTAT SÛR, jamais DÉGRADÉ |
| 2 | Faute gérable : capteur invalide (2 lectures) > perte CAN > 3 périodes manquées > ventilateur (T < 40 °C) | T3 / T6 → DÉGRADÉ | Faute capteur en AVERTISSEMENT : DÉGRADÉ (100 %) |
| 3 | Garde propre au mode (seuils, pente, porte, retours) | T4, T5, T7 | Porte ouverte et 45 °C : un seul passage en AVERTISSEMENT |
| 4 | Réarmement (ÉTAT SÛR) : relâchement vu, nouvel appui de 3 s, T < 37 °C depuis 5 s, capteur valide | T9 → AUTOTEST | Appui maintenu depuis l'arrêt : refusé |
| 5 | Commandes CAN validées (NOMINAL / MAINTENANCE) | T10, T11 | Commande de maintenance pendant une faute : rejetée |

ÉTAT SÛR n'a qu'une sortie (T9) et ignore toute autre demande.

## Réarmement sûr (correction du Jalon 3)

**Défaut observé au J3** : le rebond au relâchement du bouton relançait l'arrêt manuel juste après le réarmement (`MODE,261` / `MODE,517`), et l'appui d'arrêt lui-même comptait pour les 3 s de réarmement.

**Nouvelle logique** (`controle.c`, `materiel.c`) :

| Règle | Implantation |
|-------|--------------|
| En ÉTAT SÛR, un appui ne relance jamais l'arrêt | L'IRQ ignore l'appui si `verrou_securite = 1` ; T_CONTROLE le traite comme une demande de réarmement |
| Le réarmement exige un nouvel appui après relâchement | `relache_vu` passe à 1 au relâchement ; le compteur de 3 s démarre seulement après ; remis à 0 à chaque entrée en ÉTAT SÛR |
| L'arrêt est désarmé tant que le bouton n'est pas relâché | `bouton_arme = 0` au réarmement, repasse à 1 après 500 ms de relâchement (`BOUTON_RELACHE_MS`) |

**Vérification** :

| Vérification | Ancienne logique | Logique corrigée | Source |
|--------------|------------------|------------------|--------|
| Réarmements par l'appui d'arrêt lui-même (2 880 séquences) | 1 440 | 0 | Script `verif_exhaustive.py` (modèle) |
| Arrêts causés par le rebond après réarmement (30 durées d'appui) | 30 / 30 | 0 | Script (modèle) |
| Réarmements sur la carte | défaut observé | **17 réarmements, 0 arrêt parasite** | Mesuré (S6-b) |
| Bouton maintenu après l'arrêt | réarmement possible | aucun réarmement pendant le maintien | Mesuré |
| Bouton gardé 5,85 s après réarmement | arrêt relancé | aucun arrêt ; `BOUTON_ARME,1` seulement après relâchement | Mesuré |

## Automates temporisés (UPPAAL)

Deux modèles réduits, dans `modeles/jalon4/` :

- `et03_latence.xml` : 4 automates synchronisés pour la contrainte ET-03
- `rearmement.xml` : logique du bouton et du réarmement

| Élément | Modèle ET-03 | Lien avec le code |
|---------|--------------|-------------------|
| Événement de départ | `stimulus!` : passage de 55 °C à un instant libre | Inverseur sur 68 °C (A1 : 0,80 → 1,18 V) |
| Horloges | y : période d'acquisition ; z : traitement ; x : latence observée | T_ACQ = 50 ms ; traitement mesuré < 0,1 ms |
| Reset | y := 0 à chaque mesure ; z := 0 à la confirmation ; x := 0 au stimulus | `k_sleep(K_TIMEOUT_ABS_MS)` : période sans dérive |
| Gardes / invariants | y == 50, inv y ≤ 50 ; inv z ≤ 1 ms ; x > 200 → Erreur | `N_CONFIRM = 2` |
| Réponse | `ventil100!` | `fan_forcer_max()` puis marqueur D13 |

Abstractions déclarées : échelon de température instantané, traitement majoré à 1 ms, CAN / Linux / journal non modélisés (hors du chemin de protection).

## Requêtes et confrontation aux mesures

| ID | Requête | Propriété | Attendu | Observé sur la carte |
|----|---------|-----------|---------|----------------------|
| Q1 | `A[] not Obs.Erreur` | Sûreté temporelle ET-03 | satisfaite | 20 / 20 ≤ 200 ms (max 100,2 ms) |
| Q2 | `A[] (Obs.Danger imply Obs.x <= BORNE)` | Même propriété sur l'horloge | satisfaite | 20 / 20 |
| Q3 | `Obs.Danger --> Obs.Protege` | Vivacité : la protection arrive toujours | satisfaite | 20 / 20 oscilloscope, 33 / 33 journal |
| Q4 | `sup{Obs.Danger}: Obs.x` | Pire latence du modèle | 101 ms | max mesuré 100,2 ms ; 2 cas à 3 lectures (≤ 150,1 ms) |
| Q5 | `E<> Obs.Protege` | Modèle non vide | satisfaite | ÉTAT SÛR atteint à chaque essai |
| Q6 | `A[] not deadlock` | Absence de blocage | satisfaite | aucun blocage observé |
| Q7 | `A[] (Ctl.EtatSur imply chaud)` | Pas de fausse mise en sécurité | satisfaite | `FAUTE,1` seulement après 2 lectures ≥ 55 °C (33 / 33) |
| Q8 | `E<> Obs.Danger` | Surchauffe atteignable (pas de preuve par vacuité) | satisfaite | 20 / 20 |
| R1 | `A[] not arret_pendant_maintien` | Pas d'arrêt relancé bouton tenu | satisfaite | 17 / 17 |
| R2 | `A[] (Ctl.EtatSur_Appui imply relache_vu)` | Nouvel appui exigé | satisfaite | bouton maintenu : aucun réarmement |
| R3 | `A[] (Ctl.EtatSur_Appui imply Ctl.h <= APPUI_REARM)` | Réarmement en ≤ 3 s d'appui | satisfaite | 17 / 17 |
| R4 | `A[] (Ctl.Fonct_Arme imply !appuye)` | Arrêt réarmé seulement bouton relâché | satisfaite | 17 / 17 |
| R5 / R6 | `E<> Ctl.Fonct_Arme` ; `E<> Ctl.ArretManuel` | Cycle complet possible | satisfaites | observé à chaque cycle |
| R7 | `A[] not deadlock` | Absence de blocage | satisfaite | aucun blocage |

Les requêtes décrivent ce que le système doit garantir ; la dernière colonne les confirme pour les cas testés, sans les prouver pour tous les cas.

Complément : `verif_exhaustive.py` recalcule la latence sur 20 000 cas (5 000 instants d'arrivée × 2 rampes × 2 durées de traitement). Pire cas calculé : 100,1 ms, cohérent avec la mesure (100,2 ms).
