/**
 * gsm_report.c — Format and send GSM status/fault reports
 *
 * Message formats per contracts/gsm-protocol.md.
 */
#include "gsm_report.h"
#include "gsm/gsm_driver.h"
#include <stdio.h>
#include <string.h>

#define MSG_BUF_SIZE 256

static const char *state_name(charger_state_t s) {
    static const char *names[] = {
        "BOOT", "SELF_TEST", "IDLE", "DETECT", "PRECHECK",
        "RECOVERY", "BULK_CC", "ABSORPTION_CV", "FLOAT",
        "MAINT_MONITOR", "MAINT_TOPUP", "FAULT", "SHUTDOWN"
    };
    if (s < STATE_COUNT) return names[s];
    return "UNKNOWN";
}

static const char *fault_name(fault_type_t f) {
    static const char *names[] = {
        "NONE", "REVERSE_POLARITY", "SHORT_CIRCUIT", "OVERTEMPERATURE",
        "INTERNAL_UNDERVOLT", "SENSOR_OPEN", "SENSOR_SHORT", "SENSOR_RANGE",
        "INVALID_BATTERY", "TIMEOUT", "EEPROM_CORRUPT", "CALIBRATION",
        "WATCHDOG_RESET", "GSM_OFFLINE"
    };
    if (f < FAULT_TYPE_COUNT) return names[f];
    return "UNKNOWN";
}

static const char *profile_name(battery_chemistry_t c) {
    switch (c) {
    case CHEM_FLOODED: return "FLOODED";
    case CHEM_AGM:     return "AGM";
    case CHEM_GEL:     return "GEL";
    default:           return "UNKNOWN";
    }
}

void gsm_report_init(void) {
    /* No state to init currently */
}

void gsm_report_status(const charger_status_t *status) {
    char buf[MSG_BUF_SIZE];
    int n = snprintf(buf, MSG_BUF_SIZE,
        "BIKECHARGER STATUS\n"
        "STATE: %s\n"
        "VBAT: %u mV\n"
        "IBAT: %u mA\n"
        "VINT: %u mV\n"
        "ENERGY: %u%%\n"
        "PROFILE: %s\n"
        "FAULTS: 0x%04X\n"
        "UPTIME: %lu s",
        state_name(status->current_state),
        (unsigned)status->measurements.vext_mv,
        (unsigned)status->measurements.iout_ma,
        (unsigned)status->measurements.vint_mv,
        (unsigned)status->internal_battery.energy_estimate_pct,
        profile_name(status->selected_profile),
        (unsigned)status->active_fault_mask,
        (unsigned long)status->uptime_s);
    (void)n;
    gsm_driver_send(buf);
}

void gsm_report_fault(fault_type_t ft, uint16_t value,
                       charger_state_t state, const measurements_t *m) {
    char buf[MSG_BUF_SIZE];
    int n = snprintf(buf, MSG_BUF_SIZE,
        "BIKECHARGER FAULT\n"
        "TYPE: %s\n"
        "VALUE: %u\n"
        "STATE: %s\n"
        "VBAT: %u mV\n"
        "IBAT: %u mA\n"
        "VINT: %u mV",
        fault_name(ft),
        (unsigned)value,
        state_name(state),
        (unsigned)m->vext_mv,
        (unsigned)m->iout_ma,
        (unsigned)m->vint_mv);
    (void)n;
    gsm_driver_send(buf);
}
