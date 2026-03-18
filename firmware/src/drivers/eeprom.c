/**
 * eeprom.c — EEPROM I2C driver with page-aware writes and busy polling
 *
 * Supports AT24Cxx EEPROMs. Handles page boundary splitting and
 * acknowledge polling for write completion.
 */
#include "eeprom.h"
#include "hal/hal_i2c.h"
#include "hal/hal_timer.h"
#include "config/board_config.h"

void eeprom_init(void) {
    hal_i2c_init();
}

/**
 * Wait for EEPROM write completion via acknowledge polling.
 * The EEPROM will NACK the device address while a write is in progress.
 */
static bool eeprom_wait_ready(void) {
    uint32_t start = hal_timer_get_tick();
    while ((hal_timer_get_tick() - start) < EEPROM_WRITE_TIME_MS * 2) {
        if (!hal_i2c_busy()) return true;
    }
    return false;
}

bool eeprom_write(uint16_t addr, const uint8_t *data, uint16_t len) {
    uint16_t offset = 0;

    while (offset < len) {
        /* Calculate bytes remaining in current page */
        uint16_t page_offset = (addr + offset) % EEPROM_PAGE_SIZE;
        uint16_t page_remain = EEPROM_PAGE_SIZE - page_offset;
        uint16_t chunk = (len - offset < page_remain) ? (len - offset) : page_remain;

        hal_status_t st = hal_i2c_write(EEPROM_I2C_DEV_ADDR,
                                         addr + offset,
                                         &data[offset], chunk);
        if (st != HAL_OK) return false;

        /* Wait for page write to complete */
        if (!eeprom_wait_ready()) return false;

        offset += chunk;
    }

    return true;
}

bool eeprom_read(uint16_t addr, uint8_t *data, uint16_t len) {
    hal_status_t st = hal_i2c_read(EEPROM_I2C_DEV_ADDR, addr, data, len);
    return (st == HAL_OK);
}
