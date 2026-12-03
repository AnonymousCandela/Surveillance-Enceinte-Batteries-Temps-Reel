/*
 * acquisition.c : T_ACQUISITION (periodique 50 ms, D = 20 ms, priorite 3).
 * Lit A0 (MES) ou A1 (SIM), convertit au format TMP36, valide (plage + saut),
 * depose la mesure dans q_mesures sans attendre (EF-01, EF-02, ET-01).
 */
#include <zephyr/kernel.h>
#include <stdlib.h>
#include "app.h"

static int16_t dernier_valide_x10;
static bool a_une_valeur;
static bool saut_en_attente;
static int16_t valeur_saut_x10;

static struct mesure lire_et_valider(uint8_t seq)
{
	struct mesure m = { .t_ms = k_uptime_get_32(), .seq = seq };
	int32_t mv;
	bool sim = atomic_get(&src_sim) != 0;

	m.src_sim = sim ? 1 : 0;
	if (adc_lire_mv(sim, &mv) != 0) {
		m.qualite = Q_ABSENTE;
		m.temp_x10 = dernier_valide_x10;
		return m;
	}
	m.brut_x10 = (int16_t)(mv - TMP36_OFFSET_MV);

	/* 1. Plage -20 a 100 C (capteur debranche : 0 V -> -50 C -> hors plage) */
	if (m.brut_x10 < PLAGE_MIN_X10 || m.brut_x10 > PLAGE_MAX_X10) {
		m.qualite = Q_HORS_PLAGE;
		m.temp_x10 = dernier_valide_x10;
		saut_en_attente = false;
		return m;
	}

	/* 2. Saut > 5 C : accepte seulement s'il est confirme a la mesure suivante */
	if (a_une_valeur && abs(m.brut_x10 - dernier_valide_x10) > SAUT_MAX_X10) {
		if (saut_en_attente && abs(m.brut_x10 - valeur_saut_x10) <= SAUT_CONFIRM_X10) {
			saut_en_attente = false;      /* saut confirme : c'est reel */
		} else {
			saut_en_attente = true;       /* premier echantillon suspect */
			valeur_saut_x10 = m.brut_x10;
			m.qualite = Q_SAUT;
			m.temp_x10 = dernier_valide_x10;
			return m;
		}
	} else {
		saut_en_attente = false;
	}

	m.qualite = Q_VALIDE;
	m.temp_x10 = m.brut_x10;
	dernier_valide_x10 = m.brut_x10;
	a_une_valeur = true;
	return m;
}

void t_acquisition(void *a, void *b, void *c)
{
	int64_t prochain = k_uptime_get();
	uint8_t seq = 0;

	while (1) {
		int64_t liberation = prochain;

		prochain += T_ACQ_MS;
		uint32_t t0 = k_cycle_get_32();

		struct mesure m = lire_et_valider(seq++);

		/* LATENCE_US : on note l'instant (en cycles) de la 1re lecture >= 55 C.
		 * T_SECURITE calcule ensuite le temps jusqu'a la commande a 100 %. */
		if (m.qualite == Q_VALIDE || m.qualite == Q_SAUT) {
			if (m.brut_x10 >= SEUIL_CRIT_X10) {
				if (!atomic_get(&det_crit_valide)) {
					cyc_det_crit = t0;
					atomic_set(&det_crit_valide, 1);
				}
			} else if (m.qualite == Q_VALIDE) {
				atomic_set(&det_crit_valide, 0);
			}
		}

		if (m.qualite == Q_SAUT) {
			journal(E_SAUT, m.brut_x10);
		}
		if (k_msgq_put(&q_mesures, &m, K_NO_WAIT) != 0) {
			atomic_inc(&files_pleines);
		}
		atomic_inc(&vie_acq);
		noter(MES_ACQ, k_cycle_get_32() - t0);

		/* Detection d'echeance manquee (ET-06) */
		if (k_uptime_get() - liberation > D_ACQ_MS) {
			journal(E_ECHEANCE, MES_ACQ);
		}

		/* Scenario S6 : blocage volontaire commande depuis le shell */
		if (atomic_cas(&test_blocage, 1, 0)) {
			journal(E_TEST, 1);
			k_busy_wait(2000 * 1000);   /* bloque 2 s sans rendre la main */
		}
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}
