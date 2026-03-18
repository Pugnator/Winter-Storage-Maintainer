/**
 * calibration.c — Calibration constant application
 *
 * Gain stored as 1/1000: raw * gain / 1000 + offset
 */
#include "calibration.h"

int32_t calibration_apply_vext(uint16_t raw, const calibration_t *cal) {
    return (int32_t)raw * cal->vext_gain / 1000 + cal->vext_offset;
}

int32_t calibration_apply_iout(uint16_t raw, const calibration_t *cal) {
    return (int32_t)raw * cal->iout_gain / 1000 + cal->iout_offset;
}

int32_t calibration_apply_vint(uint16_t raw, const calibration_t *cal) {
    return (int32_t)raw * cal->vint_gain / 1000 + cal->vint_offset;
}
