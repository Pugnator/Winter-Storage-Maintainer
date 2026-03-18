/**
 * config_store.h — Double-buffered device configuration persistence
 */
#ifndef CONFIG_STORE_H
#define CONFIG_STORE_H

#include "charger_types.h"
#include <stdbool.h>

bool config_store_load(device_config_t *cfg);
bool config_store_save(const device_config_t *cfg);

#endif /* CONFIG_STORE_H */
