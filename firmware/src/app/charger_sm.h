/**
 * charger_sm.h — Finite state machine engine
 */
#ifndef CHARGER_SM_H
#define CHARGER_SM_H

#include "charger_types.h"

void            charger_sm_init(void);
void            charger_sm_step(const measurements_t *m,
                                const internal_battery_t *ib,
                                uint32_t tick);
charger_state_t charger_sm_get_state(void);
bool            charger_sm_request_start(battery_chemistry_t profile);
void            charger_sm_request_stop(void);
void            charger_sm_inject_fault(uint16_t fault_mask);
bool            charger_sm_is_session_active(void);
uint32_t        charger_sm_get_session_mah(void);

#endif /* CHARGER_SM_H */
