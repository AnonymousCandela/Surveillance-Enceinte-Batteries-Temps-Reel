/*
 * etat.c : objets IPC, etat partage et verrou m_etat (avec marqueurs pour S3).
 *
 * Version nominale : k_mutex (heritage de priorite).
 * Version de test S3 sans heritage (CONFIG_APP_S3_SANS_HERITAGE) : k_sem binaire.
 * Les marqueurs A2 / A3 et la mesure de B sont presents dans TOUTES les versions.
 */
#include <zephyr/kernel.h>
#include "app.h"

K_MSGQ_DEFINE(q_mesures, sizeof(struct mesure), 4, 4);
K_MSGQ_DEFINE(q_cmd, sizeof(struct commande), 4, 4);
/* q_journal est definie dans journal.c */
K_SEM_DEFINE(sem_securite, 0, 1);

struct etat_systeme etat = { .mode = M_INIT };

atomic_t verrou_securite;
atomic_t demande_etat_sur;
atomic_t cause_securite;
atomic_t bouton_arme = ATOMIC_INIT(1);
atomic_t det_crit_valide;
volatile uint32_t cyc_det_crit;
atomic_t vie_acq, vie_ctl, vie_cantx, vie_sup;
atomic_t tach_impulsions;
atomic_t can_perdu;
atomic_t linux_absent = ATOMIC_INIT(1);
atomic_t src_sim = ATOMIC_INIT(IS_ENABLED(CONFIG_APP_SOURCE_SIM) ? 1 : 0);
atomic_t cmd_rejetees;
atomic_t can_erreurs_tx;
atomic_t files_pleines;
atomic_t test_blocage;

#ifdef CONFIG_APP_S3_SANS_HERITAGE
K_SEM_DEFINE(s_etat, 1, 1);
#define VERROU_PRENDRE(t) k_sem_take(&s_etat, (t))
#define VERROU_RENDRE()   k_sem_give(&s_etat)
#else
K_MUTEX_DEFINE(m_etat);
#define VERROU_PRENDRE(t) k_mutex_lock(&m_etat, (t))
#define VERROU_RENDRE()   k_mutex_unlock(&m_etat)
#endif

static const enum id_mesure b_id[] = {
	[QUI_CTL] = B_CTL, [QUI_CANRX] = B_CANRX, [QUI_CANTX] = B_CANTX,
	[QUI_SUP] = B_SUP, [QUI_S3_BAS] = B_SUP,
};

static uint32_t debut_cs[QUI_S3_BAS + 1];

int etat_lock(enum qui_verrou qui)
{
	uint32_t a;
	int r;

	if (qui == QUI_CTL) {
		marqueur_set(MQ_A2, true);   /* A2 = 1 : T_CONTROLE demande le verrou */
	}
	a = k_cycle_get_32();
	r = VERROU_PRENDRE(K_MSEC(CONFIG_APP_LOCK_TIMEOUT_MS));
	noter(b_id[qui], k_cycle_get_32() - a);       /* B mesure */
	if (qui == QUI_CTL) {
		marqueur_set(MQ_A2, false);  /* A2 = 0 : verrou obtenu (ou abandon) */
	}
	if (r) {
		/* Attente bornee depassee : on compte et on continue sans etat partage */
		journal(E_FAUTE, 100 + qui);
		return r;
	}
	if (qui == QUI_SUP || qui == QUI_S3_BAS) {
		marqueur_set(MQ_A3, true);   /* A3 = 1 : tache basse priorite tient le verrou */
	}
	debut_cs[qui] = k_cycle_get_32();
	return 0;
}

void etat_unlock(enum qui_verrou qui)
{
	uint32_t cs = k_cycle_get_32() - debut_cs[qui];

	if (qui == QUI_SUP || qui == QUI_S3_BAS) {
		marqueur_set(MQ_A3, false);
		noter(CS_SUP, cs);
	} else if (qui == QUI_CTL) {
		noter(CS_CTL, cs);
	}
	VERROU_RENDRE();
}

void etat_copier(struct etat_systeme *dst, enum qui_verrou qui)
{
	if (etat_lock(qui) == 0) {
		*dst = etat;
		etat_unlock(qui);
	}
}

const char *mode_nom(enum mode m)
{
	static const char *const n[] = {
		"INIT", "AUTOTEST", "NOMINAL", "AVERTISSEMENT", "DEGRADE", "ETAT_SUR", "MAINTENANCE",
	};
	return (m <= M_MAINT) ? n[m] : "?";
}
