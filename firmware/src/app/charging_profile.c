/**
 * charging_profile.c — Chemistry profile loading and temperature compensation
 *
 * Loads three compiled-default profiles from profiles.h.
 * Temperature compensation: V_adj = V_nominal + 6 × coeff × (T − 25)
 * Clamped to max_valid_mv − 100mV per data-model.md warning.
 */
#include "charging_profile.h"
#include "profiles.h"
#include "charger_config.h"

static charging_profile_t active_profiles[CHEM_COUNT];

void charging_profile_init(void) {
    active_profiles[CHEM_FLOODED] = PROFILE_FLOODED;
    active_profiles[CHEM_AGM]     = PROFILE_AGM;
    active_profiles[CHEM_GEL]     = PROFILE_GEL;
    /* Future: override from EEPROM here */
}

const charging_profile_t *charging_profile_get(battery_chemistry_t chem) {
    if (chem >= CHEM_COUNT) return NULL;
    return &active_profiles[chem];
}

uint16_t charging_profile_temp_compensate(uint16_t nominal_mv,
                                          int8_t comp_mv_per_c,
                                          int8_t temp_c) {
    /* V_adjusted = V_nominal + TEMP_COMP_CELLS × comp × (T − 25) */
    int32_t delta = (int32_t)TEMP_COMP_CELLS * comp_mv_per_c *
                    (temp_c - TEMP_COMP_REF_C);
    int32_t adjusted = (int32_t)nominal_mv + delta;

    /* Clamp per data-model.md: never exceed max_valid - margin */
    int32_t clamp = (int32_t)MAX_VALID_VOLTAGE_MV - TEMP_COMP_CLAMP_MARGIN_MV;
    if (adjusted > clamp) adjusted = clamp;
    if (adjusted < 0) adjusted = 0;

    return (uint16_t)adjusted;
}
