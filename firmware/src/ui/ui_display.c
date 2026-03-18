/**
 * ui_display.c — UI display rendering module
 *
 * Renders: state name, voltage, current, faults, internal battery %.
 * Graceful no-op when display hardware is absent.
 */
#include "ui_display.h"
#include "hal/hal_display.h"
#include <stdio.h>

/* ── State name lookup table (13 states) ───────────────────────── */
static const char *state_names[STATE_COUNT] = {
    [STATE_BOOT]                = "BOOT",
    [STATE_SELF_TEST]           = "SELF_TEST",
    [STATE_IDLE]                = "IDLE",
    [STATE_DETECT]              = "DETECT",
    [STATE_PRECHECK]            = "PRECHECK",
    [STATE_RECOVERY]            = "RECOVERY",
    [STATE_BULK_CC]             = "BULK_CC",
    [STATE_ABSORPTION_CV]       = "ABSORPTION",
    [STATE_FLOAT]               = "FLOAT",
    [STATE_MAINTENANCE_MONITOR] = "MAINT_MON",
    [STATE_MAINTENANCE_TOPUP]   = "MAINT_TOP",
    [STATE_FAULT]               = "FAULT",
    [STATE_SHUTDOWN]            = "SHUTDOWN",
};

/* ── Fault name lookup table ───────────────────────────────────── */
static const char *fault_names[FAULT_TYPE_COUNT] = {
    [FAULT_NONE]              = "NONE",
    [FAULT_REVERSE_POLARITY]  = "REV_POL",
    [FAULT_SHORT_CIRCUIT]     = "SHORT",
    [FAULT_OVERTEMPERATURE]   = "OVERTEMP",
    [FAULT_INTERNAL_UNDERVOLT] = "UNDERVOLT",
    [FAULT_SENSOR_OPEN]       = "SNS_OPEN",
    [FAULT_SENSOR_SHORT]      = "SNS_SHORT",
    [FAULT_SENSOR_RANGE]      = "SNS_RANGE",
    [FAULT_INVALID_BATTERY]   = "BAD_BATT",
    [FAULT_TIMEOUT]           = "TIMEOUT",
    [FAULT_EEPROM_CORRUPT]    = "EEPROM",
    [FAULT_CALIBRATION]       = "CAL_ERR",
    [FAULT_WATCHDOG_RESET]    = "WDG_RST",
    [FAULT_GSM_OFFLINE]       = "GSM_OFF",
};

void ui_display_init(void) {
    hal_display_init();
}

const char *ui_state_name(charger_state_t state) {
    if (state < STATE_COUNT) return state_names[state];
    return "UNKNOWN";
}

const char *ui_fault_name(fault_type_t fault) {
    if (fault < FAULT_TYPE_COUNT) return fault_names[fault];
    return "UNKNOWN";
}

void ui_format_voltage(char *buf, size_t len, uint16_t mv) {
    snprintf(buf, len, "%u.%uV", mv / 1000, (mv % 1000) / 100);
}

void ui_format_current(char *buf, size_t len, uint16_t ma) {
    snprintf(buf, len, "%u.%02uA", ma / 1000, (ma % 1000) / 10);
}

void ui_display_update(const charger_status_t *status) {
    char line[21];

    /* Line 0: State and profile */
    snprintf(line, sizeof(line), "%-10s", ui_state_name(status->current_state));
    hal_display_write_line(0, line);

    /* Line 1: External voltage and current */
    char vbuf[10], ibuf[10];
    ui_format_voltage(vbuf, sizeof(vbuf), status->measurements.vext_mv);
    ui_format_current(ibuf, sizeof(ibuf), status->measurements.iout_ma);
    snprintf(line, sizeof(line), "%s %s", vbuf, ibuf);
    hal_display_write_line(1, line);

    /* Line 2: Internal battery */
    snprintf(line, sizeof(line), "Int:%u%% %umV",
             status->internal_battery.energy_estimate_pct,
             status->internal_battery.voltage_mv);
    hal_display_write_line(2, line);

    /* Line 3: Fault info or session mAh */
    if (status->active_fault_mask != 0) {
        /* Show first active fault */
        for (int i = 0; i < FAULT_TYPE_COUNT; i++) {
            if (status->active_fault_mask & (1U << i)) {
                snprintf(line, sizeof(line), "F:%s", ui_fault_name((fault_type_t)i));
                break;
            }
        }
    } else if (status->session_active) {
        snprintf(line, sizeof(line), "%lumAh", (unsigned long)status->session_mah);
    } else {
        snprintf(line, sizeof(line), "Ready");
    }
    hal_display_write_line(3, line);

    hal_display_present();
}
