/*
 * charge.c : T_CHARGE pour la configuration CFG-1 (compile seulement si CONFIG_APP_CHARGE=y).
 * Periodique 50 ms, occupe le processeur 25 ms (50 % de charge), priorite 7 :
 * plus basse que toutes les taches critiques (ET-08, scenario S2).
 */
#include <zephyr/kernel.h>
#include "app.h"

#define CHARGE_US 25000

static void t_charge(void *a, void *b, void *c)
{
	int64_t prochain = k_uptime_get();

	while (1) {
		prochain += T_ACQ_MS;
		uint32_t t0 = k_cycle_get_32();

		k_busy_wait(CHARGE_US);
		noter(MES_CHARGE, k_cycle_get_32() - t0);
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}

K_THREAD_DEFINE(id_charge, PILE_CHARGE, t_charge, NULL, NULL, NULL, PRIO_CHARGE, 0, 1000);
