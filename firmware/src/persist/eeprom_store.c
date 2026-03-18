/**
 * eeprom_store.c — EEPROM persistence core
 *
 * CRC-16 CCITT computation, record write (serialize + append CRC),
 * record read (read + validate CRC), corruption detection.
 */
#include "eeprom_store.h"
#include "drivers/eeprom.h"
#include <string.h>

/**
 * CRC-16 CCITT (polynomial 0x1021, init 0xFFFF)
 */
uint16_t eeprom_crc16(const uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x8000) {
                crc = (crc << 1) ^ 0x1021;
            } else {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/**
 * Write data + CRC-16 to EEPROM at given address.
 * Total bytes written = len + 2 (for CRC).
 */
bool eeprom_record_write(uint16_t addr, const uint8_t *data, uint16_t len) {
    uint16_t crc = eeprom_crc16(data, len);

    /* Write data portion */
    if (!eeprom_write(addr, data, len)) return false;

    /* Write CRC (little-endian) */
    uint8_t crc_bytes[2] = { (uint8_t)(crc & 0xFF), (uint8_t)(crc >> 8) };
    if (!eeprom_write(addr + len, crc_bytes, 2)) return false;

    return true;
}

/**
 * Read data + CRC-16 from EEPROM and validate.
 * Reads len bytes into data, plus 2 CRC bytes. Returns true if CRC matches.
 */
bool eeprom_record_read(uint16_t addr, uint8_t *data, uint16_t len) {
    /* Read data portion */
    if (!eeprom_read(addr, data, len)) return false;

    /* Read CRC */
    uint8_t crc_bytes[2];
    if (!eeprom_read(addr + len, crc_bytes, 2)) return false;

    uint16_t stored_crc = (uint16_t)crc_bytes[0] | ((uint16_t)crc_bytes[1] << 8);
    uint16_t computed_crc = eeprom_crc16(data, len);

    return (stored_crc == computed_crc);
}

/**
 * Validate a data buffer against its trailing CRC-16.
 * Expects data of size (payload_len + 2) where last 2 bytes are CRC.
 */
bool eeprom_record_validate(const uint8_t *data, uint16_t len) {
    if (len < 3) return false;
    uint16_t payload_len = len - 2;
    uint16_t stored = (uint16_t)data[payload_len] | ((uint16_t)data[payload_len + 1] << 8);
    uint16_t computed = eeprom_crc16(data, payload_len);
    return (stored == computed);
}

/* ── Counter Persistence (wear-leveled address rotation) ────────── */

#include "config/charger_config.h"

/* Session counter: 8 slots × 2 bytes each at EEPROM_SESSION_CTR_ADDR */
/* Ah accumulator:  4 slots × 4 bytes each at EEPROM_AH_ACCUM_ADDR   */

static uint8_t  session_ctr_slot;
static uint16_t session_ctr_value;
static uint8_t  ah_slot;
static uint32_t ah_value;

void counter_store_init(void) {
    session_ctr_slot = 0;
    session_ctr_value = 0;
    ah_slot = 0;
    ah_value = 0;

    /* Find highest valid session counter slot */
    uint16_t best_val = 0;
    bool found = false;
    for (uint8_t s = 0; s < EEPROM_SESSION_CTR_SLOTS; s++) {
        uint8_t buf[2];
        uint16_t addr = EEPROM_SESSION_CTR_ADDR + s * (2 + 2); /* 2B data + 2B CRC */
        if (eeprom_record_read(addr, buf, 2)) {
            uint16_t val = (uint16_t)buf[0] | ((uint16_t)buf[1] << 8);
            if (!found || val >= best_val) {
                best_val = val;
                session_ctr_slot = s;
                found = true;
            }
        }
    }
    session_ctr_value = best_val;

    /* Find highest valid Ah accumulator slot */
    uint32_t best_ah = 0;
    found = false;
    for (uint8_t s = 0; s < EEPROM_AH_ACCUM_SLOTS; s++) {
        uint8_t buf[4];
        uint16_t addr = EEPROM_AH_ACCUM_ADDR + s * (4 + 2); /* 4B data + 2B CRC */
        if (eeprom_record_read(addr, buf, 4)) {
            uint32_t val = (uint32_t)buf[0]
                         | ((uint32_t)buf[1] << 8)
                         | ((uint32_t)buf[2] << 16)
                         | ((uint32_t)buf[3] << 24);
            if (!found || val >= best_ah) {
                best_ah = val;
                ah_slot = s;
                found = true;
            }
        }
    }
    ah_value = best_ah;
}

uint16_t counter_get_sessions(void) {
    return session_ctr_value;
}

uint32_t counter_get_total_mah(void) {
    return ah_value;
}

bool counter_increment_session(void) {
    session_ctr_value++;
    session_ctr_slot = (session_ctr_slot + 1) % EEPROM_SESSION_CTR_SLOTS;

    uint8_t buf[2] = {
        (uint8_t)(session_ctr_value & 0xFF),
        (uint8_t)(session_ctr_value >> 8)
    };
    uint16_t addr = EEPROM_SESSION_CTR_ADDR + session_ctr_slot * (2 + 2);
    return eeprom_record_write(addr, buf, 2);
}

bool counter_add_mah(uint32_t mah) {
    ah_value += mah;
    ah_slot = (ah_slot + 1) % EEPROM_AH_ACCUM_SLOTS;

    uint8_t buf[4] = {
        (uint8_t)(ah_value & 0xFF),
        (uint8_t)((ah_value >> 8) & 0xFF),
        (uint8_t)((ah_value >> 16) & 0xFF),
        (uint8_t)(ah_value >> 24)
    };
    uint16_t addr = EEPROM_AH_ACCUM_ADDR + ah_slot * (4 + 2);
    return eeprom_record_write(addr, buf, 4);
}
