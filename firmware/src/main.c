/**
 * main.c — Main entry point and deterministic control loop
 *
 * Init sequence: GPIO → ADC → Timer → Watchdog → EEPROM → Config → Persistence →
 *                Calibration → Measurement → DCDC → Safety → Energy → FSM →
 *                UI → GSM
 *
 * Loop body (10 steps):
 *   1. ADC start + busy-wait (< 100 µs)
 *   2. Measurement update (filter + calibration + plausibility)
 *   3. Safety check (fault injection)
 *   4. Energy management (derating)
 *   5. FSM step (state transitions + DC-DC targets)
 *   6. UI input poll + dispatch (START / STOP / MODE)
 *   7. UI display update (status snapshot)
 *   8. GSM driver step + periodic status report
 *   9. GSM command poll + dispatch (START / STOP / STATUS)
 *  10. Watchdog kick (MUST be last)
 *
 * Worst-case loop < 10 ms (well within WATCHDOG_TIMEOUT_MS = 500 ms).
 */
#include "config/board_config.h"
#include "config/charger_config.h"
#include "config/charger_types.h"
#include "hal/hal_gpio.h"
#include "hal/hal_adc.h"
#include "hal/hal_timer.h"
#include "hal/hal_watchdog.h"
#include "measurement/adc_filter.h"
#include "drivers/dcdc.h"
#include "app/charger_sm.h"
#include "app/safety.h"
#include "app/energy_mgmt.h"
#include "ui/ui_display.h"
#include "ui/ui_input.h"
#include "persist/config_store.h"
#include "persist/session_store.h"
#include "persist/fault_store.h"
#include "persist/eeprom_store.h"
#include "drivers/eeprom.h"
#include "gsm/gsm_driver.h"
#include "gsm/gsm_report.h"
#include "gsm/gsm_commands.h"

/* ── Energy management (real implementation from T032) ───────── */
/* energy_mgmt_update() is called inline below via energy_mgmt.h */

/* ── Selected profile for cycling via UI mode button ─────────── */
static battery_chemistry_t selected_profile = CHEM_FLOODED;

/* ── Active device configuration (loaded from EEPROM or defaults) */
static device_config_t device_cfg;

/* ── Loop timing diagnostics ─────────────────────────────────── */
static uint32_t loop_worst_case_us = 0;

static calibration_t build_calibration(const device_config_t *cfg) {
    return (calibration_t){
        .vext_gain   = cfg->cal_vext_gain,
        .vext_offset = cfg->cal_vext_offset,
        .iout_gain   = cfg->cal_iout_gain,
        .iout_offset = cfg->cal_iout_offset,
        .vint_gain   = cfg->cal_vint_gain,
        .vint_offset = cfg->cal_vint_offset,
    };
}

static void load_config_defaults(device_config_t *cfg) {
    cfg->version              = 0;
    cfg->selected_profile     = CHEM_FLOODED;
    cfg->cal_vext_gain        = 1000;
    cfg->cal_vext_offset      = 0;
    cfg->cal_iout_gain        = 1000;
    cfg->cal_iout_offset      = 0;
    cfg->cal_vint_gain        = 1000;
    cfg->cal_vint_offset      = 0;
    cfg->gsm_report_interval_s = GSM_REPORT_INTERVAL_S;
    cfg->total_sessions       = 0;
    cfg->total_mah            = 0;
    cfg->config_checksum      = 0;
}

int main(void) {
    /* ── Phase 1: Peripheral initialisation ──────────────────── */
    hal_gpio_init();
    hal_adc_init();
    hal_timer_init();
    hal_watchdog_init(WATCHDOG_TIMEOUT_MS);

    /* ── Phase 2: Persistence — load config from EEPROM ─────── */
    eeprom_init();
    if (!config_store_load(&device_cfg)) {
        load_config_defaults(&device_cfg);
        charger_sm_inject_fault(1U << FAULT_EEPROM_CORRUPT);
    }
    selected_profile = device_cfg.selected_profile;
    session_store_init();
    fault_store_init();
    counter_store_init();

    /* ── Phase 3: Subsystem initialisation ───────────────────── */
    calibration_t cal = build_calibration(&device_cfg);
    measurement_init(&cal);
    dcdc_init();
    safety_init();
    energy_mgmt_init();
    charger_sm_init();
    ui_display_init();
    ui_input_init();
    gsm_driver_init();
    gsm_report_init();
    gsm_commands_init();

    /* ── FR-051: Detect watchdog reset at boot ───────────────── */
    if (hal_watchdog_was_reset()) {
        charger_sm_inject_fault(1U << FAULT_WATCHDOG_RESET);
    }

    /* ── Deterministic main loop ─────────────────────────────── */
    for (;;) {
        uint32_t loop_start = hal_timer_get_tick();
        uint32_t tick = loop_start;

        /* 1. Start ADC conversion and wait for result */
        hal_adc_start_conversion();
        while (!hal_adc_conversion_ready()) {
            /* Busy-wait; conversion is << 1 ms on STM32F103 */
        }

        /* 2. Filter / calibrate / plausibility-check all channels */
        measurement_update();
        const measurements_t *m = measurement_get();

        /* 3. Safety check — absolute precedence over all logic */
        uint16_t faults = safety_check(m);
        if (faults) {
            charger_sm_inject_fault(faults);
        }

        /* 4. Energy management — update derating from internal battery */
        energy_mgmt_update(m->vint_mv, m->temp_board_c);
        const internal_battery_t *ib = energy_mgmt_get_state();

        /* 5. FSM step */
        charger_sm_step(m, ib, tick);

        /* 6. UI input polling and dispatch */
        ui_input_update(tick);
        ui_event_t evt = ui_input_get_event();
        if (evt == UI_EVENT_START) {
            charger_sm_request_start(selected_profile);
        } else if (evt == UI_EVENT_STOP) {
            charger_sm_request_stop();
        } else if (evt == UI_EVENT_MODE_NEXT) {
            selected_profile = (battery_chemistry_t)((selected_profile + 1) % CHEM_COUNT);
            device_cfg.selected_profile = selected_profile;
            config_store_save(&device_cfg);
        }

        /* 7. UI display update */
        charger_status_t status = {
            .current_state    = charger_sm_get_state(),
            .measurements     = *m,
            .internal_battery = *ib,
            .active_fault_mask = safety_get_fault_mask(),
            .selected_profile = selected_profile,
            .session_active   = charger_sm_is_session_active(),
            .session_mah      = charger_sm_get_session_mah(),
            .uptime_s         = tick / 1000,
        };
        ui_display_update(&status);

        /* 8. GSM step and periodic status report */
        gsm_driver_step(tick);
        {
            static uint32_t last_gsm_report_tick = 0;
            uint32_t interval_ms = (uint32_t)device_cfg.gsm_report_interval_s * 1000;
            if (interval_ms > 0 && (tick - last_gsm_report_tick) >= interval_ms) {
                gsm_report_status(&status);
                last_gsm_report_tick = tick;
            }
        }

        /* 9. GSM command polling and dispatch */
        gsm_commands_step();
        {
            gsm_command_t gcmd = gsm_commands_get_pending();
            if (gcmd == GSM_CMD_START) {
                bool ok = charger_sm_request_start(selected_profile);
                char ack[160];
                gsm_commands_format_ack(ack, sizeof(ack), "START", ok,
                    ok ? NULL : "Pre-check failed",
                    charger_sm_get_state());
                gsm_driver_send(ack);
            } else if (gcmd == GSM_CMD_STOP) {
                charger_sm_request_stop();
                char ack[160];
                gsm_commands_format_ack(ack, sizeof(ack), "STOP", true,
                    NULL, charger_sm_get_state());
                gsm_driver_send(ack);
            } else if (gcmd == GSM_CMD_STATUS) {
                gsm_report_status(&status);
            }
        }

        /* 10. Update loop timing and kick watchdog — MUST be last */
        {
            uint32_t elapsed = hal_timer_get_tick() - loop_start;
            if (elapsed > loop_worst_case_us) {
                loop_worst_case_us = elapsed;
            }
        }
        hal_watchdog_kick();
    }

    /* Never reached */
    return 0;
}
