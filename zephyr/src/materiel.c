/*
 * materiel.c : acces aux broches (ADC, PWM, GPIO) declarees dans app.overlay (noeud zephyr,user).
 */
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include "app.h"

#define USER DT_PATH(zephyr_user)

/* A0 (capteur TMP36) = index 0, A1 (source simulee) = index 1 */
static const struct adc_dt_spec adc_mes = ADC_DT_SPEC_GET_BY_IDX(USER, 0);
static const struct adc_dt_spec adc_sim = ADC_DT_SPEC_GET_BY_IDX(USER, 1);

/* D6 : commande du ventilateur */
static const struct pwm_dt_spec pwm_fan = PWM_DT_SPEC_GET(USER);

static const struct gpio_dt_spec porte = GPIO_DT_SPEC_GET(USER, porte_gpios);
static const struct gpio_dt_spec bouton = GPIO_DT_SPEC_GET(USER, bouton_gpios);
static const struct gpio_dt_spec tach = GPIO_DT_SPEC_GET(USER, tach_gpios);

static const struct gpio_dt_spec dels[] = {
	GPIO_DT_SPEC_GET_BY_IDX(USER, del_gpios, 0), /* D8 verte */
	GPIO_DT_SPEC_GET_BY_IDX(USER, del_gpios, 1), /* D9 jaune */
	GPIO_DT_SPEC_GET_BY_IDX(USER, del_gpios, 2), /* D10 rouge */
	GPIO_DT_SPEC_GET_BY_IDX(USER, del_gpios, 3), /* D11 isolement */
};

static const struct gpio_dt_spec marqueurs[] = {
	GPIO_DT_SPEC_GET_BY_IDX(USER, mesure_gpios, 0), /* D12 */
	GPIO_DT_SPEC_GET_BY_IDX(USER, mesure_gpios, 1), /* D13 */
	GPIO_DT_SPEC_GET_BY_IDX(USER, mesure_gpios, 2), /* A2  */
	GPIO_DT_SPEC_GET_BY_IDX(USER, mesure_gpios, 3), /* A3  */
};

static struct gpio_callback cb_bouton, cb_tach, cb_porte;
static atomic_t fan_pct = ATOMIC_INIT(FAN_MAX);
static uint32_t dernier_appui_ms;

/* ---------- Interruptions : courtes, sans journal ni calcul ---------- */
static void isr_bouton(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	uint32_t now = k_uptime_get_32();

	if (now - dernier_appui_ms < BOUTON_ANTIREBOND_MS) {
		return;
	}
	dernier_appui_ms = now;
	/* En ETAT SUR, un appui sert au rearmement (traite par T_CONTROLE) :
	 * ce n'est pas un nouvel arret manuel. Juste apres un rearmement,
	 * l'arret manuel reste desactive tant que le bouton n'a pas ete relache. */
	if (atomic_get(&verrou_securite) || !atomic_get(&bouton_arme)) {
		return;
	}
	atomic_or(&cause_securite, BIT(C_ARRET_MANUEL));
	k_sem_give(&sem_securite);
}

static void isr_tach(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	atomic_inc(&tach_impulsions);
}

static void isr_porte(const struct device *dev, struct gpio_callback *cb, uint32_t pins)
{
	/* Rien a faire ici : T_CONTROLE lit l'etat stable de la porte a chaque cycle
	 * (anti-rebond logiciel). L'interruption sert seulement a reveiller le
	 * systeme si un jour on passe en mode basse consommation. */
}

static int cfg_out(const struct gpio_dt_spec *s)
{
	if (!gpio_is_ready_dt(s)) {
		return -ENODEV;
	}
	return gpio_pin_configure_dt(s, GPIO_OUTPUT_INACTIVE);
}

static int cfg_in_irq(const struct gpio_dt_spec *s, struct gpio_callback *cb,
		      gpio_callback_handler_t h, gpio_flags_t front)
{
	int r;

	if (!gpio_is_ready_dt(s)) {
		return -ENODEV;
	}
	r = gpio_pin_configure_dt(s, GPIO_INPUT);
	if (r) {
		return r;
	}
	gpio_init_callback(cb, h, BIT(s->pin));
	r = gpio_add_callback(s->port, cb);
	if (r) {
		return r;
	}
	return gpio_pin_interrupt_configure_dt(s, front);
}

int materiel_init(void)
{
	int r = 0;

	/* 1. Ventilateur a 100 % des le debut (etat sur au demarrage, ES-08) */
	if (!pwm_is_ready_dt(&pwm_fan)) {
		printk("ERREUR: PWM du ventilateur non pret\n");
		r = -ENODEV;
	} else {
		fan_forcer_max();
	}

	/* 2. ADC A0 et A1 */
	if (!adc_is_ready_dt(&adc_mes) || adc_channel_setup_dt(&adc_mes) ||
	    !adc_is_ready_dt(&adc_sim) || adc_channel_setup_dt(&adc_sim)) {
		printk("ERREUR: ADC non pret\n");
		r = -ENODEV;
	}

	/* 3. Sorties */
	for (int i = 0; i < ARRAY_SIZE(dels); i++) {
		r |= cfg_out(&dels[i]);
	}
	for (int i = 0; i < ARRAY_SIZE(marqueurs); i++) {
		r |= cfg_out(&marqueurs[i]);
	}

	/* 4. Entrees avec interruption */
	r |= cfg_in_irq(&bouton, &cb_bouton, isr_bouton, GPIO_INT_EDGE_TO_ACTIVE);
	r |= cfg_in_irq(&tach, &cb_tach, isr_tach, GPIO_INT_EDGE_RISING);
	r |= cfg_in_irq(&porte, &cb_porte, isr_porte, GPIO_INT_EDGE_BOTH);

	if (r) {
		printk("ERREUR: initialisation materielle incomplete (%d)\n", r);
	}
	return r;
}

int adc_lire_mv(bool sim, int32_t *mv)
{
	const struct adc_dt_spec *s = sim ? &adc_sim : &adc_mes;
	int16_t brut = 0;
	struct adc_sequence seq = {
		.buffer = &brut,
		.buffer_size = sizeof(brut),
	};
	int r = adc_sequence_init_dt(s, &seq);

	if (r) {
		return r;
	}
	r = adc_read(s->dev, &seq);
	if (r) {
		return r;
	}
	*mv = brut;
	return adc_raw_to_millivolts_dt(s, mv);
}

static void fan_pwm(uint8_t pct)
{
	uint32_t pulse = (uint32_t)(((uint64_t)pwm_fan.period * pct) / 100U);

	pwm_set_pulse_dt(&pwm_fan, pulse);
	atomic_set(&fan_pct, pct);
}

/* Une seule fonction commande D6 : la plus forte des deux demandes l'emporte. */
void fan_appliquer(uint8_t pct)
{
	if (atomic_get(&verrou_securite)) {
		pct = FAN_MAX;
	}
	if (pct != (uint8_t)atomic_get(&fan_pct)) {
		fan_pwm(pct);
	}
}

void fan_forcer_max(void)
{
	fan_pwm(FAN_MAX);
}

uint8_t fan_commande(void)
{
	return (uint8_t)atomic_get(&fan_pct);
}

bool porte_ouverte_brut(void)
{
	/* Porte fermee = contact ferme = 0 V. Avec GPIO_ACTIVE_LOW dans l'overlay,
	 * gpio_pin_get_dt() renvoie 1 quand le contact est ferme. */
	return gpio_pin_get_dt(&porte) == 0;
}

bool bouton_appuye(void)
{
	return gpio_pin_get_dt(&bouton) == 1;
}

void del_set(enum del d, bool on)
{
	gpio_pin_set_dt(&dels[d], on ? 1 : 0);
}

void del_mode(enum mode m, bool clignote)
{
	bool v = false, o = false, r = false;

	switch (m) {
	case M_INIT:
		v = o = r = true;
		break;
	case M_AUTOTEST:
		v = o = clignote;
		break;
	case M_NOMINAL:
		v = true;
		break;
	case M_AVERT:
		o = true;
		break;
	case M_DEGRADE:
		o = clignote;
		break;
	case M_ETAT_SUR:
		r = true;
		break;
	case M_MAINT:
		v = clignote;
		break;
	}
	del_set(DEL_VERTE, v);
	del_set(DEL_JAUNE, o);
	del_set(DEL_ROUGE, r);
}

void marqueur_set(enum marqueur m, bool on)
{
	gpio_pin_set_dt(&marqueurs[m], on ? 1 : 0);
}

void marqueur_toggle(enum marqueur m)
{
	gpio_pin_toggle_dt(&marqueurs[m]);
}
