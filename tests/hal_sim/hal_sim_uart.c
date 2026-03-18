/**
 * hal_sim_uart.c — Simulated UART (TX capture / RX injection) for testing
 */
#include "hal_uart.h"
#include <string.h>

#define SIM_TX_BUF_SIZE 512
#define SIM_RX_BUF_SIZE 512

static uint8_t  sim_tx_buf[SIM_TX_BUF_SIZE];
static uint16_t sim_tx_len;

static bool     sim_rx_line_ready;
static char     sim_rx_line[SIM_RX_BUF_SIZE];
static uint16_t sim_rx_line_len;

void hal_uart_init(uint32_t baud) {
    (void)baud;
    sim_tx_len = 0;
    sim_rx_line_ready = false;
    sim_rx_line_len = 0;
}

hal_status_t hal_uart_send(const uint8_t *data, uint16_t len) {
    if (sim_tx_len + len > SIM_TX_BUF_SIZE) return HAL_ERROR;
    memcpy(&sim_tx_buf[sim_tx_len], data, len);
    sim_tx_len += len;
    return HAL_OK;
}

bool hal_uart_receive_line(char *buf, uint16_t buf_size, uint16_t *out_len) {
    if (!sim_rx_line_ready) return false;
    uint16_t copy_len = sim_rx_line_len < buf_size ? sim_rx_line_len : (uint16_t)(buf_size - 1);
    memcpy(buf, sim_rx_line, copy_len);
    buf[copy_len] = '\0';
    if (out_len) *out_len = copy_len;
    sim_rx_line_ready = false;
    return true;
}

uint16_t hal_uart_rx_available(void) {
    return sim_rx_line_ready ? sim_rx_line_len : 0;
}

void hal_uart_flush_rx(void) {
    sim_rx_line_ready = false;
    sim_rx_line_len = 0;
}

/* ── Injection / spy ────────────────────────────────────────────── */
void hal_sim_uart_inject_line(const char *line) {
    uint16_t len = (uint16_t)strlen(line);
    if (len >= SIM_RX_BUF_SIZE) len = SIM_RX_BUF_SIZE - 1;
    memcpy(sim_rx_line, line, len);
    sim_rx_line[len] = '\0';
    sim_rx_line_len = len;
    sim_rx_line_ready = true;
}

const uint8_t *hal_sim_uart_get_sent(uint16_t *out_len) {
    if (out_len) *out_len = sim_tx_len;
    return sim_tx_buf;
}

void hal_sim_uart_clear_sent(void) {
    sim_tx_len = 0;
}
