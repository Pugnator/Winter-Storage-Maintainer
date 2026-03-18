/**
 * energy_mgmt.h — Internal battery energy management and derating
 */
#ifndef ENERGY_MGMT_H
#define ENERGY_MGMT_H

#include "charger_types.h"

void                      energy_mgmt_init(void);
void                      energy_mgmt_update(uint16_t vint_mv, int8_t temp_c);
const internal_battery_t *energy_mgmt_get_state(void);
uint16_t                  energy_mgmt_get_max_current(void);
bool                      energy_mgmt_can_start(void);

#endif /* ENERGY_MGMT_H */
