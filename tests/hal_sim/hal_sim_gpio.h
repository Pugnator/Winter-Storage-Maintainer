/**
 * hal_sim_gpio.h — Test injection/spy for GPIO simulation
 */
#ifndef HAL_SIM_GPIO_H
#define HAL_SIM_GPIO_H

#include "hal_gpio.h"

void hal_sim_gpio_set_input(gpio_pin_t pin, bool state);
bool hal_sim_gpio_get_output(gpio_pin_t pin);

#endif /* HAL_SIM_GPIO_H */
