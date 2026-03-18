/**
 * test_gsm_commands.c — Tests for GSM driver, reports, and command parsing
 */
#include "../unity/unity.h"
#include "../../firmware/src/config/charger_types.h"
#include "../../firmware/src/config/charger_config.h"
#include <string.h>

/* ── HAL sim stubs for UART ─────────────────────────────────── */
#include "../hal_sim/hal_sim_uart.h"
#include "../hal_sim/hal_sim_timer.h"
#include "../../firmware/src/hal/hal_uart.h"

/* Forward declarations from modules under test */
/* gsm_driver.h */
typedef enum {
    GSM_ABSENT,
    GSM_PROBING,
    GSM_ONLINE,
    GSM_OFFLINE
} gsm_module_state_t;

void               gsm_driver_init(void);
void               gsm_driver_step(uint32_t tick);
gsm_module_state_t gsm_driver_get_state(void);
bool               gsm_driver_send(const char *msg);
bool               gsm_driver_line_available(void);
bool               gsm_driver_read_line(char *buf, uint16_t buf_size);

/* gsm_report.h */
void gsm_report_status(const charger_status_t *status);
void gsm_report_fault(fault_type_t ft, uint16_t value,
                       charger_state_t state, const measurements_t *m);

/* gsm_commands.h */
void          gsm_commands_init(void);
gsm_command_t gsm_commands_parse(const char *line);

/* ─── Tests ─────────────────────────────────────────────────── */

void setUp(void) {
    hal_sim_uart_clear_sent();
    hal_uart_flush_rx();
}

void tearDown(void) {}

/* Helper: bring GSM driver to ONLINE state */
static void bring_online(void) {
    gsm_driver_init();
    gsm_driver_step(0);
    hal_sim_uart_inject_line("OK\r\n");
    gsm_driver_step(100);
    hal_sim_uart_clear_sent(); /* Clear probe AT traffic */
}

/* AT probe on init → OK → ONLINE */
void test_at_probe_detects_module(void) {
    gsm_driver_init();

    /* Driver should have sent AT probe */
    gsm_driver_step(0);

    /* Simulate OK response */
    hal_sim_uart_inject_line("OK\r\n");
    gsm_driver_step(100);

    TEST_ASSERT_EQUAL(GSM_ONLINE, gsm_driver_get_state());
}

/* AT probe timeout → retry → second timeout → ABSENT */
void test_at_probe_timeout_absent(void) {
    gsm_driver_init();
    gsm_driver_step(0);

    /* No response — first timeout triggers retry */
    gsm_driver_step(3500);
    TEST_ASSERT_EQUAL(GSM_PROBING, gsm_driver_get_state());

    /* No response — second timeout → ABSENT */
    gsm_driver_step(7000);
    TEST_ASSERT_EQUAL(GSM_ABSENT, gsm_driver_get_state());
}

/* Online → command timeout → retry → timeout → OFFLINE */
void test_command_timeout_marks_offline(void) {
    gsm_driver_init();
    gsm_driver_step(0);
    hal_sim_uart_inject_line("OK\r\n");
    gsm_driver_step(100);
    TEST_ASSERT_EQUAL(GSM_ONLINE, gsm_driver_get_state());

    /* Send a message; it will issue AT+CMGS */
    gsm_driver_send("test msg");
    gsm_driver_step(200);

    /* No response for 30s + retry + 30s */
    gsm_driver_step(30500);  /* first timeout */
    gsm_driver_step(61000);  /* retry timeout */

    TEST_ASSERT_EQUAL(GSM_OFFLINE, gsm_driver_get_state());
}

/* Status report format */
void test_status_report_format(void) {
    bring_online();

    charger_status_t status = {
        .current_state     = STATE_BULK_CC,
        .selected_profile  = CHEM_AGM,
        .active_fault_mask = 0,
        .session_active    = true,
        .session_mah       = 1200,
        .uptime_s          = 3600,
    };
    status.measurements.vext_mv    = 12800;
    status.measurements.iout_ma    = 1500;
    status.measurements.vint_mv    = 11200;
    status.internal_battery.energy_estimate_pct = 75;

    gsm_report_status(&status);
    gsm_driver_step(200); /* Process queued SMS send */

    /* Check that UART TX buffer contains expected fields */
    uint16_t tx_len = 0;
    const uint8_t *tx_raw = hal_sim_uart_get_sent(&tx_len);
    /* Null-terminate for strstr */
    char tx_buf[512];
    uint16_t copy = tx_len < 511 ? tx_len : 511;
    memcpy(tx_buf, tx_raw, copy);
    tx_buf[copy] = '\0';
    TEST_ASSERT_TRUE(strstr(tx_buf, "BIKECHARGER STATUS") != NULL);
    TEST_ASSERT_TRUE(strstr(tx_buf, "STATE: BULK_CC") != NULL);
    TEST_ASSERT_TRUE(strstr(tx_buf, "VBAT: 12800 mV") != NULL);
    TEST_ASSERT_TRUE(strstr(tx_buf, "IBAT: 1500 mA") != NULL);
}

/* Fault notification format */
void test_fault_notification_format(void) {
    bring_online();

    measurements_t m = {
        .vext_mv = 12000,
        .iout_ma = 3100,
        .vint_mv = 11000,
    };

    gsm_report_fault(FAULT_SHORT_CIRCUIT, 3100, STATE_BULK_CC, &m);
    gsm_driver_step(200); /* Process queued SMS send */

    uint16_t tx_len = 0;
    const uint8_t *tx_raw = hal_sim_uart_get_sent(&tx_len);
    char tx_buf[512];
    uint16_t copy = tx_len < 511 ? tx_len : 511;
    memcpy(tx_buf, tx_raw, copy);
    tx_buf[copy] = '\0';
    TEST_ASSERT_TRUE(strstr(tx_buf, "BIKECHARGER FAULT") != NULL);
    TEST_ASSERT_TRUE(strstr(tx_buf, "TYPE: SHORT_CIRCUIT") != NULL);
}

/* Command parsing */
void test_command_parse_status(void) {
    TEST_ASSERT_EQUAL(GSM_CMD_STATUS, gsm_commands_parse("STATUS"));
    TEST_ASSERT_EQUAL(GSM_CMD_STATUS, gsm_commands_parse("status"));
}

void test_command_parse_start_stop(void) {
    TEST_ASSERT_EQUAL(GSM_CMD_START, gsm_commands_parse("START"));
    TEST_ASSERT_EQUAL(GSM_CMD_STOP, gsm_commands_parse("STOP"));
}

void test_command_parse_unknown(void) {
    TEST_ASSERT_EQUAL(GSM_CMD_NONE, gsm_commands_parse("HELLO"));
    TEST_ASSERT_EQUAL(GSM_CMD_NONE, gsm_commands_parse(""));
}

/* T068: Case-insensitive parsing */
void test_command_parse_case_insensitive(void) {
    TEST_ASSERT_EQUAL(GSM_CMD_START, gsm_commands_parse("start"));
    TEST_ASSERT_EQUAL(GSM_CMD_STOP, gsm_commands_parse("Stop"));
    TEST_ASSERT_EQUAL(GSM_CMD_STATUS, gsm_commands_parse("StAtUs"));
}

/* T068: Command response format */
void gsm_commands_format_ack(char *buf, uint16_t buf_size,
                              const char *verb, bool accepted,
                              const char *reason, charger_state_t state);

void test_command_ack_format_ok(void) {
    char buf[256];
    gsm_commands_format_ack(buf, sizeof(buf), "START", true, NULL, STATE_DETECT);
    TEST_ASSERT_TRUE(strstr(buf, "BIKECHARGER ACK START") != NULL);
    TEST_ASSERT_TRUE(strstr(buf, "RESULT: OK") != NULL);
    TEST_ASSERT_TRUE(strstr(buf, "STATE: DETECT") != NULL);
}

void test_command_ack_format_rejected(void) {
    char buf[256];
    gsm_commands_format_ack(buf, sizeof(buf), "START", false,
                             "Fault active", STATE_FAULT);
    TEST_ASSERT_TRUE(strstr(buf, "RESULT: REJECTED") != NULL);
    TEST_ASSERT_TRUE(strstr(buf, "REASON: Fault active") != NULL);
}

/* ─── Main ──────────────────────────────────────────────────── */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_at_probe_detects_module);
    RUN_TEST(test_at_probe_timeout_absent);
    RUN_TEST(test_command_timeout_marks_offline);
    RUN_TEST(test_status_report_format);
    RUN_TEST(test_fault_notification_format);
    RUN_TEST(test_command_parse_status);
    RUN_TEST(test_command_parse_start_stop);
    RUN_TEST(test_command_parse_unknown);
    RUN_TEST(test_command_parse_case_insensitive);
    RUN_TEST(test_command_ack_format_ok);
    RUN_TEST(test_command_ack_format_rejected);
    return UNITY_END();
}
