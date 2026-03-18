/**
 * adc.c — ADC driver for STM32F103 (target build)
 *
 * ADC1 with DMA for 5 channels: VEXT, IOUT, VINT, TEMP_BOARD, TEMP_EXT
 * In host-test builds, hal_sim_adc.c replaces this via the HAL seam.
 */
#ifndef UNIT_TEST

#include "hal_adc.h"
#include "board_config.h"

static uint16_t adc_dma_buf[ADC_NUM_CHANNELS];
static volatile bool conversion_done;

void hal_adc_init(void) {
    /* TODO: Configure ADC1, DMA, channel scan sequence
     * - Enable ADC1 & DMA1 clocks
     * - Configure ADC channels 0-4 in scan mode
     * - Setup DMA1 Channel 1 for ADC1
     * - Calibrate ADC
     */
    conversion_done = false;
}

uint16_t hal_adc_read_raw(adc_channel_t ch) {
    if (ch < ADC_CH_COUNT) return adc_dma_buf[ch];
    return 0;
}

void hal_adc_start_conversion(void) {
    /* TODO: Trigger ADC conversion
     * ADC1->CR2 |= ADC_CR2_SWSTART;
     */
    conversion_done = false;
}

bool hal_adc_conversion_ready(void) {
    /* TODO: Check DMA transfer complete flag */
    return conversion_done;
}

#endif /* !UNIT_TEST */
typedef int _prevent_empty_translation_unit;
