/*
 * app.h : types, objets partages (IPC) et fonctions communes a tous les modules.
 */
#ifndef APP_H_
#define APP_H_

#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <stdint.h>
#include <stdbool.h>
#include "config.h"

/* ---------- Modes de la machine a etats ---------- */
enum mode {
	M_INIT = 0,
	M_AUTOTEST = 1,
	M_NOMINAL = 2,
	M_AVERT = 3,
	M_DEGRADE = 4,
	M_ETAT_SUR = 5,
	M_MAINT = 6,
};
const char *mode_nom(enum mode m);

/* ---------- Qualite d'une mesure ---------- */
enum qualite {
	Q_VALIDE = 0,
	Q_HORS_PLAGE = 1,
	Q_SAUT = 2,       /* saut > 5 C pas encore confirme */
	Q_ABSENTE = 3,    /* lecture ADC impossible */
};

/* Mesure produite par T_ACQUISITION (file q_mesures) */
struct mesure {
	uint32_t t_ms;     /* instant de la mesure */
	int16_t temp_x10;  /* temperature en dixiemes de C (derniere valeur valide si qualite != valide) */
	int16_t brut_x10;  /* valeur lue, meme invalide */
	uint8_t qualite;   /* enum qualite */
	uint8_t src_sim;   /* 0 = MES (A0), 1 = SIM (A1) */
	uint8_t seq;
};

/* Commande validee par T_CAN_RX (file q_cmd) */
struct commande {
	uint8_t type;
	uint8_t valeur;
	uint8_t seq;
};

/* ---------- Etat partage, protege par le verrou m_etat ---------- */
struct etat_systeme {
	enum mode mode;
	int16_t temp_x10;
	uint8_t qualite;
	uint8_t src_sim;
	uint8_t cmd_fan;          /* commande appliquee en % */
	uint8_t porte_ouverte;
	uint8_t cause;            /* derniere cause de faute (enum cause) */
	uint16_t echeances_manquees;
	uint16_t fautes;
	uint8_t seq_etat;
};

/* Causes de faute (codes du journal et de la trame 0x080) */
enum cause {
	C_AUCUNE = 0,
	C_TEMP_CRITIQUE = 1,
	C_ARRET_MANUEL = 2,
	C_WATCHDOG = 3,
	C_VENTIL_INEFFICACE = 4,
	C_CAPTEUR = 5,
	C_CAN_PERDU = 6,
	C_PERIODES_MANQUEES = 7,
	C_LINUX_ABSENT = 8,
};

/* Bits de sante (octet 1 de 0x180) */
#define SANTE_CAPTEUR_OK  BIT(0)
#define SANTE_CAN_OK      BIT(1)
#define SANTE_LINUX_OK    BIT(2)
#define SANTE_WDG_OK      BIT(3)
#define SANTE_VENTIL_OK   BIT(4)

/* ---------- Objets IPC (definis dans etat.c) ---------- */
extern struct k_msgq q_mesures;
extern struct k_msgq q_cmd;
extern struct k_msgq q_journal;
extern struct k_sem sem_securite;
extern struct etat_systeme etat;          /* acceder seulement entre etat_lock/etat_unlock */

/* Variables atomiques (sans verrou) */
extern atomic_t verrou_securite;      /* 1 = ventilateur force a 100 % jusqu'au rearmement */
extern atomic_t demande_etat_sur;     /* bits de causes deposees par T_SECURITE */
extern atomic_t cause_securite;       /* bits de causes deposees avant sem_securite */
extern atomic_t bouton_arme;          /* 1 = un appui declenche l'arret manuel */
extern atomic_t det_crit_valide;      /* 1 = cyc_det_crit contient l'instant de la 1re mesure >= 55 C */
extern volatile uint32_t cyc_det_crit; /* compteur de cycles a la 1re mesure >= 55 C (ET-03 interne) */
extern atomic_t vie_acq, vie_ctl, vie_cantx, vie_sup;   /* signes de vie */
extern atomic_t tach_impulsions;      /* compteur du tachymetre (ISR) */
extern uint32_t tach_hz;               /* vitesse mesuree, impulsions par seconde */
extern atomic_t can_perdu;            /* 1 = perte CAN detectee */
extern atomic_t linux_absent;         /* 1 = Linux silencieux */
extern atomic_t src_sim;              /* 1 = source simulee A1 */
extern atomic_t cmd_rejetees;
extern atomic_t can_erreurs_tx;
extern atomic_t files_pleines;
extern atomic_t test_blocage;         /* 1 = bloquer T_ACQUISITION (S6), 2 = T_CONTROLE */
extern atomic_t nb_echeances;         /* echeances manquees (ET-06) */
extern atomic_t nb_fautes;            /* fautes detectees (EF-10) */

/* Qui prend le verrou (pour les marqueurs et la mesure de B) */
enum qui_verrou { QUI_CTL = 0, QUI_CANRX, QUI_CANTX, QUI_SUP, QUI_S3_BAS };
int etat_lock(enum qui_verrou qui);
void etat_unlock(enum qui_verrou qui);
void etat_copier(struct etat_systeme *dst, enum qui_verrou qui);

/* ---------- Materiel (materiel.c) ---------- */
int materiel_init(void);
int adc_lire_mv(bool sim, int32_t *mv);
void fan_appliquer(uint8_t pct);        /* respecte verrou_securite */
void fan_forcer_max(void);              /* utilise par T_SECURITE */
uint8_t fan_commande(void);
bool porte_ouverte_brut(void);
bool bouton_appuye(void);
enum del { DEL_VERTE = 0, DEL_JAUNE, DEL_ROUGE, DEL_ISOLEMENT };
void del_set(enum del d, bool on);
void del_mode(enum mode m, bool clignote);
enum marqueur { MQ_D12 = 0, MQ_D13, MQ_A2, MQ_A3 };
void marqueur_set(enum marqueur m, bool on);
void marqueur_toggle(enum marqueur m);

/* ---------- Journal (journal.c) ---------- */
enum evt_code {
	E_DEMARRAGE = 1, E_RESET_CAUSE, E_MODE, E_FAUTE, E_ECHEANCE, E_CMD_OK, E_CMD_REJET,
	E_CAN_ETAT, E_LINUX, E_PORTE, E_REARMEMENT, E_FILE_PLEINE, E_SAUT, E_TEST,
	E_BOUTON_ARME, E_LATENCE_US,
};
void journal(enum evt_code code, int32_t val);

/* ---------- Mesures de C et B (mesures.c) ---------- */
enum id_mesure {
	MES_SEC = 0, MES_WDG, MES_ACQ, MES_CTL, MES_CANRX, MES_CANTX, MES_SUP, MES_JOU, MES_CHARGE,
	B_CTL, B_CANRX, B_CANTX, B_SUP, CS_SUP, CS_CTL, NB_MESURES
};
void noter(enum id_mesure id, uint32_t cycles);
const char *config_nom(void);

/* ---------- CAN (can_app.c) ---------- */
int can_app_init(void);
void can_envoyer_alarme(uint8_t cause, uint8_t mode, uint8_t compteur);

/* ---------- Supervision Linux (supervision.c) ---------- */
int supervision_init(void);

/* ---------- Crochets du scenario S3 (test_s3.c) ---------- */
#ifdef CONFIG_APP_TEST_S3
void s3_fin_cycle_controle(void);
#else
static inline void s3_fin_cycle_controle(void) { }
#endif

/* ---------- Demarrage des taches ---------- */
void taches_demarrer(void);

#endif /* APP_H_ */
