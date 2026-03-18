/**
 * session.h — Charge session tracking
 */
#ifndef SESSION_H
#define SESSION_H

#include "charger_types.h"

typedef struct {
    charge_session_t record;
    uint32_t accumulated_ma_s;  /* Running sum of mA×seconds */
} session_t;

void session_create(session_t *s, battery_chemistry_t profile,
                    uint16_t start_voltage_mv, uint16_t start_internal_mv);
void session_accumulate(session_t *s, uint16_t current_ma, uint32_t dt_s);
void session_visit_state(session_t *s, charger_state_t state);
void session_finalize(session_t *s, uint16_t end_voltage_mv,
                      session_outcome_t outcome, uint16_t fault_code,
                      uint32_t duration_s);
const charge_session_t *session_get_current(const session_t *s);

#endif /* SESSION_H */
