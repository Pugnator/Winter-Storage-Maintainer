/**
 * charger_types.h — Shared type definitions for BikeCharger firmware
 *
 * All enums, structs, and typedefs used across modules.
 * Per data-model.md: 13 states, 14 fault codes, 3 chemistries.
 */
#ifndef CHARGER_TYPES_H
#define CHARGER_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* ── Charger State (FSM) ────────────────────────────────────────── */

typedef enum {
    STATE_BOOT                = 0,
    STATE_SELF_TEST           = 1,
    STATE_IDLE                = 2,
    STATE_DETECT              = 3,
    STATE_PRECHECK            = 4,
    STATE_RECOVERY            = 5,
    STATE_BULK_CC             = 6,
    STATE_ABSORPTION_CV       = 7,
    STATE_FLOAT               = 8,
    STATE_MAINTENANCE_MONITOR = 9,
    STATE_MAINTENANCE_TOPUP   = 10,
    STATE_FAULT               = 11,
    STATE_SHUTDOWN            = 12,
    STATE_COUNT               = 13
} charger_state_t;

/* ── Battery Chemistry ──────────────────────────────────────────── */

typedef enum {
    CHEM_FLOODED = 0,
    CHEM_AGM     = 1,
    CHEM_GEL     = 2,
    CHEM_COUNT   = 3
} battery_chemistry_t;

/* ── Fault Types ────────────────────────────────────────────────── */

typedef enum {
    FAULT_NONE              = 0,
    FAULT_REVERSE_POLARITY  = 1,
    FAULT_SHORT_CIRCUIT     = 2,
    FAULT_OVERTEMPERATURE   = 3,
    FAULT_INTERNAL_UNDERVOLT = 4,
    FAULT_SENSOR_OPEN       = 5,
    FAULT_SENSOR_SHORT      = 6,
    FAULT_SENSOR_RANGE      = 7,
    FAULT_INVALID_BATTERY   = 8,
    FAULT_TIMEOUT           = 9,
    FAULT_EEPROM_CORRUPT    = 10,
    FAULT_CALIBRATION       = 11,
    FAULT_WATCHDOG_RESET    = 12,
    FAULT_GSM_OFFLINE       = 13,
    FAULT_TYPE_COUNT        = 14
} fault_type_t;

/* ── Session Outcome ────────────────────────────────────────────── */

typedef enum {
    OUTCOME_COMPLETED      = 0,
    OUTCOME_USER_STOPPED   = 1,
    OUTCOME_FAULT_ABORTED  = 2,
    OUTCOME_ENERGY_DEPLETED = 3
} session_outcome_t;

/* ── Measurements (RAM, updated each loop) ──────────────────────── */

typedef struct {
    uint16_t vext_mv;       /* External battery voltage (calibrated, filtered) */
    uint16_t iout_ma;       /* Output current (calibrated, filtered) */
    uint16_t vint_mv;       /* Internal battery voltage (calibrated, filtered) */
    int8_t   temp_board_c;  /* Board temperature (filtered) */
    int8_t   temp_ext_c;    /* External temperature (filtered) */
    bool     plausible;     /* True if all readings are within plausible ranges */
    uint8_t  sensor_fault;  /* Bitmask of channels with plausibility failures */
} measurements_t;

/* ── Internal Battery State (RAM) ───────────────────────────────── */

typedef struct {
    uint16_t voltage_mv;        /* Filtered pack voltage */
    int8_t   temperature_c;     /* Pack temperature */
    uint8_t  energy_estimate_pct; /* Remaining energy 0–100% */
    bool     derating_active;   /* True if charge current is being derated */
    uint16_t derating_max_ma;   /* Current limit imposed by derating */
} internal_battery_t;

/* ── Charging Profile ───────────────────────────────────────────── */

typedef struct {
    battery_chemistry_t chemistry;
    uint16_t min_recover_mv;
    uint16_t recovery_exit_mv;
    uint16_t recovery_current_ma;
    uint32_t recovery_timeout_s;
    uint16_t absorption_mv;
    uint16_t absorption_end_ma;
    uint32_t absorption_timeout_s;
    uint16_t float_mv;
    uint16_t maintenance_thresh_mv;
    uint32_t topup_timeout_s;
    uint32_t bulk_timeout_s;
    int8_t   temp_comp_mv_per_c;  /* Per cell, negative */
    uint16_t max_valid_mv;
    uint16_t max_charge_ma;
} charging_profile_t;

/* ── Charge Session (24 bytes, EEPROM-persisted) ────────────────── */

typedef struct {
    uint16_t session_id;
    battery_chemistry_t profile;
    uint16_t start_voltage_mv;
    uint16_t start_internal_mv;
    uint16_t end_voltage_mv;
    uint32_t mah_delivered;
    uint16_t stages_visited;     /* Bitmask of charger_state_t values */
    session_outcome_t outcome;
    uint16_t fault_code;         /* Fault mask at abort, 0 if completed */
    uint32_t duration_s;
    uint16_t crc;
} charge_session_t;

/* ── Fault Record (10 bytes, EEPROM-persisted) ──────────────────── */

typedef struct {
    uint16_t       fault_counter;  /* Monotonic counter (pseudo-timestamp) */
    fault_type_t   fault_type;
    uint16_t       trigger_value;  /* mV or mA that triggered the fault */
    charger_state_t state_at_fault;
    uint16_t       crc;
} fault_record_t;

/* ── Calibration Constants ──────────────────────────────────────── */

typedef struct {
    int16_t vext_gain;    /* 1/1000 scale */
    int16_t vext_offset;  /* mV */
    int16_t iout_gain;    /* 1/1000 scale */
    int16_t iout_offset;  /* mA */
    int16_t vint_gain;    /* 1/1000 scale */
    int16_t vint_offset;  /* mV */
} calibration_t;

/* ── Device Configuration (~30 bytes, EEPROM double-buffered) ──── */

typedef struct {
    uint8_t             version;
    battery_chemistry_t selected_profile;
    int16_t cal_vext_gain;
    int16_t cal_vext_offset;
    int16_t cal_iout_gain;
    int16_t cal_iout_offset;
    int16_t cal_vint_gain;
    int16_t cal_vint_offset;
    uint16_t gsm_report_interval_s;
    uint16_t total_sessions;
    uint32_t total_mah;
    uint16_t config_checksum;
    uint16_t crc;
} device_config_t;

/* ── Charger Status (aggregate view for UI/GSM, RAM-only) ──────── */

typedef struct {
    charger_state_t     current_state;
    measurements_t      measurements;
    internal_battery_t  internal_battery;
    uint16_t            active_fault_mask;
    battery_chemistry_t selected_profile;
    bool                session_active;
    uint32_t            session_mah;
    uint32_t            uptime_s;
} charger_status_t;

/* ── GSM Command Types ──────────────────────────────────────────── */

typedef enum {
    GSM_CMD_NONE   = 0,
    GSM_CMD_STATUS = 1,
    GSM_CMD_START  = 2,
    GSM_CMD_STOP   = 3
} gsm_command_t;

/* ── UI Events ──────────────────────────────────────────────────── */

typedef enum {
    UI_EVENT_NONE      = 0,
    UI_EVENT_START     = 1,
    UI_EVENT_STOP      = 2,
    UI_EVENT_MODE_NEXT = 3
} ui_event_t;

#endif /* CHARGER_TYPES_H */
