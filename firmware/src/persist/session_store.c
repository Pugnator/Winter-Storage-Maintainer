/**
 * session_store.c — Session record ring buffer (16 entries at EEPROM)
 *
 * Head pointer at EEPROM_RING_HEAD_ADDR, rotated every 256 writes
 * for wear-leveling of the head pointer byte.
 */
#include "session_store.h"
#include "eeprom_store.h"
#include "config/charger_config.h"
#include <string.h>

#define SESSION_PAYLOAD_SIZE (sizeof(charge_session_t) - sizeof(uint16_t))
#define HEAD_SLOTS           4
#define HEAD_ROTATION_MASK   0xFF  /* Rotate every 256 writes */

static uint8_t head_idx;       /* Next write slot (0..15) */
static uint8_t head_slot;      /* Head pointer EEPROM slot (0..3) */
static uint8_t write_count;    /* Writes before rotating head slot */
static uint8_t stored_count;   /* Valid entries (0..16) */

/**
 * Scan head pointer slots for valid head with highest write_count.
 */
void session_store_init(void) {
    head_idx = 0;
    head_slot = 0;
    write_count = 0;
    stored_count = 0;

    /* Read head pointer: try each of the HEAD_SLOTS positions */
    uint8_t best_seq = 0;
    bool found = false;

    for (uint8_t s = 0; s < HEAD_SLOTS; s++) {
        uint8_t buf[2]; /* [head_idx, sequence_number] */
        uint16_t addr = EEPROM_RING_HEAD_ADDR + s * 2;
        if (eeprom_record_read(addr, buf, 2)) {
            if (!found || buf[1] > best_seq) {
                head_idx = buf[0] % EEPROM_SESSION_RING_COUNT;
                best_seq = buf[1];
                head_slot = s;
                found = true;
            }
        }
    }

    /* Count valid entries by scanning ring */
    stored_count = 0;
    for (uint8_t i = 0; i < EEPROM_SESSION_RING_COUNT; i++) {
        charge_session_t tmp;
        uint16_t addr = EEPROM_SESSION_RING_ADDR + i * (uint16_t)sizeof(charge_session_t);
        if (eeprom_record_read(addr, (uint8_t *)&tmp, SESSION_PAYLOAD_SIZE)) {
            stored_count++;
        }
    }
}

bool session_store_log(const charge_session_t *session) {
    uint16_t addr = EEPROM_SESSION_RING_ADDR +
                    head_idx * (uint16_t)sizeof(charge_session_t);

    if (!eeprom_record_write(addr, (const uint8_t *)session, SESSION_PAYLOAD_SIZE)) {
        return false;
    }

    /* Advance head */
    head_idx = (head_idx + 1) % EEPROM_SESSION_RING_COUNT;
    if (stored_count < EEPROM_SESSION_RING_COUNT) stored_count++;
    write_count++;

    /* Rotate head pointer slot for wear-leveling */
    if (write_count == 0) { /* Wrapped 256 */
        head_slot = (head_slot + 1) % HEAD_SLOTS;
    }

    /* Persist head pointer */
    uint8_t hdr[2] = { head_idx, write_count };
    uint16_t h_addr = EEPROM_RING_HEAD_ADDR + head_slot * 2;
    eeprom_record_write(h_addr, hdr, 2);

    return true;
}

uint8_t session_store_get_count(void) {
    return stored_count;
}
