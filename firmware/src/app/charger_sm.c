/**
 * charger_sm.c — Charger finite state machine
 *
 * 13-state FSM per data-model.md. Transition guards, timeouts,
 * entry/exit actions. Never calls HAL directly — sets DC-DC targets.
 */
#include "charger_sm.h"
#include "charging_profile.h"
#include "safety.h"
#include "energy_mgmt.h"
#include "maintenance.h"
#include "dcdc.h"
#include "charger_config.h"
#include "hal_gpio.h"
#include "persist/session_store.h"
#include "persist/fault_store.h"
#include "persist/eeprom_store.h"
#include "gsm/gsm_report.h"
#include "session.h"

/* ── FSM state ──────────────────────────────────────────────────── */
static charger_state_t current_state;
static charger_state_t previous_state;
static uint32_t        state_entry_tick;
static uint16_t        active_fault_mask;
static bool            session_active;
static bool            start_requested;
static bool            stop_requested;
static battery_chemistry_t requested_profile;
static const charging_profile_t *active_profile;
static session_t       current_session;
static uint32_t        session_start_tick;
static uint32_t        last_step_tick;
static uint16_t        fault_counter;

/* ── Helpers ────────────────────────────────────────────────────── */
static void transition_to(charger_state_t next, uint32_t tick) {
    previous_state = current_state;
    current_state = next;
    state_entry_tick = tick;
    if (session_active) {
        session_visit_state(&current_session, next);
    }
}

static uint32_t elapsed_ms(uint32_t tick) {
    return tick - state_entry_tick;
}

/* ── Init ───────────────────────────────────────────────────────── */
void charger_sm_init(void) {
    current_state = STATE_BOOT;
    previous_state = STATE_BOOT;
    state_entry_tick = 0;
    active_fault_mask = 0;
    session_active = false;
    start_requested = false;
    stop_requested = false;
    active_profile = NULL;
    fault_counter = 0;
    last_step_tick = 0;
    session_start_tick = 0;
}

/* ── State handlers ─────────────────────────────────────────────── */
static void handle_boot(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)m; (void)ib;
    /* Initialization assumed complete; proceed to SELF_TEST */
    transition_to(STATE_SELF_TEST, tick);
}

static void handle_self_test(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    /* For now: pass if measurements are plausible */
    if (!m->plausible) {
        if (elapsed_ms(tick) > TIMEOUT_SELF_TEST_MS) {
            active_fault_mask |= (1 << FAULT_SENSOR_RANGE);
            transition_to(STATE_FAULT, tick);
        }
        return;
    }
    transition_to(STATE_IDLE, tick);
}

static void handle_idle(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    if (start_requested) {
        start_requested = false;
        if (ib->voltage_mv >= ENERGY_MIN_START_MV) {
            charging_profile_init();
            active_profile = charging_profile_get(requested_profile);
            if (active_profile != NULL) {
                session_active = true;
                session_start_tick = tick;
                session_create(&current_session, requested_profile,
                               m->vext_mv, ib->voltage_mv);
                transition_to(STATE_DETECT, tick);
            }
        }
    }
}

static void handle_detect(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    /* Check timeout first */
    if (elapsed_ms(tick) > TIMEOUT_DETECT_MS) {
        active_fault_mask |= (1 << FAULT_TIMEOUT);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }
    /* Battery detected if voltage is in plausible range */
    if (m->vext_mv > 2000 && m->vext_mv < active_profile->max_valid_mv) {
        transition_to(STATE_PRECHECK, tick);
    }
}

static void handle_precheck(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    /* Check polarity */
    bool polarity_ok = hal_gpio_read(GPIO_POLARITY_SENSE);
    if (!polarity_ok) {
        active_fault_mask |= (1 << FAULT_REVERSE_POLARITY);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }

    /* Check timeout */
    if (elapsed_ms(tick) > TIMEOUT_PRECHECK_MS) {
        active_fault_mask |= (1 << FAULT_TIMEOUT);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }

    /* Voltage-based routing */
    if (m->vext_mv < active_profile->min_recover_mv) {
        /* Too low — reject */
        active_fault_mask |= (1 << FAULT_INVALID_BATTERY);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
    } else if (m->vext_mv < active_profile->recovery_exit_mv) {
        /* Recovery range */
        dcdc_enable();
        dcdc_set_target(active_profile->recovery_exit_mv, active_profile->recovery_current_ma);
        transition_to(STATE_RECOVERY, tick);
    } else {
        /* Normal range — bulk charge */
        dcdc_enable();
        dcdc_set_target(active_profile->absorption_mv, active_profile->max_charge_ma);
        transition_to(STATE_BULK_CC, tick);
    }
}

static void handle_recovery(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    if (elapsed_ms(tick) > active_profile->recovery_timeout_s * 1000UL) {
        active_fault_mask |= (1 << FAULT_TIMEOUT);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }
    if (m->vext_mv >= active_profile->recovery_exit_mv) {
        dcdc_set_target(active_profile->absorption_mv, active_profile->max_charge_ma);
        transition_to(STATE_BULK_CC, tick);
    }
}

static void handle_bulk_cc(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    if (elapsed_ms(tick) > active_profile->bulk_timeout_s * 1000UL) {
        active_fault_mask |= (1 << FAULT_TIMEOUT);
        dcdc_disable();
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }

    /* Apply temp-compensated absorption voltage */
    uint16_t abs_mv = charging_profile_temp_compensate(
        active_profile->absorption_mv,
        active_profile->temp_comp_mv_per_c,
        m->temp_ext_c);
    dcdc_set_target(abs_mv, active_profile->max_charge_ma);

    if (m->vext_mv >= abs_mv) {
        transition_to(STATE_ABSORPTION_CV, tick);
    }
}

static void handle_absorption_cv(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    if (elapsed_ms(tick) > active_profile->absorption_timeout_s * 1000UL) {
        /* Absorption timeout with no current taper is a fault */
        if (m->iout_ma > active_profile->absorption_end_ma) {
            active_fault_mask |= (1 << FAULT_TIMEOUT);
            dcdc_disable();
            session_active = false;
            transition_to(STATE_FAULT, tick);
            return;
        }
    }

    if (m->iout_ma <= active_profile->absorption_end_ma) {
        /* Current tapered — switch to float */
        uint16_t float_mv = charging_profile_temp_compensate(
            active_profile->float_mv,
            active_profile->temp_comp_mv_per_c,
            m->temp_ext_c);
        dcdc_set_target(float_mv, active_profile->max_charge_ma);
        transition_to(STATE_FLOAT, tick);
    }
}

static void handle_float(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)m; (void)ib; (void)tick;
    /* Float state: hold float voltage. Transition to maintenance
     * is handled in Phase 6 (US4). */
    uint16_t float_mv = charging_profile_temp_compensate(
        active_profile->float_mv,
        active_profile->temp_comp_mv_per_c,
        m->temp_ext_c);
    dcdc_set_target(float_mv, active_profile->max_charge_ma);
}

static void handle_maintenance_monitor(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    dcdc_disable(); /* Output off during monitoring */

    /* Check if voltage drooped below maintenance threshold */
    if (maintenance_should_topup(m->vext_mv, active_profile)) {
        /* Only start topup if energy available */
        if (energy_mgmt_can_start()) {
            dcdc_enable();
            dcdc_set_target(active_profile->float_mv, active_profile->max_charge_ma);
            transition_to(STATE_MAINTENANCE_TOPUP, tick);
        }
    }
}

static void handle_maintenance_topup(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    /* Apply energy derating to top-up current */
    uint16_t max_ma = energy_mgmt_get_max_current();
    dcdc_set_target(active_profile->float_mv, max_ma);

    if (maintenance_topup_done(m->vext_mv, active_profile, elapsed_ms(tick))) {
        dcdc_disable();
        transition_to(STATE_MAINTENANCE_MONITOR, tick);
    }
}

static void log_fault_to_eeprom(const measurements_t *m) {
    /* Find the first set fault bit as the primary fault type */
    fault_type_t primary = FAULT_NONE;
    uint16_t trigger_val = 0;
    for (int i = 1; i < 14; i++) {
        if (active_fault_mask & (1U << i)) {
            primary = (fault_type_t)i;
            break;
        }
    }
    if (primary == FAULT_OVERTEMPERATURE) {
        trigger_val = (uint16_t)m->temp_board_c;
    } else if (primary == FAULT_SHORT_CIRCUIT) {
        trigger_val = m->iout_ma;
    } else {
        trigger_val = m->vext_mv;
    }
    fault_record_t rec = {
        .fault_counter  = fault_counter++,
        .fault_type     = primary,
        .trigger_value  = trigger_val,
        .state_at_fault = previous_state,
        .crc            = 0,
    };
    fault_store_log(&rec);
    gsm_report_fault(primary, trigger_val, previous_state, m);
}

static void finalize_session(const measurements_t *m, session_outcome_t outcome, uint32_t tick) {
    uint32_t duration_s = (tick - session_start_tick) / 1000;
    session_finalize(&current_session, m->vext_mv, outcome, active_fault_mask, duration_s);
    const charge_session_t *rec = session_get_current(&current_session);
    session_store_log(rec);
    counter_increment_session();
    if (rec->mah_delivered > 0) {
        counter_add_mah(rec->mah_delivered);
    }
}

static void handle_fault(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)ib;
    dcdc_disable();

    /* FAULT→IDLE: only when safety module confirms all faults resolved */
    if (safety_get_fault_mask() == 0) {
        active_fault_mask = 0;
        transition_to(STATE_IDLE, tick);
        return;
    }
    (void)m; (void)tick;
}

static void handle_shutdown(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    (void)m; (void)ib;
    dcdc_disable();
    session_active = false;
    if (elapsed_ms(tick) > TIMEOUT_SHUTDOWN_MS) {
        transition_to(STATE_IDLE, tick);
    }
}

/* ── Main step function ─────────────────────────────────────────── */
void charger_sm_step(const measurements_t *m, const internal_battery_t *ib, uint32_t tick) {
    /* Handle stop request from any active state */
    if (stop_requested && current_state != STATE_IDLE &&
        current_state != STATE_BOOT && current_state != STATE_SELF_TEST &&
        current_state != STATE_FAULT && current_state != STATE_SHUTDOWN) {
        stop_requested = false;
        dcdc_disable();
        if (session_active) {
            finalize_session(m, OUTCOME_USER_STOPPED, tick);
        }
        session_active = false;
        transition_to(STATE_IDLE, tick);
        return;
    }
    stop_requested = false;

    /* Handle injected faults from safety module */
    if (active_fault_mask != 0 && current_state != STATE_FAULT &&
        current_state != STATE_BOOT && current_state != STATE_SELF_TEST) {
        dcdc_disable();
        log_fault_to_eeprom(m);
        if (session_active) {
            finalize_session(m, OUTCOME_FAULT_ABORTED, tick);
        }
        session_active = false;
        transition_to(STATE_FAULT, tick);
        return;
    }

    /* Critical energy depleted → SHUTDOWN (T034) */
    if (session_active && ib->voltage_mv < ENERGY_CRITICAL_MV &&
        current_state != STATE_SHUTDOWN) {
        dcdc_disable();
        finalize_session(m, OUTCOME_ENERGY_DEPLETED, tick);
        transition_to(STATE_SHUTDOWN, tick);
        return;
    }

    switch (current_state) {
    case STATE_BOOT:                 handle_boot(m, ib, tick); break;
    case STATE_SELF_TEST:            handle_self_test(m, ib, tick); break;
    case STATE_IDLE:                 handle_idle(m, ib, tick); break;
    case STATE_DETECT:               handle_detect(m, ib, tick); break;
    case STATE_PRECHECK:             handle_precheck(m, ib, tick); break;
    case STATE_RECOVERY:             handle_recovery(m, ib, tick); break;
    case STATE_BULK_CC:              handle_bulk_cc(m, ib, tick); break;
    case STATE_ABSORPTION_CV:        handle_absorption_cv(m, ib, tick); break;
    case STATE_FLOAT:                handle_float(m, ib, tick); break;
    case STATE_MAINTENANCE_MONITOR:  handle_maintenance_monitor(m, ib, tick); break;
    case STATE_MAINTENANCE_TOPUP:    handle_maintenance_topup(m, ib, tick); break;
    case STATE_FAULT:                handle_fault(m, ib, tick); break;
    case STATE_SHUTDOWN:             handle_shutdown(m, ib, tick); break;
    default: break;
    }

    /* Accumulate charge during active charging states */
    if (session_active && last_step_tick > 0) {
        uint32_t dt_ms = tick - last_step_tick;
        if (dt_ms > 0 && dt_ms < 5000) { /* Sanity: skip unreasonable gaps */
            uint32_t dt_s = dt_ms / 1000;
            if (dt_s > 0) {
                session_accumulate(&current_session, m->iout_ma, dt_s);
            }
        }
    }
    last_step_tick = tick;
}

charger_state_t charger_sm_get_state(void) {
    return current_state;
}

bool charger_sm_request_start(battery_chemistry_t profile) {
    if (current_state != STATE_IDLE) return false;
    requested_profile = profile;
    start_requested = true;
    return true;
}

void charger_sm_request_stop(void) {
    stop_requested = true;
}

void charger_sm_inject_fault(uint16_t fault_mask) {
    active_fault_mask |= fault_mask;
}

bool charger_sm_is_session_active(void) {
    return session_active;
}

uint32_t charger_sm_get_session_mah(void) {
    if (!session_active) return 0;
    const charge_session_t *rec = session_get_current(&current_session);
    return rec->mah_delivered;
}
