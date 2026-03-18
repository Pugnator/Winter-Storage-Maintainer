/**
 * charging_profile.h — Chemistry profile selection and temperature compensation
 */
#ifndef CHARGING_PROFILE_H
#define CHARGING_PROFILE_H

#include "charger_types.h"
#include <stdint.h>

void                      charging_profile_init(void);
const charging_profile_t *charging_profile_get(battery_chemistry_t chem);
uint16_t                  charging_profile_temp_compensate(uint16_t nominal_mv,
                                                          int8_t comp_mv_per_c,
                                                          int8_t temp_c);

#endif /* CHARGING_PROFILE_H */
