/**
 * fault_store.h — Fault record ring buffer persistence (32 entries)
 */
#ifndef FAULT_STORE_H
#define FAULT_STORE_H

#include "charger_types.h"
#include <stdbool.h>

void    fault_store_init(void);
bool    fault_store_log(const fault_record_t *record);
uint8_t fault_store_get_count(void);

#endif /* FAULT_STORE_H */
