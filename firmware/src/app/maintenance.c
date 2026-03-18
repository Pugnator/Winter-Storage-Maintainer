/**
 * maintenance.c — Winter maintenance mode
 *
 * Periodic voltage sampling with output disabled during monitoring.
 * Top-up triggered when voltage < profile.maintenance_thresh_mv.
 * Top-up bounded by: voltage ≥ float_mv OR topup_timeout_s elapsed.
 */
#include "maintenance.h"
#include "config/charger_config.h"

static bool active;

void maintenance_init(void) {
    active = false;
}

void maintenance_enter_monitor(void) {
    active = true;
}

bool maintenance_should_topup(uint16_t vext_mv, const charging_profile_t *profile) {
    if (profile == NULL) return false;
    return vext_mv < profile->maintenance_thresh_mv;
}

bool maintenance_topup_done(uint16_t vext_mv, const charging_profile_t *profile,
                            uint32_t elapsed_ms) {
    if (profile == NULL) return true;
    /* Done if voltage recovered to float or topup timeout expired */
    if (vext_mv >= profile->float_mv) return true;
    if (elapsed_ms >= TIMEOUT_MAINTENANCE_TOPUP_MS) return true;
    return false;
}

bool maintenance_is_active(void) {
    return active;
}
