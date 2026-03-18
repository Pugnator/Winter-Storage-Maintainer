/**
 * energy_mgmt.c — Internal battery energy management and 5-tier derating
 *
 * Monitors the internal lithium battery, estimates remaining energy,
 * and derates charge output current proportionally as energy depletes.
 *
 * Derating tiers (per charger_config.h):
 *   ≥ 11.0 V → 2000 mA (full)
 *   10.5–11.0 V → 1500 mA
 *   10.0–10.5 V → 1000 mA
 *   9.5–10.0 V → 500 mA
 *   < 9.5 V → 0 mA (refuse/terminate)
 */
#include "energy_mgmt.h"
#include "config/charger_config.h"

static internal_battery_t state;

void energy_mgmt_init(void) {
    state.voltage_mv         = 0;
    state.temperature_c      = 25;
    state.energy_estimate_pct = 100;
    state.derating_active    = false;
    state.derating_max_ma    = DERATING_TIER1_MA;
}

/**
 * Estimate energy percentage from open-circuit voltage.
 * Simple linear mapping: 9.0V = 0%, 12.6V = 100% (3S Li-Ion range).
 */
static uint8_t estimate_energy_pct(uint16_t vint_mv) {
    if (vint_mv >= 12600) return 100;
    if (vint_mv <= 9000)  return 0;
    /* Linear: (v - 9000) / (12600 - 9000) × 100 */
    return (uint8_t)(((uint32_t)(vint_mv - 9000) * 100) / 3600);
}

void energy_mgmt_update(uint16_t vint_mv, int8_t temp_c) {
    state.voltage_mv    = vint_mv;
    state.temperature_c = temp_c;
    state.energy_estimate_pct = estimate_energy_pct(vint_mv);

    /* 5-tier derating curve */
    if (vint_mv >= DERATING_TIER1_MV) {
        state.derating_max_ma = DERATING_TIER1_MA;
        state.derating_active = false;
    } else if (vint_mv >= DERATING_TIER2_MV) {
        state.derating_max_ma = DERATING_TIER2_MA;
        state.derating_active = true;
    } else if (vint_mv >= DERATING_TIER3_MV) {
        state.derating_max_ma = DERATING_TIER3_MA;
        state.derating_active = true;
    } else if (vint_mv >= DERATING_TIER4_MV) {
        state.derating_max_ma = DERATING_TIER4_MA;
        state.derating_active = true;
    } else {
        state.derating_max_ma = DERATING_CRITICAL_MA;
        state.derating_active = true;
    }
}

const internal_battery_t *energy_mgmt_get_state(void) {
    return &state;
}

uint16_t energy_mgmt_get_max_current(void) {
    return state.derating_max_ma;
}

bool energy_mgmt_can_start(void) {
    return state.voltage_mv >= ENERGY_MIN_START_MV;
}
