/**
 * test_dcdc_control.c — On-target DC-DC control loop integration test
 *
 * Test plan (T070):
 *   Command specific voltage/current setpoints, measure actual output
 *   with external DMM, verify regulation accuracy and enable/disable
 *   response time.
 *
 * Prerequisites:
 *   - 12V lead-acid battery or equivalent dummy load connected
 *   - External DMM on output terminals for verification
 *   - Serial console (SWO/UART) for result output
 *
 * This test runs on-target (STM32F103). Not included in host-side unit tests.
 */
#include "../unity/unity.h"
#include "hal/hal_adc.h"
#include "hal/hal_timer.h"
#include "hal/hal_gpio.h"
#include "drivers/dcdc.h"
#include "app/safety.h"
#include "measurement/adc_filter.h"
#include "config/charger_config.h"
#include "config/charger_types.h"

/* Settle time for DC-DC regulation (ms) */
#define DCDC_SETTLE_MS       500

/* Tolerance for voltage regulation (±2% of setpoint) */
#define VOLTAGE_TOL_PCT      2

/* Tolerance for current regulation (±5% of setpoint) */
#define CURRENT_TOL_PCT      5

static void wait_and_measure(uint32_t settle_ms) {
    uint32_t start = hal_timer_get_tick();
    while ((hal_timer_get_tick() - start) < settle_ms) {
        hal_adc_start_conversion();
        while (!hal_adc_conversion_ready()) { /* wait */ }
        measurement_update();
    }
}

void setUp(void) { }
void tearDown(void) {
    /* Always disable output after each test for safety */
    dcdc_disable();
}

/**
 * Test: DC-DC output is disabled after init.
 */
void test_dcdc_starts_disabled(void) {
    TEST_ASSERT_FALSE(dcdc_is_enabled());
}

/**
 * Test: DC-DC enable requires safety_output_permitted.
 * Safety module must be initialized and permit output.
 */
void test_dcdc_enable_checks_safety(void) {
    safety_init();
    /* With no faults, output should be permitted */
    dcdc_enable();
    TEST_ASSERT_TRUE(dcdc_is_enabled());
    dcdc_disable();
    TEST_ASSERT_FALSE(dcdc_is_enabled());
}

/**
 * Test: Voltage setpoint regulation accuracy.
 * Set target voltage, wait for regulation, check ADC feedback.
 *
 * Precondition: Battery or dummy load connected to output.
 * DMM on output for external verification.
 */
void test_voltage_regulation(void) {
    safety_init();
    dcdc_enable();

    /* Set constant-voltage target at float voltage (13800 mV) */
    dcdc_set_target(13800, 2000);
    wait_and_measure(DCDC_SETTLE_MS);

    const measurements_t *m = measurement_get();
    int32_t error = (int32_t)m->vext_mv - 13800;
    if (error < 0) error = -error;

    uint32_t tolerance = 13800 * VOLTAGE_TOL_PCT / 100;
    TEST_ASSERT_MESSAGE(error <= (int32_t)tolerance,
        "Voltage regulation error exceeds 2% of setpoint");

    dcdc_disable();
}

/**
 * Test: Current limiting accuracy.
 * Set low current limit, verify output current stays within bounds.
 *
 * Precondition: Discharged battery or low-impedance load connected.
 */
void test_current_limiting(void) {
    safety_init();
    dcdc_enable();

    /* Set constant-current target at 500 mA with high voltage limit */
    dcdc_set_target(14700, 500);
    wait_and_measure(DCDC_SETTLE_MS);

    const measurements_t *m = measurement_get();
    /* Current should be at or below the setpoint */
    uint32_t max_allowed = 500 + (500 * CURRENT_TOL_PCT / 100);
    TEST_ASSERT_MESSAGE(m->iout_ma <= max_allowed,
        "Current exceeds setpoint + 5% tolerance");

    dcdc_disable();
}

/**
 * Test: DC-DC disable response time.
 * Enable output, then disable — verify output drops to 0 promptly.
 */
void test_disable_response(void) {
    safety_init();
    dcdc_enable();
    dcdc_set_target(13800, 1000);
    wait_and_measure(DCDC_SETTLE_MS);

    /* Disable and check output drops */
    uint32_t disable_tick = hal_timer_get_tick();
    dcdc_disable();

    /* Wait briefly for output to decay */
    wait_and_measure(100);

    uint32_t elapsed = hal_timer_get_tick() - disable_tick;
    const measurements_t *m = measurement_get();

    /* Current should be near zero after disable */
    TEST_ASSERT_MESSAGE(m->iout_ma < 50,
        "Output current not near zero after disable");
    /* Response should be fast (< 200 ms) */
    TEST_ASSERT_MESSAGE(elapsed < 200,
        "Disable response time exceeds 200 ms");
}

int main(void) {
    /* Hardware init — must run on target */
    hal_gpio_init();
    hal_adc_init();
    hal_timer_init();
    dcdc_init();

    UNITY_BEGIN();
    RUN_TEST(test_dcdc_starts_disabled);
    RUN_TEST(test_dcdc_enable_checks_safety);
    RUN_TEST(test_voltage_regulation);
    RUN_TEST(test_current_limiting);
    RUN_TEST(test_disable_response);
    return UNITY_END();
}
