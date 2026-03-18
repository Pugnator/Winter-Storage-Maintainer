/**
 * fault_store.c — Fault record ring buffer (32 entries at EEPROM)
 *
 * Head pointer at EEPROM_RING_HEAD_ADDR + 8, rotated every 256 writes.
 */
#include "fault_store.h"
#include "eeprom_store.h"
#include "config/charger_config.h"
#include <string.h>

#define FAULT_PAYLOAD_SIZE  (sizeof(fault_record_t) - sizeof(uint16_t))
#define FAULT_HEAD_BASE     (EEPROM_RING_HEAD_ADDR + 8)
#define HEAD_SLOTS          4
#define RECORD_SIZE         ((uint16_t)sizeof(fault_record_t))

static uint8_t head_idx;       /* Next write slot (0..31) */
static uint8_t head_slot;      /* Head pointer EEPROM slot (0..3) */
static uint8_t write_count;    /* Wraps at 256 → rotate slot */
static uint8_t stored_count;   /* Valid entries (0..32) */

void fault_store_init(void) {
    head_idx = 0;
    head_slot = 0;
    write_count = 0;
    stored_count = 0;

    uint8_t best_seq = 0;
    bool found = false;

    for (uint8_t s = 0; s < HEAD_SLOTS; s++) {
        uint8_t buf[2];
        uint16_t addr = FAULT_HEAD_BASE + s * 2;
        if (eeprom_record_read(addr, buf, 2)) {
            if (!found || buf[1] > best_seq) {
                head_idx = buf[0] % EEPROM_FAULT_RING_COUNT;
                best_seq = buf[1];
                head_slot = s;
                found = true;
            }
        }
    }

    stored_count = 0;
    for (uint8_t i = 0; i < EEPROM_FAULT_RING_COUNT; i++) {
        fault_record_t tmp;
        uint16_t addr = EEPROM_FAULT_RING_ADDR + i * RECORD_SIZE;
        if (eeprom_record_read(addr, (uint8_t *)&tmp, FAULT_PAYLOAD_SIZE)) {
            stored_count++;
        }
    }
}

bool fault_store_log(const fault_record_t *record) {
    uint16_t addr = EEPROM_FAULT_RING_ADDR + head_idx * RECORD_SIZE;

    if (!eeprom_record_write(addr, (const uint8_t *)record, FAULT_PAYLOAD_SIZE)) {
        return false;
    }

    head_idx = (head_idx + 1) % EEPROM_FAULT_RING_COUNT;
    if (stored_count < EEPROM_FAULT_RING_COUNT) stored_count++;
    write_count++;

    if (write_count == 0) {
        head_slot = (head_slot + 1) % HEAD_SLOTS;
    }

    uint8_t hdr[2] = { head_idx, write_count };
    uint16_t h_addr = FAULT_HEAD_BASE + head_slot * 2;
    eeprom_record_write(h_addr, hdr, 2);

    return true;
}

uint8_t fault_store_get_count(void) {
    return stored_count;
}
