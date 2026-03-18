/**
 * hal_sim_i2c.c — Simulated I2C (EEPROM memory array) for testing
 */
#include "hal_i2c.h"
#include <string.h>

#define SIM_EEPROM_SIZE 1024

static uint8_t sim_eeprom[SIM_EEPROM_SIZE];
static bool    sim_busy = false;
static bool    sim_fail = false;

void hal_i2c_init(void) {
    memset(sim_eeprom, 0xFF, sizeof(sim_eeprom));
    sim_busy = false;
    sim_fail = false;
}

hal_status_t hal_i2c_write(uint8_t dev_addr, uint16_t mem_addr,
                           const uint8_t *data, uint16_t len) {
    (void)dev_addr;
    if (sim_fail) return HAL_ERROR;
    if (mem_addr + len > SIM_EEPROM_SIZE) return HAL_ERROR;
    memcpy(&sim_eeprom[mem_addr], data, len);
    return HAL_OK;
}

hal_status_t hal_i2c_read(uint8_t dev_addr, uint16_t mem_addr,
                          uint8_t *data, uint16_t len) {
    (void)dev_addr;
    if (sim_fail) return HAL_ERROR;
    if (mem_addr + len > SIM_EEPROM_SIZE) return HAL_ERROR;
    memcpy(data, &sim_eeprom[mem_addr], len);
    return HAL_OK;
}

bool hal_i2c_busy(void) {
    return sim_busy;
}

/* ── Injection / spy ────────────────────────────────────────────── */
void hal_sim_i2c_set_fail(bool fail) {
    sim_fail = fail;
}

void hal_sim_i2c_set_busy(bool busy) {
    sim_busy = busy;
}

uint8_t *hal_sim_i2c_get_eeprom(void) {
    return sim_eeprom;
}

void hal_sim_i2c_corrupt_byte(uint16_t addr) {
    if (addr < SIM_EEPROM_SIZE) sim_eeprom[addr] ^= 0xFF;
}
