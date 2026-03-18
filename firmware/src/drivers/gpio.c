/**
 * gpio.c — GPIO driver for STM32F103 (target build)
 *
 * Initializes all pins to safe defaults (OUTPUT_ENABLE=OFF).
 * In host-test builds, hal_sim_gpio.c replaces this.
 */
#ifndef UNIT_TEST

#include "hal_gpio.h"
#include "board_config.h"

void hal_gpio_init(void) {
    /* TODO: Configure GPIO ports
     * - Enable GPIOA, GPIOB clocks
     * - PB0 (OUTPUT_EN): Output push-pull, default LOW
     * - PB1 (LED_FAULT): Output push-pull, default LOW
     * - PB2 (LED_CHARGE): Output push-pull, default LOW
     * - PB3 (POL_SENSE): Input pull-up
     * - PB4 (BTN_START): Input pull-up
     * - PB5 (BTN_MODE): Input pull-up
     */
}

void hal_gpio_write(gpio_pin_t pin, bool state) {
    (void)pin;
    (void)state;
    /* TODO: Set pin on correct port/pin per board_config.h */
}

bool hal_gpio_read(gpio_pin_t pin) {
    (void)pin;
    /* TODO: Read pin from correct port/pin per board_config.h */
    return false;
}

#endif /* !UNIT_TEST */
typedef int _prevent_empty_translation_unit;
