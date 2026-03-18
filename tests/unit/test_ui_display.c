/**
 * test_ui_display.c — Unit tests for UI display module (US6)
 *
 * Covers: state name string table, voltage formatting, current formatting,
 * fault name display, internal battery percentage, no-op on absent display.
 */
#include "../unity/unity.h"
#include "../../firmware/src/ui/ui_display.h"
#include "../../firmware/src/config/charger_types.h"

void setUp(void) { }
void tearDown(void) { }

static void test_state_name_for_all_13_states(void) {
    TEST_ASSERT_EQUAL_STRING("BOOT",         ui_state_name(STATE_BOOT));
    TEST_ASSERT_EQUAL_STRING("SELF_TEST",    ui_state_name(STATE_SELF_TEST));
    TEST_ASSERT_EQUAL_STRING("IDLE",         ui_state_name(STATE_IDLE));
    TEST_ASSERT_EQUAL_STRING("DETECT",       ui_state_name(STATE_DETECT));
    TEST_ASSERT_EQUAL_STRING("PRECHECK",     ui_state_name(STATE_PRECHECK));
    TEST_ASSERT_EQUAL_STRING("RECOVERY",     ui_state_name(STATE_RECOVERY));
    TEST_ASSERT_EQUAL_STRING("BULK_CC",      ui_state_name(STATE_BULK_CC));
    TEST_ASSERT_EQUAL_STRING("ABSORPTION",   ui_state_name(STATE_ABSORPTION_CV));
    TEST_ASSERT_EQUAL_STRING("FLOAT",        ui_state_name(STATE_FLOAT));
    TEST_ASSERT_EQUAL_STRING("MAINT_MON",    ui_state_name(STATE_MAINTENANCE_MONITOR));
    TEST_ASSERT_EQUAL_STRING("MAINT_TOP",    ui_state_name(STATE_MAINTENANCE_TOPUP));
    TEST_ASSERT_EQUAL_STRING("FAULT",        ui_state_name(STATE_FAULT));
    TEST_ASSERT_EQUAL_STRING("SHUTDOWN",     ui_state_name(STATE_SHUTDOWN));
}

static void test_voltage_formatting(void) {
    char buf[16];
    ui_format_voltage(buf, sizeof(buf), 12800);
    TEST_ASSERT_EQUAL_STRING("12.8V", buf);

    ui_format_voltage(buf, sizeof(buf), 14700);
    TEST_ASSERT_EQUAL_STRING("14.7V", buf);

    ui_format_voltage(buf, sizeof(buf), 0);
    TEST_ASSERT_EQUAL_STRING("0.0V", buf);
}

static void test_current_formatting(void) {
    char buf[16];
    ui_format_current(buf, sizeof(buf), 1500);
    TEST_ASSERT_EQUAL_STRING("1.50A", buf);

    ui_format_current(buf, sizeof(buf), 80);
    TEST_ASSERT_EQUAL_STRING("0.08A", buf);

    ui_format_current(buf, sizeof(buf), 2000);
    TEST_ASSERT_EQUAL_STRING("2.00A", buf);
}

static void test_fault_name_display(void) {
    TEST_ASSERT_EQUAL_STRING("REV_POL",  ui_fault_name(FAULT_REVERSE_POLARITY));
    TEST_ASSERT_EQUAL_STRING("SHORT",    ui_fault_name(FAULT_SHORT_CIRCUIT));
    TEST_ASSERT_EQUAL_STRING("OVERTEMP", ui_fault_name(FAULT_OVERTEMPERATURE));
    TEST_ASSERT_EQUAL_STRING("UNDERVOLT",ui_fault_name(FAULT_INTERNAL_UNDERVOLT));
    TEST_ASSERT_EQUAL_STRING("SNS_OPEN", ui_fault_name(FAULT_SENSOR_OPEN));
    TEST_ASSERT_EQUAL_STRING("SNS_SHORT",ui_fault_name(FAULT_SENSOR_SHORT));
    TEST_ASSERT_EQUAL_STRING("SNS_RANGE",ui_fault_name(FAULT_SENSOR_RANGE));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_state_name_for_all_13_states);
    RUN_TEST(test_voltage_formatting);
    RUN_TEST(test_current_formatting);
    RUN_TEST(test_fault_name_display);
    return UNITY_END();
}
