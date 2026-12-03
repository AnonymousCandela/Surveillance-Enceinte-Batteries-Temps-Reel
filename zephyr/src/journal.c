/*
 * journal.c : T_JOURNAL (priorite 9, apériodique, vide q_journal au plus 1 fois / 100 ms).
 * Toute tache peut appeler journal() : depot SANS attente (si la file est pleine,
 * l'evenement est perdu et compte dans files_pleines).
 * Format console : J,<temps ms>,<evenement>,<valeur>
 */
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include "app.h"

struct evt {
	uint32_t t_ms;
	int32_t val;
	uint8_t code;
};

K_MSGQ_DEFINE(q_journal, sizeof(struct evt), 32, 4);

atomic_t nb_echeances;
atomic_t nb_fautes;

void journal(enum evt_code code, int32_t val)
{
	struct evt e = { .t_ms = k_uptime_get_32(), .val = val, .code = (uint8_t)code };

	if (code == E_ECHEANCE) {
		atomic_inc(&nb_echeances);
	} else if (code == E_FAUTE) {
		atomic_inc(&nb_fautes);
	}

	if (k_msgq_put(&q_journal, &e, K_NO_WAIT) != 0) {
		atomic_inc(&files_pleines);
	}
}

static const char *nom(uint8_t c)
{
	switch (c) {
	case E_DEMARRAGE: return "DEMARRAGE";
	case E_RESET_CAUSE: return "CAUSE_RESET";
	case E_MODE: return "MODE";
	case E_FAUTE: return "FAUTE";
	case E_ECHEANCE: return "ECHEANCE_MANQUEE";
	case E_CMD_OK: return "COMMANDE_OK";
	case E_CMD_REJET: return "COMMANDE_REJETEE";
	case E_CAN_ETAT: return "CAN_ETAT";
	case E_LINUX: return "LINUX";
	case E_PORTE: return "PORTE";
	case E_REARMEMENT: return "REARMEMENT";
	case E_FILE_PLEINE: return "FILE_PLEINE";
	case E_SAUT: return "SAUT";
	case E_TEST: return "TEST";
	case E_BOUTON_ARME: return "BOUTON_ARME";
	case E_LATENCE_US: return "LATENCE_US";
	default: return "?";
	}
}

void t_journal(void *a, void *b, void *c)
{
	struct evt e;
	int64_t prochain = k_uptime_get();

	while (1) {
		prochain += T_JOU_MS;
		uint32_t t0 = k_cycle_get_32();
		int n = 0;

		while (k_msgq_get(&q_journal, &e, K_NO_WAIT) == 0) {
			printk("J,%u,%s,%d\n", e.t_ms, nom(e.code), e.val);
			n++;
		}
		if (n) {
			noter(MES_JOU, k_cycle_get_32() - t0);
		}
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}
