/*
 * main.c : mode INITIALISATION.
 *  1. Ventilateur a 100 % (deja le cas grace a la resistance de 2,2 kOhm cote D6).
 *  2. Lecture et journalisation de la cause du dernier redemarrage (ES-08).
 *  3. Initialisation ADC, PWM, GPIO, CAN, lien Linux.
 *  4. Demarrage des taches dans l'ordre ; T_CONTROLE commence en AUTOTEST (transition T1).
 */
#include <zephyr/kernel.h>
#include <zephyr/drivers/hwinfo.h>
#include <zephyr/sys/printk.h>
#include "app.h"

extern void t_securite(void *, void *, void *);
extern void t_watchdog(void *, void *, void *);
extern void t_acquisition(void *, void *, void *);
extern void t_controle(void *, void *, void *);
extern void t_can_rx(void *, void *, void *);
extern void t_can_tx(void *, void *, void *);
extern void t_supervision(void *, void *, void *);
extern void t_journal(void *, void *, void *);

/* Creees inactives (delai SYS_FOREVER_MS), demarrees par main() apres l'initialisation */
K_THREAD_DEFINE(id_sec, PILE_SEC, t_securite, NULL, NULL, NULL, PRIO_SEC, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_wdg, PILE_WDG, t_watchdog, NULL, NULL, NULL, PRIO_WDG, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_acq, PILE_ACQ, t_acquisition, NULL, NULL, NULL, PRIO_ACQ, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_ctl, PILE_CTL, t_controle, NULL, NULL, NULL, PRIO_CTL, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_crx, PILE_CANRX, t_can_rx, NULL, NULL, NULL, PRIO_CANRX, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_ctx, PILE_CANTX, t_can_tx, NULL, NULL, NULL, PRIO_CANTX, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_sup, PILE_SUP, t_supervision, NULL, NULL, NULL, PRIO_SUP, 0, SYS_FOREVER_MS);
K_THREAD_DEFINE(id_jou, PILE_JOU, t_journal, NULL, NULL, NULL, PRIO_JOU, 0, SYS_FOREVER_MS);

static void cause_redemarrage(void)
{
	uint32_t cause = 0;

	if (hwinfo_get_reset_cause(&cause) == 0) {
		journal(E_RESET_CAUSE, (int32_t)cause);
		printk("Cause du redemarrage : 0x%08x%s\n", cause,
		       (cause & RESET_WATCHDOG) ? " (WATCHDOG)" : "");
		hwinfo_clear_reset_cause();
	}
}

int main(void)
{
	printk("\nGEN1483 - Variante 1 - configuration %s\n", config_nom());
	del_mode(M_INIT, false);

	materiel_init();          /* le ventilateur est mis a 100 % en premier */
	del_mode(M_INIT, false);
	cause_redemarrage();
	can_app_init();
	supervision_init();
	journal(E_DEMARRAGE, 0);

	k_thread_name_set(id_sec, "T_SECURITE");
	k_thread_name_set(id_wdg, "T_WATCHDOG");
	k_thread_name_set(id_acq, "T_ACQUISITION");
	k_thread_name_set(id_ctl, "T_CONTROLE");
	k_thread_name_set(id_crx, "T_CAN_RX");
	k_thread_name_set(id_ctx, "T_CAN_TX");
	k_thread_name_set(id_sup, "T_SUPERVISION");
	k_thread_name_set(id_jou, "T_JOURNAL");

	k_thread_start(id_sec);
	k_thread_start(id_jou);
	k_thread_start(id_ctl);      /* attend la premiere mesure, mode AUTOTEST (T1) */
	k_thread_start(id_acq);
	k_thread_start(id_crx);
	k_thread_start(id_ctx);
	k_thread_start(id_sup);
	k_thread_start(id_wdg);      /* en dernier : toutes les taches surveillees tournent */

	printk("Taches demarrees. Tapez 'help' pour les commandes.\n");
	return 0;
}
