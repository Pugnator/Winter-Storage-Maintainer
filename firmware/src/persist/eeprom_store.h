/**
 * eeprom_store.h — EEPROM persistence core: CRC-16, record I/O
 */
#ifndef EEPROM_STORE_H
#define EEPROM_STORE_H

#include <stdint.h>
#include <stdbool.h>

uint16_t eeprom_crc16(const uint8_t *data, uint16_t len);
bool     eeprom_record_write(uint16_t addr, const uint8_t *data, uint16_t len);
bool     eeprom_record_read(uint16_t addr, uint8_t *data, uint16_t len);
bool     eeprom_record_validate(const uint8_t *data, uint16_t len);

/* Counter persistence (wear-leveled address rotation) */
void     counter_store_init(void);
uint16_t counter_get_sessions(void);
uint32_t counter_get_total_mah(void);
bool     counter_increment_session(void);
bool     counter_add_mah(uint32_t mah);

#endif /* EEPROM_STORE_H */
