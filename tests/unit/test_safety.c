/**
 * test_safety.c — Unit tests for the safety module (US2)
 *
 * Covers: reverse polarity, overcurrent/short-circuit, overtemperature,
 * internal undervoltage, sensor faults, multiple simultaneous faults,
 * fault clearing, and output permission gating.
 */
#include "../unity/unity.h"
#include "../../firmware/src/app/safety.h"
#include "../../firmware/src/config/charger_config.h"
#include "../hal_sim/hal_sim_gpio.h"

void setUp(void) { }
void tearDown(void) { }

/* ── Helpers ──────────────────────────────────────────────────── */

static measurements_t make_normal(void) {
    return (measurements_t){
        .vext_mv      = 12800,
        .iout_ma      = 1000,
        .vint_mv      = 12000,
        .temp_board_c = 25,
        .temp_ext_c   = 25,
        .plausible    = true,
        .sensor_fault = 0,
    };
}

/* ── Tests ────────────────────────────────────────────────────── */

static void test_no_faults_on_normal_readings(void) {
    safety_init();
    measurements_t m = make_normal();
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true); /* Correct polarity */
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_EQUAL_HEX16(0, faults);
    TEST_ASSERT_TRUE(safety_output_permitted());
}

static void test_reverse_polarity_detected(void) {
    safety_init();
    measurements_t m = make_normal();
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, false); /* Reversed */
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_REVERSE_POLARITY, faults);
    TEST_ASSERT_FALSE(safety_output_permitted());
}

static void test_overcurrent_raw_trip(void) {
    safety_init();
    measurements_t m = make_normal();
    m.iout_ma = OCP_RAW_THRESHOLD_MA + 100; /* 3100 mA — exceeds raw OCP */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_SHORT_CIRCUIT, faults);
}

static void test_overtemperature_board(void) {
    safety_init();
    measurements_t m = make_normal();
    m.temp_board_c = OTP_BOARD_LIMIT_C + 1; /* 71°C */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_OVERTEMPERATURE, faults);
}

static void test_overtemperature_external(void) {
    safety_init();
    measurements_t m = make_normal();
    m.temp_ext_c = OTP_EXT_LIMIT_C + 1; /* 61°C */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_OVERTEMPERATURE, faults);
}

static void test_internal_undervoltage(void) {
    safety_init();
    measurements_t m = make_normal();
    m.vint_mv = PLAUSIBILITY_VINT_MIN_MV - 1; /* 5999 mV */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_INTERNAL_UNDERVOLT, faults);
}

static void test_sensor_fault_from_plausibility(void) {
    safety_init();
    measurements_t m = make_normal();
    m.plausible = false;
    m.sensor_fault = 0x01; /* Channel 0 (vext) failed */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    uint16_t faults = safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_SENSOR_RANGE, faults);
}

static void test_multiple_simultaneous_faults(void) {
    safety_init();
    measurements_t m = make_normal();
    m.iout_ma = OCP_RAW_THRESHOLD_MA + 100;
    m.temp_board_c = OTP_BOARD_LIMIT_C + 5;
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, false);
    uint16_t faults = safety_check(&m);
    /* All three faults should be reported */
    TEST_ASSERT_BITS_HIGH(1U << FAULT_REVERSE_POLARITY, faults);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_SHORT_CIRCUIT, faults);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_OVERTEMPERATURE, faults);
    TEST_ASSERT_FALSE(safety_output_permitted());
}

static void test_fault_clear_only_when_resolved(void) {
    safety_init();
    measurements_t m = make_normal();
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, false);
    safety_check(&m);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_REVERSE_POLARITY, safety_get_fault_mask());

    /* Attempt clear while condition still present → should fail */
    bool cleared = safety_clear_fault(FAULT_REVERSE_POLARITY, &m);
    TEST_ASSERT_FALSE(cleared);
    TEST_ASSERT_BITS_HIGH(1U << FAULT_REVERSE_POLARITY, safety_get_fault_mask());

    /* Fix the condition and clear */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    cleared = safety_clear_fault(FAULT_REVERSE_POLARITY, &m);
    TEST_ASSERT_TRUE(cleared);
    TEST_ASSERT_EQUAL_HEX16(0, safety_get_fault_mask());
}

static void test_output_permitted_reflects_fault_mask(void) {
    safety_init();
    TEST_ASSERT_TRUE(safety_output_permitted());

    measurements_t m = make_normal();
    m.temp_board_c = OTP_BOARD_LIMIT_C + 1;
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    safety_check(&m);
    TEST_ASSERT_FALSE(safety_output_permitted());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_no_faults_on_normal_readings);
    RUN_TEST(test_reverse_polarity_detected);
    RUN_TEST(test_overcurrent_raw_trip);
    RUN_TEST(test_overtemperature_board);
    RUN_TEST(test_overtemperature_external);
    RUN_TEST(test_internal_undervoltage);
    RUN_TEST(test_sensor_fault_from_plausibility);
    RUN_TEST(test_multiple_simultaneous_faults);
    RUN_TEST(test_fault_clear_only_when_resolved);
    RUN_TEST(test_output_permitted_reflects_fault_mask);
    return UNITY_END();
}
