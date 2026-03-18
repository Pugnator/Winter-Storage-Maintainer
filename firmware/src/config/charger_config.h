/**
 * charger_config.h — Named thresholds, limits, timing constants
 *
 * All protection limits, plausibility ranges, derating thresholds,
 * timing constants referenced in the firmware. Per Constitution
 * Principle III: No Hidden Magic.
 */
#ifndef CHARGER_CONFIG_H
#define CHARGER_CONFIG_H

#include <stdint.h>

/* ── Protection Limits ──────────────────────────────────────────── */
#define OCP_RAW_THRESHOLD_MA     3000   /* Immediate (unfiltered) OCP trip */
#define OCP_FILTERED_THRESHOLD_MA 2500  /* Filtered overcurrent alarm */
#define MAX_VALID_VOLTAGE_MV     15500  /* Reject battery above this */
#define MIN_VALID_VOLTAGE_MV     0      /* Below = no battery or sensor open */
#define TEMP_COMP_CLAMP_MARGIN_MV 100   /* Clamp adjusted V to max_valid - this */

/* ── Plausibility Ranges ────────────────────────────────────────── */
#define PLAUSIBILITY_VEXT_MIN_MV     0
#define PLAUSIBILITY_VEXT_MAX_MV     17000
#define PLAUSIBILITY_IOUT_MIN_MA     0
#define PLAUSIBILITY_IOUT_MAX_MA     3000
#define PLAUSIBILITY_TEMP_MIN_C      (-20)
#define PLAUSIBILITY_TEMP_MAX_C      80
#define PLAUSIBILITY_VINT_MIN_MV     6000
#define PLAUSIBILITY_VINT_MAX_MV     16800

/* ── Transient Override Thresholds ──────────────────────────────── */
#define TRANSIENT_DI_THRESHOLD_MA    500   /* ΔI > 0.5A/10ms → bypass filter */
#define TRANSIENT_DI_WINDOW_MS       10
#define TRANSIENT_DT_THRESHOLD_C     10    /* ΔT > 10°C/10ms → sensor fault */
#define TRANSIENT_DT_WINDOW_MS       10
#define TRANSIENT_V_COLLAPSE_MV      2000  /* Voltage < 2V = short under load */

/* ── Overtemperature Limits ─────────────────────────────────────── */
#define OTP_BOARD_LIMIT_C            70    /* Board sensor max */
#define OTP_EXT_LIMIT_C              60    /* External/battery sensor max */

/* ── Internal Battery Derating (5 tiers) ────────────────────────── */
#define DERATING_TIER1_MV            11000  /* ≥11.0V → full rate 2000mA */
#define DERATING_TIER1_MA            2000
#define DERATING_TIER2_MV            10500  /* 10.5–11.0V → 1500mA */
#define DERATING_TIER2_MA            1500
#define DERATING_TIER3_MV            10000  /* 10.0–10.5V → 1000mA */
#define DERATING_TIER3_MA            1000
#define DERATING_TIER4_MV             9500  /* 9.5–10.0V → 500mA */
#define DERATING_TIER4_MA             500
/* < 9.5V → refuse to start / terminate (0 mA) */
#define DERATING_CRITICAL_MV          9500
#define DERATING_CRITICAL_MA          0

/* ── Energy Management ──────────────────────────────────────────── */
#define ENERGY_MIN_START_MV          9500   /* Cannot start below this */
#define ENERGY_CRITICAL_MV           9000   /* Running session terminates */

/* ── State Timeouts (default, may be overridden by profile) ─────── */
#define TIMEOUT_BOOT_MS              5000
#define TIMEOUT_SELF_TEST_MS         10000
#define TIMEOUT_DETECT_MS            5000
#define TIMEOUT_PRECHECK_MS          5000
#define TIMEOUT_SHUTDOWN_MS          2000
#define TIMEOUT_MAINTENANCE_TOPUP_MS (30UL * 60 * 1000)  /* 30 min */

/* Profile-driven timeouts have per-chemistry values in profiles.h;
   these are last-resort fallbacks. */
#define TIMEOUT_RECOVERY_MAX_MS      (4UL  * 3600 * 1000)
#define TIMEOUT_BULK_MAX_MS          (12UL * 3600 * 1000)
#define TIMEOUT_ABSORPTION_MAX_MS    (10UL * 3600 * 1000)

/* ── Filter Configuration ───────────────────────────────────────── */
#define MEDIAN_WINDOW_VOLTAGE        7     /* Median filter window for V */
#define MEDIAN_WINDOW_CURRENT        5     /* Median filter window for I */
#define MEDIAN_WINDOW_VINT           5     /* Median filter window for Vint */
#define EMA_ALPHA_TEMP               15    /* EMA α = 0.15 (stored as /100) */
#define EMA_ALPHA_DENOM              100

/* ── GSM Configuration ──────────────────────────────────────────── */
#define GSM_PROBE_INTERVAL_S         60
#define GSM_AT_TIMEOUT_MS            3000
#define GSM_CREG_TIMEOUT_MS          10000
#define GSM_CMGS_TIMEOUT_MS          30000
#define GSM_CMGR_TIMEOUT_MS          10000
#define GSM_CMD_QUEUE_DEPTH          4
#define GSM_DEFAULT_REPORT_S         300   /* 5 min default */
#define GSM_DEST_NUMBER              "+0000000000"  /* Placeholder — set via config */

/* ── UI Configuration ───────────────────────────────────────────── */
#define UI_DEBOUNCE_MS               50

/* ── EEPROM Addresses (per data-model.md memory map) ────────────── */
#define EEPROM_CONFIG_A_ADDR         0x0000
#define EEPROM_CONFIG_B_ADDR         0x0020
#define EEPROM_SESSION_CTR_ADDR      0x0040
#define EEPROM_SESSION_CTR_SLOTS     8
#define EEPROM_AH_ACCUM_ADDR        0x0050
#define EEPROM_AH_ACCUM_SLOTS       4
#define EEPROM_RING_HEAD_ADDR        0x0060
#define EEPROM_SESSION_RING_ADDR     0x0070
#define EEPROM_SESSION_RING_COUNT    16
#define EEPROM_FAULT_RING_ADDR       0x01F0
#define EEPROM_FAULT_RING_COUNT      32

/* ── Temperature Compensation ───────────────────────────────────── */
#define TEMP_COMP_REF_C              25    /* Reference temperature */
#define TEMP_COMP_CELLS              6     /* 6 cells in 12V battery */

#endif /* CHARGER_CONFIG_H */
