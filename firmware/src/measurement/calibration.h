/**
 * calibration.h — Calibration constant application
 */
#ifndef CALIBRATION_H
#define CALIBRATION_H

#include "charger_types.h"
#include <stdint.h>

/* Apply gain+offset calibration to raw ADC reading.
 * result = (raw * gain / 1000) + offset
 * Returns calibrated raw equivalent (still in ADC counts). */
int32_t calibration_apply_vext(uint16_t raw, const calibration_t *cal);
int32_t calibration_apply_iout(uint16_t raw, const calibration_t *cal);
int32_t calibration_apply_vint(uint16_t raw, const calibration_t *cal);

#endif /* CALIBRATION_H */
