/**
 * hal_sim_gpio.c — Simulated GPIO for host-side testing
 */
#include "hal_gpio.h"
#include <string.h>

static bool sim_output[GPIO_PIN_COUNT];
static bool sim_input[GPIO_PIN_COUNT];

void hal_gpio_init(void) {
    memset(sim_output, 0, sizeof(sim_output));
    memset(sim_input, 0, sizeof(sim_input));
}

void hal_gpio_write(gpio_pin_t pin, bool state) {
    if (pin < GPIO_PIN_COUNT) sim_output[pin] = state;
}

bool hal_gpio_read(gpio_pin_t pin) {
    if (pin < GPIO_PIN_COUNT) return sim_input[pin];
    return false;
}

/* ── Injection / spy ────────────────────────────────────────────── */
void hal_sim_gpio_set_input(gpio_pin_t pin, bool state) {
    if (pin < GPIO_PIN_COUNT) sim_input[pin] = state;
}

bool hal_sim_gpio_get_output(gpio_pin_t pin) {
    if (pin < GPIO_PIN_COUNT) return sim_output[pin];
    return false;
}
