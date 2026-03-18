/**
 * hal_sim_timer.h — Test injection/spy for timer and watchdog simulation
 */
#ifndef HAL_SIM_TIMER_H
#define HAL_SIM_TIMER_H

#include <stdint.h>
#include <stdbool.h>

void     hal_sim_timer_set_tick(uint32_t tick);
void     hal_sim_timer_advance_tick(uint32_t delta);
uint32_t hal_sim_timer_get_tick(void);
void     hal_sim_watchdog_set_was_reset(bool was_reset);

#endif /* HAL_SIM_TIMER_H */
