/* GEN1483 - Second noeud CAN (noeud B) du projet.
 *
 * Role (cahier, 5.1.1) : second noeud qui acquitte les trames, cree le trafic
 * concurrent et permet la faute controlee.
 *   - message de vie 0x600 toutes les 100 ms (sa perte fait passer la carte en DEGRADE) ;
 *   - commandes 0x100 tapees a la main (valides ou invalides) ;
 *   - trafic de fond 0x300 toutes les 1 ms (configuration CFG-2) ;
 *   - lecture des trames de la carte : 0x080, 0x180, 0x200, 0x400.
 *
 * Commandes (console RTT) :
 *   vie on|off                      message de vie 0x600
 *   trafic on|off                   trafic de fond 0x300
 *   ecoute on|off                   afficher chaque trame recue
 *   cmd <type> <valeur> <seq> [dlc] envoyer une commande 0x100 (dlc = 3 par defaut)
 *   trace                           50 periodes de 0x180 et de 0x200
 *   bilan                           compteurs et etat du bus
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/can.h>
#include <zephyr/shell/shell.h>
#include <zephyr/sys/printk.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* Memes identifiants que zephyr/src/config.h du projet */
#define ID_ALARME    0x080
#define ID_COMMANDE  0x100
#define ID_TRAFIC    0x300
#define ID_ETAT      0x180
#define ID_MESURES   0x200
#define ID_DIAG      0x400
#define ID_VIE       0x600

#define PERIODE_VIE_MS     100
#define PERIODE_TRAFIC_MS  1
#define NB_PERIODES        50

static const struct device *const can_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_canbus));
CAN_MSGQ_DEFINE(rx_q, 32);

static const char *const nom_mode[] = { "INIT", "AUTOTEST", "NOMINAL", "AVERTISSEMENT",
					 "DEGRADE", "ETAT_SUR", "MAINTENANCE" };

static atomic_t vie_active = ATOMIC_INIT(1);
static atomic_t trafic_actif;
static atomic_t ecoute;

/* Compteurs des trames recues et des trous de sequence (0x180 et 0x200) */
static uint32_t nb_etat, nb_mes, nb_diag, nb_alarme, trous;
static uint8_t seq_etat, seq_mes, dernier_mode = 0xFF;

/* Trace : heure d'arrivee (us) de 51 trames 0x180 et 0x200 */
static uint64_t t_etat[NB_PERIODES + 1], t_mes[NB_PERIODES + 1];
static volatile int n_etat = NB_PERIODES + 1, n_mes = NB_PERIODES + 1;

static uint64_t maintenant_us(void)
{
	return k_cyc_to_us_floor64(k_cycle_get_64());
}

static const char *nom(uint8_t m)
{
	return m < ARRAY_SIZE(nom_mode) ? nom_mode[m] : "?";
}

/* Envoi non bloquant : la callback est obligatoire, elle n'a rien a faire ici */
static void fin_envoi(const struct device *dev, int erreur, void *u)
{
}

static void envoyer(uint32_t id, const uint8_t *data, uint8_t dlc)
{
	struct can_frame f = { .id = id, .dlc = dlc };

	memcpy(f.data, data, dlc);
	can_send(can_dev, &f, K_NO_WAIT, fin_envoi, NULL);
}

/* ---------- Tache de reception ---------- */
static void tache_rx(void *p1, void *p2, void *p3)
{
	struct can_frame f;

	while (1) {
		k_msgq_get(&rx_q, &f, K_FOREVER);
		uint64_t t = maintenant_us();

		if (f.id == ID_ALARME) {
			nb_alarme++;
			printk("ALARME 0x080 : cause=%u mode=%s\n", f.data[0], nom(f.data[1]));
		} else if (f.id == ID_ETAT) {
			if (nb_etat > 0 && f.data[6] != (uint8_t)(seq_etat + 1)) {
				trous++;
			}
			seq_etat = f.data[6];
			nb_etat++;
			if (n_etat <= NB_PERIODES) {
				t_etat[n_etat++] = t;
			}
			if (f.data[0] != dernier_mode) {   /* changement de mode : toujours affiche */
				printk("MODE : %s\n", nom(f.data[0]));
				dernier_mode = f.data[0];
			}
		} else if (f.id == ID_MESURES) {
			if (nb_mes > 0 && f.data[6] != (uint8_t)(seq_mes + 1)) {
				trous++;
			}
			seq_mes = f.data[6];
			nb_mes++;
			if (n_mes <= NB_PERIODES) {
				t_mes[n_mes++] = t;
			}
		} else if (f.id == ID_DIAG) {
			nb_diag++;
		}

		if (atomic_get(&ecoute)) {
			printk("0x%03x : %02x %02x %02x %02x %02x %02x %02x %02x\n", f.id, f.data[0],
			       f.data[1], f.data[2], f.data[3], f.data[4], f.data[5], f.data[6],
			       f.data[7]);
		}
	}
}
K_THREAD_DEFINE(id_rx, 1024, tache_rx, NULL, NULL, NULL, 5, 0, 0);

/* ---------- Message de vie 0x600, toutes les 100 ms ---------- */
static void tache_vie(void *p1, void *p2, void *p3)
{
	uint8_t compteur = 0;
	int64_t prochain = k_uptime_get();

	while (1) {
		prochain += PERIODE_VIE_MS;
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
		if (atomic_get(&vie_active)) {
			compteur++;
			envoyer(ID_VIE, &compteur, 1);
		}
	}
}
K_THREAD_DEFINE(id_vie, 1024, tache_vie, NULL, NULL, NULL, 4, 0, 1000);

/* ---------- Trafic de fond 0x300, toutes les 1 ms ---------- */
static void tache_trafic(void *p1, void *p2, void *p3)
{
	uint8_t d[8] = { 0 };
	int64_t prochain = k_uptime_get();

	while (1) {
		prochain += PERIODE_TRAFIC_MS;
		k_sleep(K_TIMEOUT_ABS_MS(prochain));
		if (atomic_get(&trafic_actif)) {
			d[0]++;
			envoyer(ID_TRAFIC, d, 8);
		}
	}
}
K_THREAD_DEFINE(id_trafic, 1024, tache_trafic, NULL, NULL, NULL, 6, 0, 1000);

/* ---------- Commandes de la console ---------- */
static int c_vie(const struct shell *sh, size_t argc, char **argv)
{
	atomic_set(&vie_active, strcmp(argv[1], "on") == 0);
	shell_print(sh, "Message de vie 0x600 : %s", argv[1]);
	return 0;
}

static int c_trafic(const struct shell *sh, size_t argc, char **argv)
{
	atomic_set(&trafic_actif, strcmp(argv[1], "on") == 0);
	shell_print(sh, "Trafic 0x300 : %s", argv[1]);
	return 0;
}

static int c_ecoute(const struct shell *sh, size_t argc, char **argv)
{
	atomic_set(&ecoute, strcmp(argv[1], "on") == 0);
	return 0;
}

/* cmd <type> <valeur> <seq> [dlc] : octet 0 = type, 1 = valeur, 2 = sequence */
static int c_cmd(const struct shell *sh, size_t argc, char **argv)
{
	uint8_t d[8] = { atoi(argv[1]), atoi(argv[2]), atoi(argv[3]) };
	uint8_t dlc = (argc == 5) ? MIN(atoi(argv[4]), 8) : 3;

	envoyer(ID_COMMANDE, d, dlc);
	shell_print(sh, "0x100 envoyee : type=%u valeur=%u seq=%u dlc=%u", d[0], d[1], d[2], dlc);
	return 0;
}

static void afficher_periodes(const struct shell *sh, const char *nom_id, const uint64_t *t)
{
	uint32_t mini = UINT32_MAX, maxi = 0;
	uint64_t somme = 0;

	shell_print(sh, "%s : i,periode_us", nom_id);
	for (int i = 1; i <= NB_PERIODES; i++) {
		uint32_t p = (uint32_t)(t[i] - t[i - 1]);

		shell_print(sh, "%d,%u", i, p);
		mini = MIN(mini, p);
		maxi = MAX(maxi, p);
		somme += p;
	}
	shell_print(sh, "%s : N=%d min=%u moyenne=%u max=%u us", nom_id, NB_PERIODES, mini,
		    (uint32_t)(somme / NB_PERIODES), maxi);
}

/* trace : enregistre 51 arrivees (environ 5 s), puis affiche les 50 periodes */
static int c_trace(const struct shell *sh, size_t argc, char **argv)
{
	n_etat = 0;
	n_mes = 0;
	while (n_etat <= NB_PERIODES || n_mes <= NB_PERIODES) {
		k_sleep(K_MSEC(200));
	}
	afficher_periodes(sh, "0x180", t_etat);
	afficher_periodes(sh, "0x200", t_mes);
	return 0;
}

static int c_bilan(const struct shell *sh, size_t argc, char **argv)
{
	enum can_state etat;
	struct can_bus_err_cnt cpt;

	can_get_state(can_dev, &etat, &cpt);
	shell_print(sh, "Recues : 0x180=%u 0x200=%u 0x400=%u 0x080=%u ; trous de sequence=%u",
		    nb_etat, nb_mes, nb_diag, nb_alarme, trous);
	shell_print(sh, "Dernier mode : %s ; bus : etat=%d (0 = error-active) TEC=%d REC=%d",
		    nom(dernier_mode), etat, cpt.tx_err_cnt, cpt.rx_err_cnt);
	return 0;
}

SHELL_CMD_ARG_REGISTER(vie, NULL, "vie on|off", c_vie, 2, 0);
SHELL_CMD_ARG_REGISTER(trafic, NULL, "trafic on|off", c_trafic, 2, 0);
SHELL_CMD_ARG_REGISTER(ecoute, NULL, "ecoute on|off", c_ecoute, 2, 0);
SHELL_CMD_ARG_REGISTER(cmd, NULL, "cmd <type> <valeur> <seq> [dlc]", c_cmd, 4, 1);
SHELL_CMD_ARG_REGISTER(trace, NULL, "trace : 50 periodes de 0x180 et 0x200", c_trace, 1, 0);
SHELL_CMD_ARG_REGISTER(bilan, NULL, "bilan : compteurs et etat du bus", c_bilan, 1, 0);

int main(void)
{
	const uint32_t ids[] = { ID_ALARME, ID_ETAT, ID_MESURES, ID_DIAG };

	if (!device_is_ready(can_dev)) {
		printk("Controleur CAN pas pret\n");
		return -ENODEV;
	}
	/* Mode normal, un filtre par identifiant lu, puis demarrage */
	can_set_mode(can_dev, CAN_MODE_NORMAL);
	for (int i = 0; i < ARRAY_SIZE(ids); i++) {
		struct can_filter filtre = { .id = ids[i], .mask = CAN_STD_ID_MASK, .flags = 0 };

		can_add_rx_filter_msgq(can_dev, &rx_q, &filtre);
	}
	can_start(can_dev);
	printk("Noeud B pret : message de vie 0x600 en marche. Taper 'help'.\n");
	return 0;
}
