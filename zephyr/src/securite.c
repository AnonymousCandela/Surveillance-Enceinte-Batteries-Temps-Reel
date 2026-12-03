/*
 * securite.c : T_SECURITE (sporadique, Tmin = 10 ms, D = 10 ms, priorite 1 = la plus haute).
 * Reveillee par sem_securite (T_CONTROLE, T_WATCHDOG ou l'ISR du bouton).
 * Actions : ventilateur 100 %, verrou de securite, isolement, DEL rouge, marqueur D13,
 *           alarme CAN 0x080 (sans attendre, au plus 1 trame / 100 ms), demande de mode Etat sur.
 * Ne prend jamais le verrou m_etat.
 */
#include <zephyr/kernel.h>
#include "app.h"

static uint32_t t_derniere_alarme;
static uint8_t compteur_alarmes;

void t_securite(void *a, void *b, void *c)
{
	while (1) {
		k_sem_take(&sem_securite, K_FOREVER);
		uint32_t t0 = k_cycle_get_32();

		atomic_val_t causes = atomic_clear(&cause_securite);
		uint8_t cause = causes ? (uint8_t)(find_lsb_set(causes) - 1) : C_AUCUNE;

		/* 1. Protection immediate */
		atomic_set(&verrou_securite, 1);
		fan_forcer_max();
		marqueur_toggle(MQ_D13);             /* ET-03 : commande appliquee */
		uint32_t t_cmd = k_cycle_get_32();
		del_set(DEL_ISOLEMENT, true);
		del_set(DEL_ROUGE, true);
		del_set(DEL_VERTE, false);
		del_set(DEL_JAUNE, false);

		/* 2. Demande de mode pour T_CONTROLE (proprietaire du mode) */
		atomic_or(&demande_etat_sur, causes ? causes : BIT(C_AUCUNE));

		/* 3. Alarme CAN, sans attente, rappel limite a 1 trame / 100 ms */
		uint32_t now = k_uptime_get_32();

		if (now - t_derniere_alarme >= CAN_RAPPEL_ALARME_MS || compteur_alarmes == 0) {
			t_derniere_alarme = now;
			compteur_alarmes++;
			can_envoyer_alarme(cause, M_ETAT_SUR, compteur_alarmes);
		}

		noter(MES_SEC, k_cycle_get_32() - t0);
		journal(E_FAUTE, cause);

		/* ET-03 interne : 1re mesure >= 55 C -> ventilateur a 100 %, resolution 1 us */
		if (cause == C_TEMP_CRITIQUE && atomic_cas(&det_crit_valide, 1, 0)) {
			journal(E_LATENCE_US, (int32_t)k_cyc_to_us_floor32(t_cmd - cyc_det_crit));
		}

		/* 4. Tmin = 10 ms garanti par construction */
		k_sleep(K_MSEC(TMIN_SEC_MS));
	}
}
