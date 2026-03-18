/**
 * dcdc.h — DC-DC converter setpoint control
 */
#ifndef DCDC_H
#define DCDC_H

#include <stdint.h>
#include <stdbool.h>

void   dcdc_init(void);
void   dcdc_enable(void);
void   dcdc_disable(void);
void   dcdc_set_target(uint16_t voltage_mv, uint16_t current_ma);
bool   dcdc_is_enabled(void);

#endif /* DCDC_H */
