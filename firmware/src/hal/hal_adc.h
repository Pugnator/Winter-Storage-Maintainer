/**
 * hal_adc.h — ADC hardware abstraction
 */
#ifndef HAL_ADC_H
#define HAL_ADC_H

#include <stdint.h>
#include <stdbool.h>

typedef enum {
    ADC_CH_VEXT       = 0,  /* External battery voltage */
    ADC_CH_IOUT       = 1,  /* Output charge current */
    ADC_CH_VINT       = 2,  /* Internal battery voltage */
    ADC_CH_TEMP_BOARD = 3,  /* Board temperature (NTC) */
    ADC_CH_TEMP_EXT   = 4,  /* External temperature (NTC) */
    ADC_CH_COUNT      = 5
} adc_channel_t;

void     hal_adc_init(void);
uint16_t hal_adc_read_raw(adc_channel_t ch);
void     hal_adc_start_conversion(void);
bool     hal_adc_conversion_ready(void);

#endif /* HAL_ADC_H */
