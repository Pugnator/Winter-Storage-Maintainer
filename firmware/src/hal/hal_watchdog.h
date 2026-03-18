/**
 * hal_watchdog.h — Hardware watchdog timer abstraction
 */
#ifndef HAL_WATCHDOG_H
#define HAL_WATCHDOG_H

#include <stdint.h>
#include <stdbool.h>

void hal_watchdog_init(uint32_t timeout_ms);
void hal_watchdog_kick(void);
bool hal_watchdog_was_reset(void);

#endif /* HAL_WATCHDOG_H */
