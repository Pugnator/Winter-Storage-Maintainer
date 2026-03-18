/**
 * maintenance.h — Winter maintenance mode control
 *
 * Monitors a fully charged battery, delivers brief top-up pulses
 * when voltage drifts below maintenance threshold.
 */
#ifndef MAINTENANCE_H
#define MAINTENANCE_H

#include "charger_types.h"

void maintenance_init(void);
void maintenance_enter_monitor(void);
bool maintenance_should_topup(uint16_t vext_mv, const charging_profile_t *profile);
bool maintenance_topup_done(uint16_t vext_mv, const charging_profile_t *profile,
                            uint32_t elapsed_ms);
bool maintenance_is_active(void);

#endif /* MAINTENANCE_H */
