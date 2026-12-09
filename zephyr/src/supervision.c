/*
 * supervision.c : T_SUPERVISION (periodique 1000 ms, priorite 8) + commandes shell de test.
 *
 * Lien MCU-Linux (CONFIG_APP_LIEN_LINUX=y) : UART interne lpuart1, envoi NON bloquant
 * d'une ligne d'etat par seconde ; tout octet recu de Linux compte comme message de vie.
 * Sans message de Linux pendant 2 s -> LINUX_ABSENT (le mode de protection ne change pas).
 *
 * Format envoye a Linux : S,<ms>,<mode>,<temp_x10>,<qualite>,<src>,<fan>,<porte>,<can_ok>,<ech>,<fautes>
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/sys/ring_buffer.h>
#include <zephyr/shell/shell.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "app.h"

static atomic_t t_dernier_octet_linux;

#if defined(CONFIG_APP_LIEN_LINUX) && DT_NODE_HAS_STATUS(DT_NODELABEL(lpuart1), okay)
static const struct device *const uart_linux = DEVICE_DT_GET(DT_NODELABEL(lpuart1));
RING_BUF_DECLARE(rb_tx, 512);

static void uart_isr(const struct device *dev, void *user)
{
	uint8_t tmp[32];

	uart_irq_update(dev);   /* une fois par interruption, avant les tests ci-dessous */

	if (uart_irq_rx_ready(dev)) {
		if (uart_fifo_read(dev, tmp, sizeof(tmp)) > 0) {
			atomic_set(&t_dernier_octet_linux, (atomic_val_t)k_uptime_get_32());
		}
	}
	if (uart_irq_tx_ready(dev)) {
		uint8_t *p;
		uint32_t n = ring_buf_get_claim(&rb_tx, &p, 32);

		if (n == 0) {
			uart_irq_tx_disable(dev);
		} else {
			int env = uart_fifo_fill(dev, p, n);

			ring_buf_get_finish(&rb_tx, env > 0 ? env : 0);
		}
	}
}

int supervision_init(void)
{
	if (!device_is_ready(uart_linux)) {
		return -ENODEV;
	}
	uart_irq_callback_user_data_set(uart_linux, uart_isr, NULL);
	uart_irq_rx_enable(uart_linux);
	return 0;
}

static void envoyer_linux(const char *ligne, size_t n)
{
	/* Tampon plein : la ligne est abandonnee et comptee, jamais d'attente */
	if (ring_buf_space_get(&rb_tx) < n) {
		atomic_inc(&files_pleines);
		return;
	}
	ring_buf_put(&rb_tx, (const uint8_t *)ligne, n);
	uart_irq_tx_enable(uart_linux);
}
#else
int supervision_init(void)
{
	return 0;
}

static void envoyer_linux(const char *ligne, size_t n)
{
	ARG_UNUSED(ligne);
	ARG_UNUSED(n);
}
#endif

void t_supervision(void *a, void *b, void *c)
{
	int64_t prochain = k_uptime_get();
	struct etat_systeme e;
	char ligne[96];
	bool absent_prec = true;

	while (1) {
		prochain += T_SUP_MS;
		uint32_t t0 = k_cycle_get_32();
		uint32_t now = k_uptime_get_32();

		etat_copier(&e, QUI_SUP);

		int n = snprintf(ligne, sizeof(ligne), "S,%u,%s,%d,%u,%s,%u,%u,%u,%u,%u\n", now,
				 mode_nom(e.mode), e.temp_x10, e.qualite, e.src_sim ? "SIM" : "MES",
				 e.cmd_fan, e.porte_ouverte, atomic_get(&can_perdu) ? 0 : 1,
				 e.echeances_manquees, e.fautes);

		if (n > 0) {
			envoyer_linux(ligne, MIN((size_t)n, sizeof(ligne) - 1));
		}

		bool absent = (now - (uint32_t)atomic_get(&t_dernier_octet_linux)) > LINUX_PERTE_MS ||
			      atomic_get(&t_dernier_octet_linux) == 0;

		atomic_set(&linux_absent, absent ? 1 : 0);
		if (absent != absent_prec) {
			journal(E_LINUX, absent ? 0 : 1);   /* 0 = LINUX_ABSENT, 1 = Linux present */
			absent_prec = absent;
		}

		atomic_inc(&vie_sup);
		noter(MES_SUP, k_cycle_get_32() - t0);
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
	}
}

/* ---------------- Commandes shell (tests au laboratoire) ---------------- */

static int cmd_etat(const struct shell *sh, size_t argc, char **argv)
{
	struct etat_systeme e;

	etat_copier(&e, QUI_SUP);
	shell_print(sh, "mode=%s temp=%d.%d C qualite=%u source=%s ventil=%u%% porte=%s",
		    mode_nom(e.mode), e.temp_x10 / 10, abs(e.temp_x10 % 10), e.qualite,
		    e.src_sim ? "SIM(A1)" : "MES(A0)", e.cmd_fan,
		    e.porte_ouverte ? "ouverte" : "fermee");
	shell_print(sh, "verrou=%d can_perdu=%d linux_absent=%d echeances=%u fautes=%u rejets=%d",
		    (int)atomic_get(&verrou_securite), (int)atomic_get(&can_perdu),
		    (int)atomic_get(&linux_absent), e.echeances_manquees, e.fautes,
		    (int)atomic_get(&cmd_rejetees));
	shell_print(sh, "config=%s tachymetre=%d impulsions vitesse=%u tr/min", config_nom(),
		    (int)atomic_get(&tach_impulsions), tach_hz * 30U);
	return 0;
}

static int cmd_source(const struct shell *sh, size_t argc, char **argv)
{
	if (argc < 2 || (strcmp(argv[1], "sim") && strcmp(argv[1], "mes"))) {
		shell_error(sh, "usage : source sim | source mes");
		return -EINVAL;
	}
	atomic_set(&src_sim, strcmp(argv[1], "sim") == 0 ? 1 : 0);
	shell_print(sh, "Source = %s", atomic_get(&src_sim) ? "SIM (A1)" : "MES (A0)");
	return 0;
}

static int cmd_bloquer(const struct shell *sh, size_t argc, char **argv)
{
	if (argc < 2 || (strcmp(argv[1], "acq") && strcmp(argv[1], "ctl"))) {
		shell_error(sh, "usage : bloquer acq | bloquer ctl   (scenario S6, bloque 2 s)");
		return -EINVAL;
	}
	atomic_set(&test_blocage, strcmp(argv[1], "acq") == 0 ? 1 : 2);
	shell_print(sh, "Blocage de 2 s demande : attendre Etat sur puis redemarrage watchdog");
	return 0;
}

SHELL_CMD_REGISTER(etat, NULL, "Afficher l'etat du systeme", cmd_etat);
SHELL_CMD_REGISTER(source, NULL, "Choisir la source : sim | mes", cmd_source);
SHELL_CMD_REGISTER(bloquer, NULL, "Scenario S6 : bloquer acq | ctl pendant 2 s", cmd_bloquer);
