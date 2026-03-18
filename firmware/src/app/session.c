/**
 * session.c — Charge session tracking and Ah accounting
 *
 * Creates a session record on start, accumulates mAh via current×dt,
 * records visited states as bitmask, and finalizes on completion.
 */
#include "session.h"
#include <string.h>

static uint16_t session_counter = 0;

void session_create(session_t *s, battery_chemistry_t profile,
                    uint16_t start_voltage_mv, uint16_t start_internal_mv) {
    memset(s, 0, sizeof(*s));
    s->record.session_id = session_counter++;
    s->record.profile = profile;
    s->record.start_voltage_mv = start_voltage_mv;
    s->record.start_internal_mv = start_internal_mv;
    s->accumulated_ma_s = 0;
}

void session_accumulate(session_t *s, uint16_t current_ma, uint32_t dt_s) {
    s->accumulated_ma_s += (uint32_t)current_ma * dt_s;
    /* Convert mA·s to mAh: divide by 3600 */
    s->record.mah_delivered = s->accumulated_ma_s / 3600;
}

void session_visit_state(session_t *s, charger_state_t state) {
    if (state < STATE_COUNT) {
        s->record.stages_visited |= (uint16_t)(1 << state);
    }
}

void session_finalize(session_t *s, uint16_t end_voltage_mv,
                      session_outcome_t outcome, uint16_t fault_code,
                      uint32_t duration_s) {
    s->record.end_voltage_mv = end_voltage_mv;
    s->record.outcome = outcome;
    s->record.fault_code = fault_code;
    s->record.duration_s = duration_s;
}

const charge_session_t *session_get_current(const session_t *s) {
    return &s->record;
}
