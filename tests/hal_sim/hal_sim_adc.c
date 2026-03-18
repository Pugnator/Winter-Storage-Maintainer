/**
 * hal_sim_adc.c — Simulated ADC for host-side testing
 */
#include "hal_adc.h"
#include <string.h>

static uint16_t sim_raw[ADC_CH_COUNT];
static bool     sim_ready = true;

/* ── HAL interface implementation ───────────────────────────────── */
void hal_adc_init(void) {
    memset(sim_raw, 0, sizeof(sim_raw));
    sim_ready = true;
}

uint16_t hal_adc_read_raw(adc_channel_t ch) {
    if (ch < ADC_CH_COUNT) return sim_raw[ch];
    return 0;
}

void hal_adc_start_conversion(void) {
    sim_ready = true;
}

bool hal_adc_conversion_ready(void) {
    return sim_ready;
}

/* ── Injection functions for tests ──────────────────────────────── */
void hal_sim_adc_set_raw(adc_channel_t ch, uint16_t value) {
    if (ch < ADC_CH_COUNT) sim_raw[ch] = value;
}

uint16_t hal_sim_adc_get_raw(adc_channel_t ch) {
    if (ch < ADC_CH_COUNT) return sim_raw[ch];
    return 0;
}

void hal_sim_adc_set_ready(bool ready) {
    sim_ready = ready;
}
