/**
 * safety.c — Protection subsystem implementation
 *
 * Checks every main-loop iteration:
 *   FR-019: Reverse polarity via GPIO_POLARITY_SENSE
 *   FR-020: Overcurrent (raw > 3.0A → short circuit)
 *   FR-021: Overtemperature (board > 70°C or external > 60°C)
 *   FR-022: Internal battery undervoltage (< VINT plausibility min)
 *   FR-023: Sensor fault (plausibility bitmask from measurements_t)
 *
 * Fault clearing requires the underlying condition to be resolved.
 */
#include "safety.h"
#include "config/charger_config.h"
#include "hal/hal_gpio.h"

static uint16_t fault_mask;

void safety_init(void) {
    fault_mask = 0;
}

uint16_t safety_check(const measurements_t *m) {
    uint16_t new_faults = 0;

    /* FR-019: Reverse polarity — GPIO low means reversed */
    if (!hal_gpio_read(GPIO_POLARITY_SENSE)) {
        new_faults |= (1U << FAULT_REVERSE_POLARITY);
    }

    /* FR-020: Overcurrent / short circuit — raw current > OCP_RAW */
    if (m->iout_ma > OCP_RAW_THRESHOLD_MA) {
        new_faults |= (1U << FAULT_SHORT_CIRCUIT);
    }

    /* FR-021: Overtemperature — board or external sensor */
    if (m->temp_board_c > OTP_BOARD_LIMIT_C ||
        m->temp_ext_c   > OTP_EXT_LIMIT_C) {
        new_faults |= (1U << FAULT_OVERTEMPERATURE);
    }

    /* FR-022: Internal battery undervoltage */
    if (m->vint_mv < PLAUSIBILITY_VINT_MIN_MV) {
        new_faults |= (1U << FAULT_INTERNAL_UNDERVOLT);
    }

    /* FR-023: Sensor fault from plausibility check */
    if (!m->plausible && m->sensor_fault != 0) {
        new_faults |= (1U << FAULT_SENSOR_RANGE);
    }

    /* Merge new faults into persistent mask */
    fault_mask |= new_faults;

    return fault_mask;
}

uint16_t safety_get_fault_mask(void) {
    return fault_mask;
}

/**
 * Attempt to clear a specific fault. Only succeeds if the underlying
 * physical condition is actually resolved (re-check in real time).
 */
bool safety_clear_fault(fault_type_t type, const measurements_t *m) {
    uint16_t bit = (1U << type);

    /* Fault not active — nothing to clear */
    if (!(fault_mask & bit)) {
        return true;
    }

    /* Verify the condition is actually resolved */
    bool resolved = false;

    switch (type) {
        case FAULT_REVERSE_POLARITY:
            resolved = hal_gpio_read(GPIO_POLARITY_SENSE);
            break;
        case FAULT_SHORT_CIRCUIT:
            resolved = (m->iout_ma <= OCP_RAW_THRESHOLD_MA);
            break;
        case FAULT_OVERTEMPERATURE:
            resolved = (m->temp_board_c <= OTP_BOARD_LIMIT_C &&
                        m->temp_ext_c   <= OTP_EXT_LIMIT_C);
            break;
        case FAULT_INTERNAL_UNDERVOLT:
            resolved = (m->vint_mv >= PLAUSIBILITY_VINT_MIN_MV);
            break;
        case FAULT_SENSOR_RANGE:
        case FAULT_SENSOR_OPEN:
        case FAULT_SENSOR_SHORT:
            resolved = m->plausible;
            break;
        default:
            /* For faults not checked here (timeout, eeprom, etc.),
               allow clear unconditionally — they're injected by their
               owning module which is responsible for validation. */
            resolved = true;
            break;
    }

    if (resolved) {
        fault_mask &= ~bit;
    }

    return resolved;
}

bool safety_output_permitted(void) {
    return fault_mask == 0;
}
