/**
 * test_adc_calibration.c — On-target ADC calibration integration test
 *
 * Test plan (T069):
 *   Apply known reference voltages to each ADC channel via bench supply,
 *   read calibrated values, verify accuracy within ±1% of full-scale.
 *
 * Prerequisites:
 *   - Bench power supply connected to VEXT, VINT inputs
 *   - Known load for IOUT channel
 *   - Calibration constants written to EEPROM
 *   - Serial console (SWO/UART) for result output
 *
 * This test runs on-target (STM32F103). Not included in host-side unit tests.
 */
#include "../unity/unity.h"
#include "hal/hal_adc.h"
#include "hal/hal_timer.h"
#include "measurement/adc_filter.h"
#include "measurement/calibration.h"
#include "config/charger_config.h"
#include "config/charger_types.h"
#include "persist/config_store.h"

/*
 * IMPORTANT: These reference values must match the actual bench supply settings
 * during the test. Update before running on real hardware.
 */
#define REF_VEXT_MV        12000   /* Set bench supply to 12.000 V on battery input */
#define REF_VINT_MV        11500   /* Set bench supply to 11.500 V on internal input */
#define REF_IOUT_MA        1000    /* Set load to draw 1.000 A */

/* ±1% of full-scale tolerance */
#define TOL_VEXT_MV        155     /* 1% of 15500 mV */
#define TOL_VINT_MV        168     /* 1% of 16800 mV */
#define TOL_IOUT_MA        30      /* 1% of 3000 mA */

/* Number of measurement cycles to settle filters */
#define SETTLE_CYCLES      20

static device_config_t test_cfg;

void setUp(void) {
    /* Load calibration from EEPROM */
    config_store_load(&test_cfg);
    calibration_t cal = {
        .vext_gain   = test_cfg.cal_vext_gain,
        .vext_offset = test_cfg.cal_vext_offset,
        .iout_gain   = test_cfg.cal_iout_gain,
        .iout_offset = test_cfg.cal_iout_offset,
        .vint_gain   = test_cfg.cal_vint_gain,
        .vint_offset = test_cfg.cal_vint_offset,
    };
    measurement_init(&cal);

    /* Run several measurement cycles to fill filter windows */
    for (int i = 0; i < SETTLE_CYCLES; i++) {
        hal_adc_start_conversion();
        while (!hal_adc_conversion_ready()) { /* wait */ }
        measurement_update();
        hal_timer_delay_ms(10);
    }
}

void tearDown(void) { }

/**
 * Test: VEXT channel reads within ±1% of known reference voltage.
 * Precondition: Bench supply set to REF_VEXT_MV on battery input.
 */
void test_vext_accuracy(void) {
    const measurements_t *m = measurement_get();
    int32_t error = (int32_t)m->vext_mv - REF_VEXT_MV;

    if (error < 0) error = -error;
    TEST_ASSERT_MESSAGE(error <= TOL_VEXT_MV,
        "VEXT calibration error exceeds 1% of full-scale");
}

/**
 * Test: IOUT channel reads within ±1% of known reference current.
 * Precondition: Load set to draw REF_IOUT_MA.
 */
void test_iout_accuracy(void) {
    const measurements_t *m = measurement_get();
    int32_t error = (int32_t)m->iout_ma - REF_IOUT_MA;

    if (error < 0) error = -error;
    TEST_ASSERT_MESSAGE(error <= TOL_IOUT_MA,
        "IOUT calibration error exceeds 1% of full-scale");
}

/**
 * Test: VINT channel reads within ±1% of known reference voltage.
 * Precondition: Bench supply set to REF_VINT_MV on internal input.
 */
void test_vint_accuracy(void) {
    const measurements_t *m = measurement_get();
    int32_t error = (int32_t)m->vint_mv - REF_VINT_MV;

    if (error < 0) error = -error;
    TEST_ASSERT_MESSAGE(error <= TOL_VINT_MV,
        "VINT calibration error exceeds 1% of full-scale");
}

int main(void) {
    /* Hardware init — must run on target */
    hal_adc_init();
    hal_timer_init();
    eeprom_init();

    UNITY_BEGIN();
    RUN_TEST(test_vext_accuracy);
    RUN_TEST(test_iout_accuracy);
    RUN_TEST(test_vint_accuracy);
    return UNITY_END();
}
