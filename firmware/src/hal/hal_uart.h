/**
 * hal_uart.h — UART hardware abstraction for GSM module
 */
#ifndef HAL_UART_H
#define HAL_UART_H

#include <stdint.h>
#include <stdbool.h>
#include "hal_i2c.h"  /* for hal_status_t */

void         hal_uart_init(uint32_t baud);
hal_status_t hal_uart_send(const uint8_t *data, uint16_t len);
bool         hal_uart_receive_line(char *buf, uint16_t buf_size, uint16_t *out_len);
uint16_t     hal_uart_rx_available(void);
void         hal_uart_flush_rx(void);

#endif /* HAL_UART_H */
