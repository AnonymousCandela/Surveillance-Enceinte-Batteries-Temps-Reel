/*
 * mesures.c : enregistre les 100 premieres valeurs de C (temps d'execution) et de B
 * (temps de blocage sur m_etat) de chaque tache, sans rien afficher pendant la mesure.
 *
 * Commandes shell :
 *   mesures dump      -> affiche tout en CSV : type,id,config,i,cycles,ns
 *   mesures resume    -> min / moyenne / max par mesure
 *   mesures reset     -> recommence une campagne
 *   mesures cout      -> cout de la mesure elle-meme (deux k_cycle_get_32 de suite)
 */
#include <zephyr/kernel.h>
#include <zephyr/shell/shell.h>
#include "app.h"

#define N_MES 100

static uint32_t tab[NB_MESURES][N_MES];
static atomic_t idx[NB_MESURES];

static const char *const noms[NB_MESURES] = {
	[MES_SEC] = "C,T_SECURITE", [MES_WDG] = "C,T_WATCHDOG", [MES_ACQ] = "C,T_ACQUISITION",
	[MES_CTL] = "C,T_CONTROLE", [MES_CANRX] = "C,T_CAN_RX", [MES_CANTX] = "C,T_CAN_TX",
	[MES_SUP] = "C,T_SUPERVISION", [MES_JOU] = "C,T_JOURNAL", [MES_CHARGE] = "C,T_CHARGE",
	[B_CTL] = "B,T_CONTROLE", [B_CANRX] = "B,T_CAN_RX", [B_CANTX] = "B,T_CAN_TX",
	[B_SUP] = "B,T_SUPERVISION", [CS_SUP] = "CS,T_SUPERVISION", [CS_CTL] = "CS,T_CONTROLE",
};

void noter(enum id_mesure id, uint32_t cycles)
{
	atomic_val_t i = atomic_inc(&idx[id]);

	if (i < N_MES) {
		tab[id][i] = cycles;
	}
}

const char *config_nom(void)
{
#if defined(CONFIG_APP_S3_SANS_HERITAGE)
	return "S3_SANS_HERITAGE";
#elif defined(CONFIG_APP_TEST_S3)
	return "S3_AVEC_HERITAGE";
#elif defined(CONFIG_APP_CHARGE)
	return "CFG1";
#else
	return "CFG0";
#endif
}

static uint32_t ns(uint32_t cyc)
{
	return (uint32_t)k_cyc_to_ns_floor64(cyc);
}

static int cmd_dump(const struct shell *sh, size_t argc, char **argv)
{
	shell_print(sh, "type,tache,config,i,cycles,ns");
	for (int id = 0; id < NB_MESURES; id++) {
		int n = MIN((int)atomic_get(&idx[id]), N_MES);

		for (int i = 0; i < n; i++) {
			shell_print(sh, "%s,%s,%d,%u,%u", noms[id], config_nom(), i, tab[id][i],
				    ns(tab[id][i]));
			k_msleep(2);   /* laisse le temps a RTT de vider son tampon (aucune perte) */
		}
	}
	shell_print(sh, "FIN");
	return 0;
}

static int cmd_resume(const struct shell *sh, size_t argc, char **argv)
{
	shell_print(sh, "mesure,config,n,min_ns,moy_ns,max_ns");
	for (int id = 0; id < NB_MESURES; id++) {
		int n = MIN((int)atomic_get(&idx[id]), N_MES);
		uint64_t s = 0;
		uint32_t mn = UINT32_MAX, mx = 0;

		if (n == 0) {
			continue;
		}
		for (int i = 0; i < n; i++) {
			s += tab[id][i];
			mn = MIN(mn, tab[id][i]);
			mx = MAX(mx, tab[id][i]);
		}
		shell_print(sh, "%s,%s,%d,%u,%u,%u", noms[id], config_nom(), n, ns(mn),
			    ns((uint32_t)(s / n)), ns(mx));
	}
	return 0;
}

static int cmd_reset(const struct shell *sh, size_t argc, char **argv)
{
	for (int id = 0; id < NB_MESURES; id++) {
		atomic_set(&idx[id], 0);
	}
	shell_print(sh, "Campagne remise a zero (%s)", config_nom());
	return 0;
}

static int cmd_cout(const struct shell *sh, size_t argc, char **argv)
{
	uint32_t mx = 0;

	for (int i = 0; i < N_MES; i++) {
		uint32_t a = k_cycle_get_32();
		uint32_t d = k_cycle_get_32() - a;

		mx = MAX(mx, d);
	}
	shell_print(sh, "cout_mesure_max,%u cycles,%u ns", mx, ns(mx));
	return 0;
}

SHELL_STATIC_SUBCMD_SET_CREATE(sub_mesures,
	SHELL_CMD(dump, NULL, "Afficher toutes les mesures en CSV", cmd_dump),
	SHELL_CMD(resume, NULL, "Min / moyenne / max par mesure", cmd_resume),
	SHELL_CMD(reset, NULL, "Recommencer une campagne", cmd_reset),
	SHELL_CMD(cout, NULL, "Cout de la mesure elle-meme", cmd_cout),
	SHELL_SUBCMD_SET_END);
SHELL_CMD_REGISTER(mesures, &sub_mesures, "Mesures de C et B", NULL);
