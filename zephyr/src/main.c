/*
 * GEN1483 - Systèmes en temps réel - Projet intégrateur
 * Domaine temps réel : STM32U585 sous Zephyr
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(main, LOG_LEVEL_INF);

int main(void)
{
	LOG_INF("GEN1483 - demarrage du domaine temps reel");

	while (1) {
		k_sleep(K_MSEC(1000));
	}
	return 0;
}
