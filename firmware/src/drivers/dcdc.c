/**
 * dcdc.c — DC-DC converter control
 *
 * dcdc_enable() checks safety_output_permitted() as defense-in-depth.
 * dcdc_disable() is unconditional and immediate.
 */
#include "dcdc.h"
#include "hal_gpio.h"

/* Forward declaration — safety module provides this */
extern bool safety_output_permitted(void);

static bool     enabled;
static uint16_t target_voltage_mv;
static uint16_t target_current_ma;

void dcdc_init(void) {
    enabled = false;
    target_voltage_mv = 0;
    target_current_ma = 0;
    hal_gpio_write(GPIO_OUTPUT_ENABLE, false);
}

void dcdc_enable(void) {
    /* Defense-in-depth: verify safety permits output */
    if (!safety_output_permitted()) return;
    enabled = true;
    hal_gpio_write(GPIO_OUTPUT_ENABLE, true);
}

void dcdc_disable(void) {
    enabled = false;
    hal_gpio_write(GPIO_OUTPUT_ENABLE, false);
    target_voltage_mv = 0;
    target_current_ma = 0;
}

void dcdc_set_target(uint16_t voltage_mv, uint16_t current_ma) {
    target_voltage_mv = voltage_mv;
    target_current_ma = current_ma;
    /* In real hardware: update DAC or PWM for CC/CV loop setpoints */
}

bool dcdc_is_enabled(void) {
    return enabled;
}
