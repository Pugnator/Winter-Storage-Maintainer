/**
 * hal_sim_uart.h — Test injection/spy for UART simulation
 */
#ifndef HAL_SIM_UART_H
#define HAL_SIM_UART_H

#include <stdint.h>

void            hal_sim_uart_inject_line(const char *line);
const uint8_t  *hal_sim_uart_get_sent(uint16_t *out_len);
void            hal_sim_uart_clear_sent(void);

#endif /* HAL_SIM_UART_H */
