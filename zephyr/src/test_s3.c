/*
 * test_s3.c : scenario S3 (inversion de priorite). Compile SEULEMENT si CONFIG_APP_TEST_S3=y.
 * La version nominale ne contient aucune ligne de ce fichier.
 *
 * Deroulement d'un essai (1 essai par seconde) :
 *  1. A la fin d'un cycle, T_CONTROLE donne sem_s3_go (crochet s3_fin_cycle_controle).
 *  2. T_S3_BAS (priorite 8, meme role que T_SUPERVISION) attend 40 ms, prend le verrou
 *     m_etat (A3 = 1), puis donne sem_charge a T_CHARGE.
 *  3. T_CHARGE (priorite 7) preempte aussitot T_S3_BAS et tourne 25 ms.
 *  4. Vers 50 ms, T_CONTROLE (priorite 4) demande le verrou (A2 = 1) :
 *       - sans heritage (k_sem) : il attend la fin de T_CHARGE  -> A2 large (~15 a 25 ms)
 *       - avec heritage (k_mutex) : T_S3_BAS herite de la priorite 4 et rend vite -> A2 tres court
 * Le blocage B de T_CONTROLE est aussi enregistre (mesures dump, ligne B,T_CONTROLE).
 */
#include <zephyr/kernel.h>
#include "app.h"

#define S3_ATTENTE_MS   40
#define S3_CHARGE_US    25000
#define S3_TOUS_LES     20      /* 1 essai toutes les 20 periodes (1 s) */

K_SEM_DEFINE(sem_s3_go, 0, 1);
K_SEM_DEFINE(sem_charge, 0, 1);

void s3_fin_cycle_controle(void)
{
	static int n;

	if (++n >= S3_TOUS_LES) {
		n = 0;
		k_sem_give(&sem_s3_go);
	}
}

static void t_s3_bas(void *a, void *b, void *c)
{
	while (1) {
		k_sem_take(&sem_s3_go, K_FOREVER);
		k_sleep(K_MSEC(S3_ATTENTE_MS));
		if (etat_lock(QUI_S3_BAS) == 0) {
			volatile uint8_t copie = etat.mode;   /* courte section critique, comme T_SUPERVISION */

			ARG_UNUSED(copie);
			k_sem_give(&sem_charge);              /* T_CHARGE preempte ici */
			etat_unlock(QUI_S3_BAS);
		}
	}
}

static void t_charge_s3(void *a, void *b, void *c)
{
	while (1) {
		k_sem_take(&sem_charge, K_FOREVER);
		uint32_t t0 = k_cycle_get_32();

		k_busy_wait(S3_CHARGE_US);
		noter(MES_CHARGE, k_cycle_get_32() - t0);
	}
}

K_THREAD_DEFINE(id_s3_bas, PILE_SUP, t_s3_bas, NULL, NULL, NULL, PRIO_SUP, 0, 1000);
K_THREAD_DEFINE(id_charge_s3, PILE_CHARGE, t_charge_s3, NULL, NULL, NULL, PRIO_CHARGE, 0, 1000);
