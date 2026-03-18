/**
 * profiles.h — Compiled default charging profiles
 *
 * Three chemistry profiles: flooded, AGM, GEL.
 * Values from research.md §1 and data-model.md §2.
 * Temperature compensation coefficients per cell.
 */
#ifndef PROFILES_H
#define PROFILES_H

#include "charger_types.h"

/* Flooded lead-acid (conventional, vented) */
static const charging_profile_t PROFILE_FLOODED = {
    .chemistry          = CHEM_FLOODED,
    .min_recover_mv     = 10500,    /* 1.75V/cell × 6 */
    .recovery_exit_mv   = 12000,    /* 2.00V/cell × 6 */
    .recovery_current_ma = 300,     /* 0.05C–0.1C for 6Ah min */
    .recovery_timeout_s = 14400,    /* 4 hours */
    .absorption_mv      = 14700,    /* 2.45V/cell × 6 */
    .absorption_end_ma  = 90,       /* ~0.005C × 18Ah */
    .absorption_timeout_s = 36000,  /* 10 hours */
    .float_mv           = 13800,    /* 2.30V/cell × 6 */
    .maintenance_thresh_mv = 12800, /* ~2.13V/cell */
    .topup_timeout_s    = 1800,     /* 30 minutes */
    .bulk_timeout_s     = 43200,    /* 12 hours */
    .temp_comp_mv_per_c = -5,       /* −5 mV/°C/cell (aggressive) */
    .max_valid_mv       = 15500,    /* 2.58V/cell reject threshold */
    .max_charge_ma      = 2000,     /* Hardware max */
};

/* AGM (Absorbed Glass Mat, sealed) */
static const charging_profile_t PROFILE_AGM = {
    .chemistry          = CHEM_AGM,
    .min_recover_mv     = 10500,
    .recovery_exit_mv   = 12000,
    .recovery_current_ma = 300,
    .recovery_timeout_s = 14400,
    .absorption_mv      = 14500,    /* 2.42V/cell × 6 */
    .absorption_end_ma  = 90,
    .absorption_timeout_s = 28800,  /* 8 hours */
    .float_mv           = 13600,    /* 2.27V/cell × 6 */
    .maintenance_thresh_mv = 12700,
    .topup_timeout_s    = 1800,
    .bulk_timeout_s     = 43200,
    .temp_comp_mv_per_c = -3,       /* −3 mV/°C/cell (moderate) */
    .max_valid_mv       = 15500,
    .max_charge_ma      = 2000,
};

/* GEL (gelled electrolyte, sealed) */
static const charging_profile_t PROFILE_GEL = {
    .chemistry          = CHEM_GEL,
    .min_recover_mv     = 10500,
    .recovery_exit_mv   = 12000,
    .recovery_current_ma = 300,
    .recovery_timeout_s = 14400,
    .absorption_mv      = 14200,    /* 2.37V/cell × 6 */
    .absorption_end_ma  = 90,
    .absorption_timeout_s = 28800,  /* 8 hours */
    .float_mv           = 13500,    /* 2.25V/cell × 6 */
    .maintenance_thresh_mv = 12600,
    .topup_timeout_s    = 1800,
    .bulk_timeout_s     = 43200,
    .temp_comp_mv_per_c = -4,       /* −4 mV/°C/cell */
    .max_valid_mv       = 15500,
    .max_charge_ma      = 2000,
};

/* Array for indexed access by battery_chemistry_t */
static const charging_profile_t *const DEFAULT_PROFILES[CHEM_COUNT] = {
    &PROFILE_FLOODED,
    &PROFILE_AGM,
    &PROFILE_GEL,
};

#endif /* PROFILES_H */
