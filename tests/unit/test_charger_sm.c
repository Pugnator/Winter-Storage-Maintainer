/**
 * test_charger_sm.c — Unit tests for charger state machine
 *
 * Covers: BOOT→SELF_TEST→IDLE, IDLE→DETECT→PRECHECK→BULK→ABS→FLOAT,
 * timeout guards, stop command, invalid transitions.
 */
#include "unity.h"
#include "charger_sm.h"
#include "hal_timer.h"
#include "hal_gpio.h"
#include "hal_sim_timer.h"
#include "hal_sim_gpio.h"
#include "charger_config.h"

static measurements_t test_meas;
static internal_battery_t test_ib;

void setUp(void) {
    hal_timer_init();
    hal_gpio_init();
    charger_sm_init();

    /* Default: healthy measurements */
    test_meas = (measurements_t){
        .vext_mv = 12600,
        .iout_ma = 0,
        .vint_mv = 12000,
        .temp_board_c = 25,
        .temp_ext_c = 25,
        .plausible = true,
        .sensor_fault = 0,
    };
    test_ib = (internal_battery_t){
        .voltage_mv = 12000,
        .temperature_c = 25,
        .energy_estimate_pct = 80,
        .derating_active = false,
        .derating_max_ma = 2000,
    };
}

void tearDown(void) { }

/* ── BOOT → SELF_TEST → IDLE sequence ───────────────────────────── */
void test_boot_to_idle_sequence(void) {
    TEST_ASSERT_EQUAL(STATE_BOOT, charger_sm_get_state());

    /* Step through BOOT → SELF_TEST */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_SELF_TEST, charger_sm_get_state());

    /* Step through SELF_TEST → IDLE */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_IDLE, charger_sm_get_state());
}

/* ── Happy path: IDLE → DETECT → PRECHECK → BULK → ABS → FLOAT ── */
void test_happy_path_charge_cycle(void) {
    /* Get to IDLE */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_IDLE, charger_sm_get_state());

    /* Polarity OK */
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);

    /* Request start → DETECT */
    TEST_ASSERT_TRUE(charger_sm_request_start(CHEM_FLOODED));
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_DETECT, charger_sm_get_state());

    /* Battery detected → PRECHECK */
    test_meas.vext_mv = 12600;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_PRECHECK, charger_sm_get_state());

    /* Polarity OK, voltage ≥ bulk threshold → BULK_CC */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_BULK_CC, charger_sm_get_state());

    /* Voltage reaches absorption → ABSORPTION_CV */
    test_meas.vext_mv = 14700;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_ABSORPTION_CV, charger_sm_get_state());

    /* Current tapers to absorption end → FLOAT */
    test_meas.iout_ma = 80;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_FLOAT, charger_sm_get_state());
}

/* ── Stop command from any active state → IDLE ──────────────────── */
void test_stop_from_bulk(void) {
    /* Get to BULK */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    test_meas.vext_mv = 12600;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_BULK_CC, charger_sm_get_state());

    /* Stop */
    charger_sm_request_stop();
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_IDLE, charger_sm_get_state());
}

/* ── Timeout guard triggers FAULT ───────────────────────────────── */
void test_detect_timeout_triggers_fault(void) {
    /* Get to IDLE then DETECT */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_DETECT, charger_sm_get_state());

    /* No battery (voltage too low) */
    test_meas.vext_mv = 0;

    /* Advance time past the DETECT timeout */
    hal_sim_timer_advance_tick(TIMEOUT_DETECT_MS + 1);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_FAULT, charger_sm_get_state());
}

/* ── Invalid transition: IDLE → BULK_CC directly is impossible ──── */
void test_cannot_skip_to_bulk(void) {
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_IDLE, charger_sm_get_state());

    /* Without request_start, state stays IDLE regardless of voltage */
    test_meas.vext_mv = 14700;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_IDLE, charger_sm_get_state());
}

/* ── PRECHECK → RECOVERY when voltage in recovery range (US5) ──── */
void test_precheck_routes_to_recovery(void) {
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());

    /* Battery at recovery voltage range: above min_recover, below recovery_exit */
    test_meas.vext_mv = 11000;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick()); /* detect→precheck */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick()); /* precheck→recovery */
    TEST_ASSERT_EQUAL(STATE_RECOVERY, charger_sm_get_state());
}

/* ── RECOVERY → BULK_CC when voltage ≥ recovery_exit_mv (US5) ──── */
void test_recovery_to_bulk_on_voltage_rise(void) {
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());

    test_meas.vext_mv = 11000;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_RECOVERY, charger_sm_get_state());

    /* Voltage rises above recovery exit */
    test_meas.vext_mv = 12200;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_BULK_CC, charger_sm_get_state());
}

/* ── PRECHECK → FAULT when voltage < min_recover_mv (US5) ──────── */
void test_deeply_discharged_rejected(void) {
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());

    /* Battery at very low voltage — below min_recover_mv */
    test_meas.vext_mv = 8000;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick()); /* detect→precheck */
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick()); /* precheck→fault */
    TEST_ASSERT_EQUAL(STATE_FAULT, charger_sm_get_state());
}

/* ── RECOVERY timeout → FAULT (US5) ────────────────────────────── */
void test_recovery_timeout_triggers_fault(void) {
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    hal_sim_gpio_set_input(GPIO_POLARITY_SENSE, true);
    charger_sm_request_start(CHEM_FLOODED);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());

    test_meas.vext_mv = 11000;
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_RECOVERY, charger_sm_get_state());

    /* Advance way past recovery timeout (4 hours in ms) */
    hal_sim_timer_advance_tick(4UL * 3600 * 1000 + 1);
    charger_sm_step(&test_meas, &test_ib, hal_timer_get_tick());
    TEST_ASSERT_EQUAL(STATE_FAULT, charger_sm_get_state());
}

/* ── Main ───────────────────────────────────────────────────────── */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_boot_to_idle_sequence);
    RUN_TEST(test_happy_path_charge_cycle);
    RUN_TEST(test_stop_from_bulk);
    RUN_TEST(test_detect_timeout_triggers_fault);
    RUN_TEST(test_cannot_skip_to_bulk);
    RUN_TEST(test_precheck_routes_to_recovery);
    RUN_TEST(test_recovery_to_bulk_on_voltage_rise);
    RUN_TEST(test_deeply_discharged_rejected);
    RUN_TEST(test_recovery_timeout_triggers_fault);
    UNITY_END();
}
