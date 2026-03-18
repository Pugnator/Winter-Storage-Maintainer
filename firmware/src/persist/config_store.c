/**
 * config_store.c — Double-buffered A/B configuration blocks
 *
 * Two blocks at EEPROM_CONFIG_A_ADDR and EEPROM_CONFIG_B_ADDR.
 * On save: write inactive block, bump version, update CRC.
 * On load: read both, select valid block with higher version.
 * If both corrupt: return false (caller uses compiled defaults).
 */
#include "config_store.h"
#include "eeprom_store.h"
#include "config/charger_config.h"
#include <string.h>

/* Payload = device_config_t minus the CRC field; CRC is managed by eeprom_store */
#define CONFIG_PAYLOAD_SIZE (sizeof(device_config_t) - sizeof(uint16_t))

static uint8_t active_block = 0; /* 0 = A, 1 = B */

bool config_store_load(device_config_t *cfg) {
    device_config_t block_a, block_b;
    bool valid_a, valid_b;

    valid_a = eeprom_record_read(EEPROM_CONFIG_A_ADDR,
                                  (uint8_t *)&block_a, CONFIG_PAYLOAD_SIZE);
    valid_b = eeprom_record_read(EEPROM_CONFIG_B_ADDR,
                                  (uint8_t *)&block_b, CONFIG_PAYLOAD_SIZE);

    if (valid_a && valid_b) {
        /* Select higher version */
        if (block_b.version > block_a.version) {
            *cfg = block_b;
            active_block = 1;
        } else {
            *cfg = block_a;
            active_block = 0;
        }
        return true;
    } else if (valid_a) {
        *cfg = block_a;
        active_block = 0;
        return true;
    } else if (valid_b) {
        *cfg = block_b;
        active_block = 1;
        return true;
    }

    /* Both corrupt — caller must use defaults */
    return false;
}

bool config_store_save(const device_config_t *cfg) {
    device_config_t save = *cfg;
    save.version = cfg->version + 1;

    /* Write to inactive block */
    uint8_t target_block = (active_block == 0) ? 1 : 0;
    uint16_t addr = (target_block == 0) ? EEPROM_CONFIG_A_ADDR : EEPROM_CONFIG_B_ADDR;

    bool ok = eeprom_record_write(addr, (const uint8_t *)&save, CONFIG_PAYLOAD_SIZE);
    if (ok) {
        active_block = target_block;
    }
    return ok;
}
