/*
 * controle.c : tache T_CONTROLE = la MACHINE A ETATS du systeme.
 *
 * Quand : a chaque mesure recue (toutes les 50 ms), echeance 30 ms, priorite 4.
 * Role  : lire la mesure, detecter les fautes, choisir le mode, commander le
 *         ventilateur et les DEL. A chaque cycle, une seule transition au plus.
 *
 * Les 11 transitions (Tx) sont reperees en commentaire dans le code :
 *   T1  INIT      -> AUTOTEST   : demarrage termine (main.c)
 *   T2  AUTOTEST  -> NOMINAL    : 2 s ecoulees, temperature connue, aucune faute
 *   T3  AUTOTEST  -> DEGRADE    : une faute non critique au demarrage
 *   T4  NOMINAL   -> AVERT      : T >= 40 C (2 lectures), ou pente >= 1 C/s, ou porte ouverte > 30 s
 *   T5  AVERT     -> NOMINAL    : T < 37 C pendant 5 s, pente faible, porte fermee
 *   T6  *         -> DEGRADE    : faute non critique (capteur, CAN, 3 periodes manquees, ventilateur si T < 40 C)
 *   T7  DEGRADE   -> NOMINAL    : plus de faute depuis 5 s et T < 40 C
 *   T8  *         -> ETAT_SUR   : faute critique (T >= 55 C sur 2 lectures, arret manuel, watchdog, ventilateur si T >= 40 C)
 *   T9  ETAT_SUR  -> AUTOTEST   : rearmement (NOUVEL appui de 3 s apres relachement, T < 37 C depuis 5 s, capteur valide)
 *   T10 NOMINAL   -> MAINT      : commande CAN 0x100 (type 3, valeur 1)
 *   T11 MAINT     -> AUTOTEST   : commande de fin (type 3, valeur 0) ou 10 min ecoulees
 *
 * Deroulement d'un cycle (fonction un_cycle) :
 *   1. lire_temperature()   : compteurs de confirmation, pente, retour sous 37 C
 *   2. lire_porte(), diag_ventilateur(), traiter_commandes()
 *   3. chercher_fautes()    : faute critique ? faute non critique ?
 *   4. suivre_bouton()      : re-armer l'arret manuel apres 500 ms de relachement
 *   5. choisir_transition() : les gardes, dans un ordre fixe
 *   6. appliquer_sorties() et publier_etat()
 */
#include <zephyr/kernel.h>
#include <stdlib.h>
#include "app.h"

static enum mode mode = M_AUTOTEST;
static uint32_t t_entree;              /* instant d'entree dans le mode courant */
static uint8_t cause_courante;

/* Compteurs de lectures consecutives (confirmation sur 2 lectures) */
static int n_crit, n_avert, n_pente, n_invalide, n_manquees;
static bool prec_saut;                 /* la lecture precedente etait un SAUT non confirme */
static int16_t prec_brut;              /* valeur de cette lecture precedente */
static int16_t temp_x10;               /* derniere temperature valide (dixiemes de C) */
static bool temp_connue;

/* Historique pour la pente : moyenne de 5 lectures, comparee a celle d'il y a 1 s */
#define HIST 25
static int16_t hist[HIST];
static int n_hist, i_hist;

/* Porte, retour sous 37 C, rearmement, ventilateur, commandes CAN */
static bool porte_stable, porte_prec;
static uint32_t t_porte_ouverte;
static uint32_t t_sous_37;             /* debut du passage sous 37 C (0 = au-dessus) */
static uint32_t t_sans_faute;          /* debut de la periode sans faute (0 = faute presente) */
static uint32_t t_appui;               /* debut du nouvel appui de rearmement (0 = aucun) */
static uint32_t t_relache;             /* debut du relachement en cours (0 = bouton appuye) */
static bool relache_vu;                /* ETAT SUR : bouton vu relache depuis l'entree */
static uint32_t t_fan_lent;
static uint32_t t_dernier_tach;
static atomic_val_t tach_prec;
static uint32_t tach_hz;
static uint8_t force_fan;
static bool fin_maint;
static uint8_t clignote_cpt;

/* ------------------------------------------------------------------ */
/* Changement de mode                                                  */
/* ------------------------------------------------------------------ */

static void changer_mode(enum mode nouveau, uint8_t cause)
{
	if (nouveau == mode) {
		return;
	}
	/* Journal : MODE,<256 x ancien + nouveau> */
	journal(E_MODE, (int32_t)((mode << 8) | nouveau));
	if (cause != C_AUCUNE) {
		journal(E_FAUTE, cause);
	}
	if (nouveau == M_ETAT_SUR) {
		relache_vu = false;              /* le rearmement exigera un nouvel appui */
		t_appui = 0;
	}
	mode = nouveau;
	cause_courante = cause;
	t_entree = k_uptime_get_32();
	force_fan = 0;
	n_crit = n_avert = n_pente = 0;
}

static void vers_etat_sur(uint8_t cause)
{
	if (cause == C_TEMP_CRITIQUE) {
		marqueur_toggle(MQ_D12);         /* marqueur oscilloscope : surchauffe confirmee */
	}
	atomic_or(&cause_securite, BIT(cause));
	k_sem_give(&sem_securite);           /* reveille T_SECURITE (priorite 1) */
	changer_mode(M_ETAT_SUR, cause);     /* T8 */
}

/* ------------------------------------------------------------------ */
/* Etape 1 : temperature                                               */
/* ------------------------------------------------------------------ */

static int16_t moyenne(int recul)
{
	int32_t s = 0;

	for (int k = 0; k < 5; k++) {
		int j = (i_hist - 1 - recul - k + 2 * HIST) % HIST;

		s += hist[j];
	}
	return (int16_t)(s / 5);
}

static void lire_temperature(const struct mesure *m, bool recue, uint32_t now)
{
	/* Periode manquee ou lecture invalide */
	if (!recue) {
		n_manquees++;
		journal(E_ECHEANCE, MES_CTL);
	} else {
		n_manquees = 0;
		if (m->qualite == Q_HORS_PLAGE || m->qualite == Q_ABSENTE) {
			n_invalide++;
		} else {
			n_invalide = 0;
		}
	}

	if (recue && m->qualite == Q_VALIDE) {
		temp_x10 = m->temp_x10;
		temp_connue = true;

		/* Confirmation sur 2 lectures. Si la lecture precedente etait un SAUT
		 * deja au-dessus du seuil, la lecture actuelle la confirme : on compte 2. */
		if (temp_x10 >= SEUIL_CRIT_X10) {
			n_crit += (prec_saut && prec_brut >= SEUIL_CRIT_X10) ? 2 : 1;
		} else {
			n_crit = 0;
		}
		if (temp_x10 >= SEUIL_AVERT_X10) {
			n_avert += (prec_saut && prec_brut >= SEUIL_AVERT_X10) ? 2 : 1;
		} else {
			n_avert = 0;
		}

		/* Pente : moyenne des 5 dernieres lectures moins celle d'il y a 1 s */
		hist[i_hist] = temp_x10;
		i_hist = (i_hist + 1) % HIST;
		n_hist = MIN(n_hist + 1, HIST);
		if (n_hist >= HIST) {
			int16_t pente = moyenne(0) - moyenne(20);   /* dixiemes de C par seconde */

			n_pente = (pente >= PENTE_SEUIL_X10) ? n_pente + 1 : 0;
		}

		/* Debut du passage sous 37 C (pour T5 et T9) */
		if (temp_x10 < RETOUR_AVERT_X10) {
			if (t_sous_37 == 0) {
				t_sous_37 = now;
			}
		} else {
			t_sous_37 = 0;
		}
	}
	prec_saut = recue && m->qualite == Q_SAUT;
	prec_brut = recue ? m->brut_x10 : prec_brut;
}

/* ------------------------------------------------------------------ */
/* Etape 2 : porte, ventilateur, commandes CAN                         */
/* ------------------------------------------------------------------ */

static void lire_porte(uint32_t now)
{
	bool brut = porte_ouverte_brut();

	/* Anti-rebond : deux lectures identiques a 50 ms d'ecart */
	if (brut == porte_prec && brut != porte_stable) {
		porte_stable = brut;
		t_porte_ouverte = brut ? now : 0;
		journal(E_PORTE, brut);
	}
	porte_prec = brut;
}

static void diag_ventilateur(uint32_t now)
{
	/* Vitesse mesuree par le tachymetre, une fois par seconde */
	if (now - t_dernier_tach >= 1000) {
		atomic_val_t v = atomic_get(&tach_impulsions);

		tach_hz = (uint32_t)(v - tach_prec) * 1000U / (now - t_dernier_tach);
		tach_prec = v;
		t_dernier_tach = now;
	}
	/* Le signal de vitesse n'est fiable qu'a 100 % (le PWM coupe la masse du ventilateur) */
	if (IS_ENABLED(CONFIG_APP_TACHYMETRE) && fan_commande() == FAN_MAX &&
	    tach_hz < TACH_MIN_HZ) {
		if (t_fan_lent == 0) {
			t_fan_lent = now;
		}
	} else {
		t_fan_lent = 0;
	}
}

static void traiter_commandes(void)
{
	struct commande c;

	while (k_msgq_get(&q_cmd, &c, K_NO_WAIT) == 0) {
		bool ok = false;

		switch (c.type) {
		case CMD_FORCER_VENTIL:
			if (mode == M_NOMINAL || mode == M_AVERT) {
				force_fan = c.valeur;   /* ne peut jamais baisser sous la protection */
				ok = true;
			}
			break;
		case CMD_ACQUITTER:
			ok = (mode == M_AVERT);
			break;
		case CMD_MAINTENANCE:
			if (c.valeur == 1 && mode == M_NOMINAL) {
				changer_mode(M_MAINT, C_AUCUNE);   /* T10 */
				ok = true;
			} else if (c.valeur == 0 && mode == M_MAINT) {
				fin_maint = true;
				ok = true;
			}
			break;
		default:
			break;
		}
		if (ok) {
			journal(E_CMD_OK, (c.type << 8) | c.valeur);
		} else {
			atomic_inc(&cmd_rejetees);
			journal(E_CMD_REJET, 200 + c.type);   /* 2xx = refusee dans ce mode */
		}
	}
}

/* ------------------------------------------------------------------ */
/* Etape 3 : fautes                                                    */
/* ------------------------------------------------------------------ */

static void chercher_fautes(uint32_t now, uint8_t *critique, uint8_t *gerable)
{
	bool fan_ko = t_fan_lent != 0 && (now - t_fan_lent) >= FAN_DIAG_MS;

	/* Faute critique -> ETAT SUR */
	*critique = C_AUCUNE;
	if (n_crit >= N_CONFIRM) {
		*critique = C_TEMP_CRITIQUE;
	} else if (fan_ko && temp_connue && temp_x10 >= SEUIL_AVERT_X10) {
		*critique = C_VENTIL_INEFFICACE;
	}

	/* Faute non critique -> DEGRADE (dans cet ordre de priorite) */
	*gerable = C_AUCUNE;
	if (n_invalide >= N_CONFIRM) {
		*gerable = C_CAPTEUR;
	} else if (atomic_get(&can_perdu)) {
		*gerable = C_CAN_PERDU;
	} else if (n_manquees >= PERIODES_MANQUEES_DEGRADE) {
		*gerable = C_PERIODES_MANQUEES;
	} else if (fan_ko) {
		*gerable = C_VENTIL_INEFFICACE;
	}

	/* Debut de la periode sans faute (pour T7) */
	if (*gerable == C_AUCUNE) {
		if (t_sans_faute == 0) {
			t_sans_faute = now;
		}
	} else {
		t_sans_faute = 0;
	}
}

/* ------------------------------------------------------------------ */
/* Etape 4 : re-armer l'arret manuel                                   */
/* ------------------------------------------------------------------ */

static void suivre_bouton(uint32_t now)
{
	/* Apres un rearmement, le bouton ne relance un arret qu'apres
	 * 500 ms de relachement (sinon le rebond relancait l'arret). */
	if (bouton_appuye()) {
		t_relache = 0;
		return;
	}
	if (t_relache == 0) {
		t_relache = now;
	}
	if (!atomic_get(&bouton_arme) && now - t_relache >= BOUTON_RELACHE_MS) {
		atomic_set(&bouton_arme, 1);
		journal(E_BOUTON_ARME, 1);
	}
}

/* ------------------------------------------------------------------ */
/* Etape 5 : transitions                                               */
/* ------------------------------------------------------------------ */

/* T9 : en ETAT SUR, rearmement local sur un NOUVEL appui de 3 s apres relachement */
static void essayer_rearmement(uint32_t now, uint8_t critique)
{
	if (!bouton_appuye()) {
		relache_vu = true;                  /* le bouton a ete relache */
		t_appui = 0;
	} else if (relache_vu && t_appui == 0) {
		t_appui = now;                      /* debut du nouvel appui */
	}

	bool appui_3s = t_appui != 0 && now - t_appui >= REARMEMENT_APPUI_MS;
	bool froid_5s = t_sous_37 != 0 && now - t_sous_37 >= RETOUR_NOMINAL_MS;

	if (appui_3s && froid_5s && n_invalide == 0 && critique == C_AUCUNE) {
		atomic_set(&verrou_securite, 0);
		del_set(DEL_ISOLEMENT, false);
		journal(E_REARMEMENT, 0);
		t_appui = 0;
		relache_vu = false;
		atomic_set(&bouton_arme, 0);        /* pas d'arret tant que le bouton est tenu */
		journal(E_BOUTON_ARME, 0);
		changer_mode(M_AUTOTEST, C_AUCUNE); /* T9 */
	}
}

/* Les gardes sont testees dans un ordre fixe : la premiere vraie l'emporte */
static void choisir_transition(uint32_t now, uint8_t critique, uint8_t gerable,
			       atomic_val_t demande)
{
	/* Priorite 1 : faute critique ou demande de T_SECURITE (bouton, watchdog) */
	if (mode != M_ETAT_SUR && (critique != C_AUCUNE || demande != 0)) {
		if (critique != C_AUCUNE) {
			vers_etat_sur(critique);                          /* T8 */
		} else {
			changer_mode(M_ETAT_SUR, (uint8_t)(find_lsb_set(demande) - 1)); /* T8 */
		}
		return;
	}

	/* Sinon : la garde propre au mode courant */
	switch (mode) {
	case M_INIT:
	case M_AUTOTEST:
		if (now - t_entree >= AUTOTEST_MS) {
			if (gerable != C_AUCUNE) {
				changer_mode(M_DEGRADE, gerable);         /* T3 */
			} else if (temp_connue) {
				changer_mode(M_NOMINAL, C_AUCUNE);        /* T2 */
			}
		}
		break;
	case M_NOMINAL:
		if (gerable != C_AUCUNE) {
			changer_mode(M_DEGRADE, gerable);                 /* T6 */
		} else if (n_avert >= N_CONFIRM || n_pente >= N_CONFIRM ||
			   (porte_stable && now - t_porte_ouverte > PORTE_OUVERTE_MAX_MS)) {
			changer_mode(M_AVERT, C_AUCUNE);                  /* T4 */
		}
		break;
	case M_AVERT:
		if (gerable != C_AUCUNE) {
			changer_mode(M_DEGRADE, gerable);                 /* T6 */
		} else if (t_sous_37 != 0 && now - t_sous_37 >= RETOUR_NOMINAL_MS &&
			   n_pente == 0 && !porte_stable) {
			changer_mode(M_NOMINAL, C_AUCUNE);                /* T5 */
		}
		break;
	case M_DEGRADE:
		if (t_sans_faute != 0 && now - t_sans_faute >= RETOUR_NOMINAL_MS &&
		    temp_connue && temp_x10 < SEUIL_AVERT_X10) {
			changer_mode(M_NOMINAL, C_AUCUNE);                /* T7 */
		}
		break;
	case M_ETAT_SUR:
		essayer_rearmement(now, critique);                        /* T9 */
		break;
	case M_MAINT:
		if (gerable == C_CAPTEUR) {
			changer_mode(M_DEGRADE, gerable);                 /* T6 */
		} else if (fin_maint || now - t_entree >= MAINTENANCE_MAX_MS) {
			fin_maint = false;
			changer_mode(M_AUTOTEST, C_AUCUNE);               /* T11 */
		}
		break;
	}
}

/* ------------------------------------------------------------------ */
/* Etape 6 : sorties et etat partage                                   */
/* ------------------------------------------------------------------ */

/* Commande du ventilateur selon le mode : 0 %, 50 % ou 100 % */
static uint8_t commande_mode(void)
{
	switch (mode) {
	case M_NOMINAL:
		return MAX(FAN_ARRET, force_fan);
	case M_AVERT:
		return MAX(FAN_MOYEN, force_fan);
	default:
		return FAN_MAX;   /* INIT, AUTOTEST, DEGRADE, ETAT_SUR, MAINT */
	}
}

static void appliquer_sorties(void)
{
	fan_appliquer(commande_mode());
	clignote_cpt++;
	del_mode(mode, (clignote_cpt / 5) % 2);
	if (mode == M_ETAT_SUR) {
		del_set(DEL_ISOLEMENT, true);
	}
}

/* Copie de l'etat pour les autres taches, protegee par le verrou m_etat */
static void publier_etat(const struct mesure *m, bool recue)
{
	if (etat_lock(QUI_CTL) != 0) {
		return;
	}
	etat.mode = mode;
	etat.temp_x10 = temp_x10;
	etat.qualite = recue ? m->qualite : Q_ABSENTE;
	etat.src_sim = recue ? m->src_sim : etat.src_sim;
	etat.cmd_fan = fan_commande();
	etat.porte_ouverte = porte_stable;
	etat.cause = cause_courante;
	etat.echeances_manquees = (uint16_t)atomic_get(&nb_echeances);
	etat.fautes = (uint16_t)atomic_get(&nb_fautes);
	etat.seq_etat++;
	etat_unlock(QUI_CTL);
}

/* ------------------------------------------------------------------ */
/* Un cycle complet de la machine a etats                              */
/* ------------------------------------------------------------------ */

static void un_cycle(const struct mesure *m, bool recue)
{
	uint32_t now = k_uptime_get_32();
	uint8_t critique, gerable;

	lire_temperature(m, recue, now);
	lire_porte(now);
	diag_ventilateur(now);
	traiter_commandes();
	chercher_fautes(now, &critique, &gerable);
	suivre_bouton(now);

	/* Demande deposee par T_SECURITE (bouton, watchdog) */
	atomic_val_t demande = atomic_clear(&demande_etat_sur);

	choisir_transition(now, critique, gerable, demande);
	appliquer_sorties();
	publier_etat(m, recue);
}

void t_controle(void *a, void *b, void *c)
{
	struct mesure m;

	t_entree = k_uptime_get_32();
	t_dernier_tach = t_entree;
	porte_prec = porte_stable = porte_ouverte_brut();
	journal(E_MODE, M_AUTOTEST);   /* T1 */

	while (1) {
		/* Attend la mesure suivante (au plus 2 periodes) */
		int r = k_msgq_get(&q_mesures, &m, K_MSEC(2 * T_ACQ_MS));
		uint32_t t0 = k_cycle_get_32();

		un_cycle(&m, r == 0);
		atomic_inc(&vie_ctl);                 /* signe de vie pour T_WATCHDOG */
		noter(MES_CTL, k_cycle_get_32() - t0); /* temps d'execution C */
		if (r == 0 && (k_uptime_get_32() - m.t_ms) > D_CTL_MS) {
			journal(E_ECHEANCE, MES_CTL);
		}
		s3_fin_cycle_controle();              /* vide sauf dans la version S3 */

		/* Commande "bloquer ctl" : bloque la tache 2 s (test du watchdog) */
		if (atomic_cas(&test_blocage, 2, 0)) {
			journal(E_TEST, 2);
			k_busy_wait(2000 * 1000);
		}
	}
}
