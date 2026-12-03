/*
 * watchdog.c : T_WATCHDOG (periodique 100 ms, priorite 2).
 *  - Tache critique (T_ACQUISITION, T_CONTROLE) sans signe de vie depuis 150 ms -> Etat sur.
 *  - Toujours bloquee apres 1 s -> on cesse de nourrir le watchdog materiel (IWDG, 500 ms)
 *    -> redemarrage complet, cause journalisee au demarrage (ES-04, ES-08).
 *  - Tache non critique silencieuse 3 s -> journal (faute gerable).
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/watchdog.h>
#include "app.h"

struct suivi {
	atomic_t *vie;
	atomic_val_t prec;
	uint32_t t_dernier;
	bool critique;
	bool signale;
};

static struct suivi suivis[] = {
	{ .vie = &vie_acq, .critique = true },
	{ .vie = &vie_ctl, .critique = true },
	{ .vie = &vie_cantx, .critique = false },
	{ .vie = &vie_sup, .critique = false },
};

#if defined(CONFIG_APP_WATCHDOG_MATERIEL) && DT_HAS_ALIAS(watchdog0)
static const struct device *const wdt = DEVICE_DT_GET(DT_ALIAS(watchdog0));
static int canal_wdt = -1;

static void wdt_init(void)
{
	struct wdt_timeout_cfg cfg = {
		.window = { .min = 0, .max = WDG_HW_TIMEOUT_MS },
		.callback = NULL,
		.flags = WDT_FLAG_RESET_SOC,
	};

	if (!device_is_ready(wdt)) {
		return;
	}
	canal_wdt = wdt_install_timeout(wdt, &cfg);
	if (canal_wdt >= 0) {
		wdt_setup(wdt, WDT_OPT_PAUSE_HALTED_BY_DBG);
	}
}

static void wdt_nourrir(void)
{
	if (canal_wdt >= 0) {
		wdt_feed(wdt, canal_wdt);
	}
}
#else
static void wdt_init(void) { }
static void wdt_nourrir(void) { }
#endif

void t_watchdog(void *a, void *b, void *c)
{
	int64_t prochain = k_uptime_get();
	uint32_t now = k_uptime_get_32();

	for (int i = 0; i < ARRAY_SIZE(suivis); i++) {
		suivis[i].prec = atomic_get(suivis[i].vie);
		suivis[i].t_dernier = now;
	}
	wdt_init();

	while (1) {
		prochain += T_WDG_MS;
		uint32_t t0 = k_cycle_get_32();
		bool nourrir = true;

		now = k_uptime_get_32();
		for (int i = 0; i < ARRAY_SIZE(suivis); i++) {
			struct suivi *s = &suivis[i];
			atomic_val_t v = atomic_get(s->vie);

			if (v != s->prec) {
				s->prec = v;
				s->t_dernier = now;
				s->signale = false;
				continue;
			}
			uint32_t silence = now - s->t_dernier;

			if (s->critique && silence > WDG_CRIT_MS && !s->signale) {
				s->signale = true;
				atomic_or(&cause_securite, BIT(C_WATCHDOG));
				k_sem_give(&sem_securite);
				journal(E_FAUTE, 300 + i);
			}
			if (s->critique && silence > WDG_RESET_MS) {
				nourrir = false;   /* le watchdog materiel va redemarrer la carte */
			}
			if (!s->critique && silence > WDG_NONCRIT_MS && !s->signale) {
				s->signale = true;
				journal(E_FAUTE, 300 + i);
			}
		}
		if (nourrir) {
			wdt_nourrir();
		}
		noter(MES_WDG, k_cycle_get_32() - t0);
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}
