/*
 * GEN1483 - Projet integrateur - Variante 1 (armoire / enceinte de batteries)
 * Equipe : Armel Tigue Fopa, Lea Durrice Tahoc Wokam
 *
 * config.h : toutes les valeurs du projet au meme endroit (periodes, priorites,
 * seuils, identifiants CAN). Si une valeur change ici, la changer aussi dans le rapport.
 */
#ifndef CONFIG_APP_H_
#define CONFIG_APP_H_

/* ---------- Periodes et echeances (ms) ---------- */
#define T_ACQ_MS        50
#define D_ACQ_MS        20
#define D_CTL_MS        30
#define T_WDG_MS        100
#define T_CANTX_MS      100
#define T_SUP_MS        1000
#define T_JOU_MS        100
#define TMIN_SEC_MS     10      /* intervalle minimal entre deux activations de T_SECURITE */
#define TMIN_CANRX_MS   20      /* intervalle minimal entre deux commandes 0x100 acceptees */

/* ---------- Priorites Zephyr (plus petit = plus prioritaire) ---------- */
#define PRIO_SEC        1
#define PRIO_WDG        2
#define PRIO_ACQ        3
#define PRIO_CTL        4
#define PRIO_CANRX      5
#define PRIO_CANTX      6
#define PRIO_CHARGE     7       /* tache de test (CFG-1 et S3) seulement */
#define PRIO_SUP        8
#define PRIO_JOU        9

/* ---------- Piles (octets) ---------- */
#define PILE_SEC        1024
#define PILE_WDG        768
#define PILE_ACQ        1024
#define PILE_CTL        1536
#define PILE_CANRX      1024
#define PILE_CANTX      1024
#define PILE_CHARGE     768
#define PILE_SUP        1536
#define PILE_JOU        1536

/* ---------- Seuils thermiques (dixiemes de degre C) ---------- */
#define SEUIL_AVERT_X10         400     /* 40,0 C */
#define RETOUR_AVERT_X10        370     /* 37,0 C */
#define SEUIL_CRIT_X10          550     /* 55,0 C */
#define PLAGE_MIN_X10           (-200)  /* -20,0 C */
#define PLAGE_MAX_X10           1000    /* 100,0 C */
#define SAUT_MAX_X10            50      /* 5,0 C entre deux mesures */
#define SAUT_CONFIRM_X10        30      /* 3,0 C : ecart accepte entre 2 lectures pour confirmer un saut */
#define PENTE_SEUIL_X10         10      /* 1,0 C/s */
#define N_CONFIRM               2       /* 2 mesures consecutives */
#define RETOUR_NOMINAL_MS       5000    /* T < 37 C pendant 5 s */
#define PORTE_OUVERTE_MAX_MS    30000   /* porte ouverte > 30 s -> Avertissement */
#define PORTE_ANTIREBOND_MS     20
#define BOUTON_ANTIREBOND_MS    50
#define REARMEMENT_APPUI_MS     3000    /* appui long sur le bouton pour rearmer */
#define BOUTON_RELACHE_MS       500     /* relachement exige avant de re-armer l'arret manuel */
#define MAINTENANCE_MAX_MS      600000  /* 10 min max en Maintenance */
#define AUTOTEST_MS             2000    /* ventilateur a 100 % pendant 2 s */

/* ---------- Ventilateur ---------- */
#define FAN_ARRET       0
#define FAN_MOYEN       50
#define FAN_MAX         100
#define TACH_MIN_HZ     20      /* impulsions/s minimales a 100 % (diagnostic a 100 % seulement) */
#define FAN_DIAG_MS     2000    /* vitesse trop basse pendant 2 s = ventilateur inefficace */

/* ---------- Surveillance ---------- */
#define WDG_CRIT_MS         150     /* tache critique sans signe de vie -> Etat sur */
#define WDG_RESET_MS        1000    /* toujours bloquee -> on ne nourrit plus le watchdog materiel */
#define WDG_HW_TIMEOUT_MS   500     /* watchdog materiel (IWDG) */
#define WDG_NONCRIT_MS      3000    /* tache non critique silencieuse */
#define CAN_HB_PERTE_MS     500     /* aucun message de vie 0x600 pendant 500 ms */
#define LINUX_PERTE_MS      2000    /* aucun octet recu de Linux pendant 2 s */
#define PERIODES_MANQUEES_DEGRADE 3

/* ---------- Mutex m_etat ---------- */
#ifndef CONFIG_APP_LOCK_TIMEOUT_MS
#define CONFIG_APP_LOCK_TIMEOUT_MS 5
#endif

/* ---------- CAN (ID standard 11 bits) ---------- */
#define CAN_ID_ALARME       0x080
#define CAN_ID_COMMANDE     0x100
#define CAN_ID_ETAT         0x180
#define CAN_ID_MESURES      0x200
#define CAN_ID_DIAG         0x400
#define CAN_ID_VIE_NOEUD2   0x600
#define CAN_RAPPEL_ALARME_MS 100
#define CAN_AGE_MAX_MS      50

/* Types de commande 0x100 (octet 0) */
#define CMD_FORCER_VENTIL   1
#define CMD_ACQUITTER       2
#define CMD_MAINTENANCE     3

/* ---------- Simulation ---------- */
/* Format TMP36 : V = 0,5 V + 10 mV/C  ->  T x10 = (mV - 500) */
#define TMP36_OFFSET_MV     500

#endif /* CONFIG_APP_H_ */
