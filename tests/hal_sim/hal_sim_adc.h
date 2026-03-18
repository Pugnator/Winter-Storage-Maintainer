/**
 * hal_sim_adc.h — Test injection/spy for ADC simulation
 */
#ifndef HAL_SIM_ADC_H
#define HAL_SIM_ADC_H

#include "hal_adc.h"

void     hal_sim_adc_set_raw(adc_channel_t ch, uint16_t value);
uint16_t hal_sim_adc_get_raw(adc_channel_t ch);
void     hal_sim_adc_set_ready(bool ready);

#endif /* HAL_SIM_ADC_H */
