/**
 * hal_gpio.h — GPIO hardware abstraction
 */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include <stdbool.h>

typedef enum {
    GPIO_OUTPUT_ENABLE   = 0,  /* DC-DC output stage enable */
    GPIO_POLARITY_SENSE  = 1,  /* Battery polarity detection input */
    GPIO_BTN_START_STOP  = 2,  /* Start/Stop button input */
    GPIO_BTN_MODE        = 3,  /* Battery type selector input */
    GPIO_LED_FAULT       = 4,  /* Fault indicator LED */
    GPIO_LED_CHARGING    = 5,  /* Charging indicator LED */
    GPIO_PIN_COUNT       = 6
} gpio_pin_t;

void hal_gpio_init(void);
void hal_gpio_write(gpio_pin_t pin, bool state);
bool hal_gpio_read(gpio_pin_t pin);

#endif /* HAL_GPIO_H */
