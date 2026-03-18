/**
 * test_gsm_module.c — On-target GSM module integration test
 *
 * Test plan (T071):
 *   Verify AT probe detects module presence, send test SMS via CMGS,
 *   parse response, verify timeout handling when module is physically absent.
 *
 * Prerequisites:
 *   - SIM800-compatible GSM module connected to GSM UART
 *   - Valid SIM card inserted with SMS capability
 *   - GSM antenna connected
 *   - Serial console (SWO/UART) for result output
 *
 * This test runs on-target (STM32F103). Not included in host-side unit tests.
 */
#include "../unity/unity.h"
#include "hal/hal_uart.h"
#include "hal/hal_timer.h"
#include "gsm/gsm_driver.h"
#include "config/charger_config.h"

/* Timeout for AT probe response */
#define AT_PROBE_TIMEOUT_MS  5000

/* Timeout waiting for GSM driver to reach a state */
#define STATE_WAIT_TIMEOUT_MS 30000

/* Test phone number — update before running */
#define TEST_DEST_NUMBER     GSM_DEST_NUMBER

static void step_until(uint32_t max_ms) {
    uint32_t start = hal_timer_get_tick();
    while ((hal_timer_get_tick() - start) < max_ms) {
        gsm_driver_step(hal_timer_get_tick());
        hal_timer_delay_ms(10);
    }
}

void setUp(void) { }
void tearDown(void) { }

/**
 * Test: AT probe detects GSM module presence.
 * With a connected module, driver should transition from PROBING to ONLINE.
 */
void test_at_probe_detects_module(void) {
    gsm_driver_init();

    /* Step for enough time to complete AT probe + CREG check */
    step_until(STATE_WAIT_TIMEOUT_MS);

    gsm_state_t state = gsm_driver_get_state();
    /* Module should be either ONLINE (registered) or OFFLINE (not registered) */
    TEST_ASSERT_MESSAGE(
        state == GSM_ONLINE || state == GSM_OFFLINE,
        "GSM driver did not exit PROBING state — module may not be connected");
}

/**
 * Test: SMS send via CMGS completes without error.
 * Sends a test message and verifies the driver does not fault.
 *
 * Precondition: Module is ONLINE with network registration.
 */
void test_sms_send(void) {
    gsm_driver_init();
    step_until(STATE_WAIT_TIMEOUT_MS);

    gsm_state_t state = gsm_driver_get_state();
    if (state != GSM_ONLINE) {
        TEST_IGNORE_MESSAGE("GSM module not ONLINE — cannot test SMS send");
        return;
    }

    /* Queue a test SMS */
    bool queued = gsm_driver_send("TEST: BikeCharger integration test OK");
    TEST_ASSERT_TRUE_MESSAGE(queued, "Failed to queue SMS for sending");

    /* Step for enough time to transmit */
    step_until(GSM_CMGS_TIMEOUT_MS + 5000);

    /* Verify driver is still ONLINE (no error caused state transition) */
    TEST_ASSERT_EQUAL_MESSAGE(GSM_ONLINE, gsm_driver_get_state(),
        "GSM driver left ONLINE state after SMS send attempt");
}

/**
 * Test: Timeout handling when module is physically absent.
 *
 * To run this test, physically disconnect the GSM module before starting.
 * The driver should remain in PROBING or transition to ABSENT.
 */
void test_timeout_without_module(void) {
    gsm_driver_init();

    /* Step for probe interval + timeout */
    step_until(GSM_PROBE_INTERVAL_S * 1000 + GSM_AT_TIMEOUT_MS + 2000);

    gsm_state_t state = gsm_driver_get_state();
    /* Without a module, driver should be ABSENT or still PROBING */
    TEST_ASSERT_MESSAGE(
        state == GSM_ABSENT || state == GSM_PROBING,
        "GSM driver reported ONLINE/OFFLINE without a connected module");
}

int main(void) {
    /* Hardware init — must run on target */
    hal_uart_init(GSM_UART_BAUD);
    hal_timer_init();

    UNITY_BEGIN();
    RUN_TEST(test_at_probe_detects_module);
    RUN_TEST(test_sms_send);
    RUN_TEST(test_timeout_without_module);
    return UNITY_END();
}
