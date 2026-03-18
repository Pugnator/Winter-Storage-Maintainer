/**
 * adc_filter.h — ADC filtering, plausibility checking, and measurement access
 */
#ifndef ADC_FILTER_H
#define ADC_FILTER_H

#include "charger_types.h"
#include "hal/hal_adc.h"

void                  measurement_init(const calibration_t *cal);
void                  measurement_update(void);
const measurements_t *measurement_get(void);
uint16_t              measurement_get_raw(adc_channel_t ch);

#endif /* ADC_FILTER_H */
