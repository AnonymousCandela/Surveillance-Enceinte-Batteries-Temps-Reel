/*
 * can_app.c : FDCAN1 a 500 kbit/s, ID standard 11 bits, 8 octets.
 *   T_CAN_RX (sporadique, Tmin 20 ms, priorite 5) : valide les commandes 0x100 (ES-05, ES-06).
 *   T_CAN_TX (periodique 100 ms, priorite 6)      : 0x180 etat, 0x200 mesures, 0x400 diagnostic (1 s).
 *   Alarme 0x080 envoyee par T_SECURITE via can_envoyer_alarme().
 *   Perte du CAN : etat erreur passive / bus-off du controleur, ou message de vie 0x600
 *   du second noeud absent depuis 500 ms (si CONFIG_APP_CAN_VIE_NOEUD2=y).
 *   CONFIG_APP_CAN_BOUCLE=y : boucle interne (essais sans transceiver) ; can_reel.conf la retire.
 * Tous les envois sont NON bloquants (callback fourni a can_send).
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>
#include <string.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/sys/printk.h>
#include "app.h"

#if DT_HAS_CHOSEN(zephyr_canbus)
static const struct device *const can_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));
#else
#error "Ajouter chosen { zephyr,canbus = &fdcan1; } dans app.overlay"
#endif

/* Trame recue et horodatee par la callback (contexte interruption) */
struct cmd_brute {
	uint32_t t_rx;
	uint8_t data[8];
	uint8_t dlc;
};
K_MSGQ_DEFINE(q_can_rx, sizeof(struct cmd_brute), 4, 4);

static atomic_t t_vie_noeud2;
static atomic_t vie_noeud2_vue;
static atomic_t etat_bus = ATOMIC_INIT(CAN_STATE_ERROR_ACTIVE);
static uint32_t t_derniere_cmd;
static uint8_t seq_tx_alarme, seq_tx_etat, seq_tx_mes, seq_tx_diag;

/* ---------- Callbacks (interruption : courtes) ---------- */
static void tx_fait(const struct device *dev, int erreur, void *user)
{
	if (erreur) {
		atomic_inc(&can_erreurs_tx);
	}
}

static void rx_commande(const struct device *dev, struct can_frame *f, void *user)
{
	uint32_t now = k_uptime_get_32();
	struct cmd_brute c = { .t_rx = now, .dlc = f->dlc };

	/* Tmin = 20 ms garanti ici : une commande trop rapprochee est rejetee */
	if (now - t_derniere_cmd < TMIN_CANRX_MS) {
		atomic_inc(&cmd_rejetees);
		return;
	}
	t_derniere_cmd = now;
	memcpy(c.data, f->data, MIN(f->dlc, 8));
	if (k_msgq_put(&q_can_rx, &c, K_NO_WAIT) != 0) {
		atomic_inc(&files_pleines);
	}
}

static void rx_vie_noeud2(const struct device *dev, struct can_frame *f, void *user)
{
	atomic_set(&t_vie_noeud2, (atomic_val_t)k_uptime_get_32());
	atomic_set(&vie_noeud2_vue, 1);
}

static void changement_etat(const struct device *dev, enum can_state s,
			    struct can_bus_err_cnt cpt, void *user)
{
	atomic_set(&etat_bus, s);
}

static int envoyer(uint32_t id, const uint8_t data[8])
{
	struct can_frame f = { .id = id, .dlc = 8, .flags = 0 };

	memcpy(f.data, data, 8);
	return can_send(can_dev, &f, K_NO_WAIT, tx_fait, NULL);
}

static void ajouter_filtre(uint32_t id, can_rx_callback_t cb)
{
	struct can_filter flt = {
		.id = id,
		.mask = CAN_STD_ID_MASK,
		.flags = 0,
	};
	int r = can_add_rx_filter(can_dev, cb, NULL, &flt);

	if (r < 0) {
		printk("ERREUR: filtre CAN 0x%03x (%d)\n", id, r);
	}
}

int can_app_init(void)
{
	if (!device_is_ready(can_dev)) {
		printk("ERREUR: controleur CAN non pret\n");
		atomic_set(&can_perdu, 1);
		return -ENODEV;
	}
	can_set_state_change_callback(can_dev, changement_etat, NULL);
	ajouter_filtre(CAN_ID_COMMANDE, rx_commande);
	ajouter_filtre(CAN_ID_VIE_NOEUD2, rx_vie_noeud2);
#ifdef CONFIG_APP_CAN_BOUCLE
	/* Sans materiel CAN : le controleur se relit lui-meme. Pas d'erreur de bus,
	 * donc pas de passage en DEGRADE a cause du CAN. Test logiciel seulement. */
	if (can_set_mode(can_dev, CAN_MODE_LOOPBACK) == 0) {
		printk("CAN en boucle interne (sans transceiver)\n");
	} else {
		printk("ERREUR: mode boucle CAN refuse\n");
	}
#endif
	int r = can_start(can_dev);

	if (r) {
		printk("ERREUR: can_start (%d)\n", r);
		atomic_set(&can_perdu, 1);
	}
	return r;
}

void can_envoyer_alarme(uint8_t cause, uint8_t mode, uint8_t compteur)
{
	uint8_t d[8] = { 0 };
	uint32_t t = k_uptime_get_32();

	d[0] = cause;
	d[1] = mode;
	d[2] = compteur;
	d[3] = seq_tx_alarme++;
	sys_put_le32(t, &d[4]);
	if (envoyer(CAN_ID_ALARME, d) != 0) {
		atomic_inc(&can_erreurs_tx);
	}
}

/* ---------- T_CAN_RX ---------- */
static bool seq_valide(uint8_t seq)
{
	static bool premiere = true;
	static uint8_t derniere;
	uint8_t ecart = (uint8_t)(seq - derniere);

	if (premiere || (ecart >= 1 && ecart <= 3)) {
		premiere = false;
		derniere = seq;
		return true;
	}
	return false;
}

void t_can_rx(void *a, void *b, void *c)
{
	struct cmd_brute brute;
	struct etat_systeme e;

	while (1) {
		k_msgq_get(&q_can_rx, &brute, K_FOREVER);
		uint32_t t0 = k_cycle_get_32();
		int rejet = 0;   /* 0 = acceptee, sinon code de rejet */
		uint8_t type = brute.data[0], valeur = brute.data[1], seq = brute.data[2];

		etat_copier(&e, QUI_CANRX);

		/* Regles de validation d'une commande 0x100 (codes de rejet 1 a 6) */
		if (brute.dlc < 3) {
			rejet = 1;                                    /* trame trop courte */
		} else if (type < CMD_FORCER_VENTIL || type > CMD_MAINTENANCE) {
			rejet = 2;                                    /* type inconnu */
		} else if (type == CMD_FORCER_VENTIL && valeur != 0 && valeur != 50 && valeur != 100) {
			rejet = 3;                                    /* valeur hors plage */
		} else if (type == CMD_MAINTENANCE && valeur > 1) {
			rejet = 3;
		} else if (e.mode == M_DEGRADE || e.mode == M_ETAT_SUR || e.mode == M_INIT ||
			   e.mode == M_AUTOTEST) {
			rejet = 4;                                    /* interdite dans ce mode */
		} else if (k_uptime_get_32() - brute.t_rx > CAN_AGE_MAX_MS) {
			rejet = 5;                                    /* perimee */
		} else if (!seq_valide(seq)) {
			rejet = 6;                                    /* sequence incoherente */
		}

		if (rejet) {
			atomic_inc(&cmd_rejetees);
			journal(E_CMD_REJET, rejet);
		} else {
			struct commande cmd = { .type = type, .valeur = valeur, .seq = seq };

			if (k_msgq_put(&q_cmd, &cmd, K_NO_WAIT) != 0) {
				atomic_inc(&files_pleines);
			}
		}
		noter(MES_CANRX, k_cycle_get_32() - t0);
	}
}

/* ---------- T_CAN_TX ---------- */
static void surveiller_bus(uint32_t now)
{
	static enum can_state prec = CAN_STATE_ERROR_ACTIVE;
	enum can_state s = (enum can_state)atomic_get(&etat_bus);
	bool perdu = (s == CAN_STATE_ERROR_PASSIVE || s == CAN_STATE_BUS_OFF ||
		      s == CAN_STATE_STOPPED);

	if (IS_ENABLED(CONFIG_APP_CAN_VIE_NOEUD2) && !IS_ENABLED(CONFIG_APP_CAN_BOUCLE)) {
		if (!atomic_get(&vie_noeud2_vue) ||
		    now - (uint32_t)atomic_get(&t_vie_noeud2) > CAN_HB_PERTE_MS) {
			perdu = true;
		}
	}
	if (s != prec) {
		journal(E_CAN_ETAT, s);
		prec = s;
	}
	if ((atomic_get(&can_perdu) != 0) != perdu) {
		atomic_set(&can_perdu, perdu ? 1 : 0);
		journal(E_CAN_ETAT, perdu ? 100 : 101);   /* 100 = CAN perdu, 101 = CAN retrouve */
	}
}

void t_can_tx(void *a, void *b, void *c)
{
	int64_t prochain = k_uptime_get();
	struct etat_systeme e;
	uint8_t d[8];
	int cycle = 0;

	while (1) {
		int64_t liberation = prochain;

		prochain += T_CANTX_MS;
		uint32_t t0 = k_cycle_get_32();
		uint32_t now = k_uptime_get_32();

		surveiller_bus(now);
		etat_copier(&e, QUI_CANTX);

		/* 0x180 : etat */
		uint8_t sante = SANTE_WDG_OK;

		sante |= (e.qualite == Q_VALIDE) ? SANTE_CAPTEUR_OK : 0;
		sante |= atomic_get(&can_perdu) ? 0 : SANTE_CAN_OK;
		sante |= atomic_get(&linux_absent) ? 0 : SANTE_LINUX_OK;
		sante |= (e.cause == C_VENTIL_INEFFICACE) ? 0 : SANTE_VENTIL_OK;
		memset(d, 0, 8);
		d[0] = e.mode;
		d[1] = sante;
		sys_put_le16(e.echeances_manquees, &d[2]);
		sys_put_le16(e.fautes, &d[4]);
		d[6] = seq_tx_etat++;
		d[7] = (uint8_t)atomic_get(&verrou_securite);
		envoyer(CAN_ID_ETAT, d);

		/* 0x200 : mesures */
		memset(d, 0, 8);
		sys_put_le16((uint16_t)e.temp_x10, &d[0]);
		d[2] = e.qualite;
		d[3] = e.src_sim;
		d[4] = e.porte_ouverte;
		d[5] = e.cmd_fan;
		d[6] = seq_tx_mes++;
		envoyer(CAN_ID_MESURES, d);

		/* 0x400 : diagnostic, toutes les secondes */
		if (++cycle >= 10) {
			cycle = 0;
			memset(d, 0, 8);
			d[0] = 0;   /* charge CPU : a completer avec thread_analyzer si besoin */
			sys_put_le16((uint16_t)atomic_get(&cmd_rejetees), &d[2]);
			sys_put_le16((uint16_t)atomic_get(&can_erreurs_tx), &d[4]);
			d[6] = (uint8_t)atomic_get(&files_pleines);
			d[7] = seq_tx_diag++;
			envoyer(CAN_ID_DIAG, d);
		}

		atomic_inc(&vie_cantx);
		noter(MES_CANTX, k_cycle_get_32() - t0);
		if (k_uptime_get() - liberation > T_CANTX_MS) {
			journal(E_ECHEANCE, MES_CANTX);
		}
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}
