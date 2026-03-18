/**
 * test_adc_filter.c — Unit tests for measurement module
 *
 * Covers: median filter, EMA, plausibility, transient override, calibration.
 */
#include "unity.h"
#include "adc_filter.h"
#include "hal_sim_adc.h"
#include "hal_sim_timer.h"
#include "charger_config.h"

void setUp(void) {
    hal_adc_init();
    measurement_init(NULL); /* Default calibration: unity gain, zero offset */
}

void tearDown(void) { }

/* ── Median filter eliminates impulse noise ─────────────────────── */
void test_median_filter_rejects_impulse(void) {
    /* Feed 6 normal readings, 1 spike */
    uint16_t normal_raw = 2048;
    uint16_t spike_raw  = 4000;

    for (int i = 0; i < 6; i++) {
        hal_sim_adc_set_raw(ADC_CH_VEXT, normal_raw);
        measurement_update();
    }
    /* Insert spike */
    hal_sim_adc_set_raw(ADC_CH_VEXT, spike_raw);
    measurement_update();

    const measurements_t *m = measurement_get();
    /* The median of 6×2048 + 1×4000 should be 2048 (spike rejected) */
    uint16_t expected_mv = (uint16_t)((uint32_t)normal_raw * 5273 / 1024);
    TEST_ASSERT_UINT16_WITHIN(100, expected_mv, m->vext_mv);
}

/* ── EMA tracks slow temperature changes ────────────────────────── */
void test_ema_tracks_slow_change(void) {
    /* Start with ADC value for ~25°C, slowly shift to ~35°C */
    /* raw = (temp - (-20)) * 4095 / (80-(-20)) */
    uint16_t raw_25c = (uint16_t)((25 - (-20)) * 4095 / 100); /* ~1842 */
    uint16_t raw_35c = (uint16_t)((35 - (-20)) * 4095 / 100); /* ~2252 */

    /* Prime with 25°C */
    for (int i = 0; i < 20; i++) {
        hal_sim_adc_set_raw(ADC_CH_TEMP_BOARD, raw_25c);
        measurement_update();
    }
    const measurements_t *m = measurement_get();
    TEST_ASSERT_INT_WITHIN(2, 25, m->temp_board_c);

    /* Shift to 35°C over many updates */
    for (int i = 0; i < 50; i++) {
        hal_sim_adc_set_raw(ADC_CH_TEMP_BOARD, raw_35c);
        measurement_update();
    }
    m = measurement_get();
    TEST_ASSERT_INT_WITHIN(3, 35, m->temp_board_c);
}

/* ── Plausibility rejects out-of-range readings ─────────────────── */
void test_plausibility_rejects_overvoltage(void) {
    /* Set voltage above max (17V → raw ~3300+ at our scale) */
    uint16_t high_raw = 4095; /* >17V after scaling */
    for (int i = 0; i < 7; i++) {
        hal_sim_adc_set_raw(ADC_CH_VEXT, high_raw);
        measurement_update();
    }
    const measurements_t *m = measurement_get();
    TEST_ASSERT_FALSE(m->plausible);
    TEST_ASSERT(m->sensor_fault & (1 << ADC_CH_VEXT));
}

void test_plausibility_accepts_normal_readings(void) {
    /* Set all channels to normal mid-range values */
    hal_sim_adc_set_raw(ADC_CH_VEXT, 2048);       /* ~10V */
    hal_sim_adc_set_raw(ADC_CH_IOUT, 1000);        /* ~0.7A */
    hal_sim_adc_set_raw(ADC_CH_VINT, 2048);        /* ~10V internal range check... */
    hal_sim_adc_set_raw(ADC_CH_TEMP_BOARD, 1842);   /* ~25°C */
    hal_sim_adc_set_raw(ADC_CH_TEMP_EXT, 1842);     /* ~25°C */

    for (int i = 0; i < 7; i++) {
        measurement_update();
    }
    const measurements_t *m = measurement_get();
    TEST_ASSERT_TRUE(m->plausible);
    TEST_ASSERT_EQUAL(0, m->sensor_fault);
}

/* ── Raw sample access for transient detection ──────────────────── */
void test_raw_access_returns_latest_sample(void) {
    hal_sim_adc_set_raw(ADC_CH_IOUT, 3500);
    measurement_update();
    TEST_ASSERT_EQUAL_UINT16(3500, measurement_get_raw(ADC_CH_IOUT));
}

/* ── Calibration gain+offset applied correctly ──────────────────── */
void test_calibration_gain_offset(void) {
    /* 0.5% gain error, +10 mV offset */
    calibration_t cal = {
        .vext_gain = 1005, .vext_offset = 10,
        .iout_gain = 1000, .iout_offset = 0,
        .vint_gain = 1000, .vint_offset = 0,
    };
    measurement_init(&cal);

    uint16_t raw = 2048;
    for (int i = 0; i < 7; i++) {
        hal_sim_adc_set_raw(ADC_CH_VEXT, raw);
        hal_sim_adc_set_raw(ADC_CH_IOUT, 0);
        hal_sim_adc_set_raw(ADC_CH_VINT, 2048);
        hal_sim_adc_set_raw(ADC_CH_TEMP_BOARD, 1842);
        hal_sim_adc_set_raw(ADC_CH_TEMP_EXT, 1842);
        measurement_update();
    }
    const measurements_t *m = measurement_get();

    /* Expected: (2048 * 1005/1000 + 10) * 5273/1024 */
    int32_t cal_raw = (int32_t)2048 * 1005 / 1000 + 10;
    uint16_t expected = (uint16_t)(cal_raw * 5273 / 1024);
    TEST_ASSERT_UINT16_WITHIN(50, expected, m->vext_mv);
}

/* ── Main ───────────────────────────────────────────────────────── */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_median_filter_rejects_impulse);
    RUN_TEST(test_ema_tracks_slow_change);
    RUN_TEST(test_plausibility_rejects_overvoltage);
    RUN_TEST(test_plausibility_accepts_normal_readings);
    RUN_TEST(test_raw_access_returns_latest_sample);
    RUN_TEST(test_calibration_gain_offset);
    UNITY_END();
}
