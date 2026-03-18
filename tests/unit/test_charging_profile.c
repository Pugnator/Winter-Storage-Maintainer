/**
 * test_charging_profile.c — Unit tests for charging profile module
 *
 * Covers: profile loading, range-check, temperature compensation at 0/25/40°C.
 */
#include "unity.h"
#include "charging_profile.h"
#include "charger_config.h"

void setUp(void) {
    charging_profile_init();
}

void tearDown(void) { }

/* ── All three profiles load correct thresholds ─────────────────── */
void test_flooded_profile_thresholds(void) {
    const charging_profile_t *p = charging_profile_get(CHEM_FLOODED);
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_EQUAL(CHEM_FLOODED, p->chemistry);
    TEST_ASSERT_EQUAL_UINT16(14700, p->absorption_mv);
    TEST_ASSERT_EQUAL_UINT16(13800, p->float_mv);
    TEST_ASSERT_EQUAL_UINT16(10500, p->min_recover_mv);
    TEST_ASSERT_EQUAL_UINT16(12000, p->recovery_exit_mv);
    TEST_ASSERT_EQUAL_UINT16(2000, p->max_charge_ma);
    TEST_ASSERT_EQUAL_INT8(-5, p->temp_comp_mv_per_c);
}

void test_agm_profile_thresholds(void) {
    const charging_profile_t *p = charging_profile_get(CHEM_AGM);
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_EQUAL(CHEM_AGM, p->chemistry);
    TEST_ASSERT_EQUAL_UINT16(14500, p->absorption_mv);
    TEST_ASSERT_EQUAL_UINT16(13600, p->float_mv);
    TEST_ASSERT_EQUAL_INT8(-3, p->temp_comp_mv_per_c);
}

void test_gel_profile_thresholds(void) {
    const charging_profile_t *p = charging_profile_get(CHEM_GEL);
    TEST_ASSERT_NOT_NULL(p);
    TEST_ASSERT_EQUAL(CHEM_GEL, p->chemistry);
    TEST_ASSERT_EQUAL_UINT16(14200, p->absorption_mv);
    TEST_ASSERT_EQUAL_UINT16(13500, p->float_mv);
    TEST_ASSERT_EQUAL_INT8(-4, p->temp_comp_mv_per_c);
}

/* ── Temperature compensation at different temperatures ─────────── */
void test_temp_comp_25c_no_change(void) {
    /* At reference (25°C): no adjustment */
    uint16_t adjusted = charging_profile_temp_compensate(14700, -5, 25);
    TEST_ASSERT_EQUAL_UINT16(14700, adjusted);
}

void test_temp_comp_0c_increases_voltage(void) {
    /* V_adj = 14700 + 6×(−5)×(0−25) = 14700 + 750 = 15450 */
    /* But must clamp to max_valid_mv − 100 = 15400 */
    uint16_t adjusted = charging_profile_temp_compensate(14700, -5, 0);
    TEST_ASSERT_LESS_OR_EQUAL(MAX_VALID_VOLTAGE_MV - TEMP_COMP_CLAMP_MARGIN_MV, adjusted);
    TEST_ASSERT_EQUAL_UINT16(15400, adjusted);
}

void test_temp_comp_40c_decreases_voltage(void) {
    /* V_adj = 14700 + 6×(−5)×(40−25) = 14700 − 450 = 14250 */
    uint16_t adjusted = charging_profile_temp_compensate(14700, -5, 40);
    TEST_ASSERT_EQUAL_UINT16(14250, adjusted);
}

void test_temp_comp_agm_0c(void) {
    /* AGM: V_adj = 14500 + 6×(−3)×(0−25) = 14500 + 450 = 14950 */
    uint16_t adjusted = charging_profile_temp_compensate(14500, -3, 0);
    TEST_ASSERT_EQUAL_UINT16(14950, adjusted);
}

/* ── Range-check rejects out-of-bounds values ───────────────────── */
void test_invalid_chemistry_returns_null(void) {
    const charging_profile_t *p = charging_profile_get(CHEM_COUNT);
    TEST_ASSERT_NULL(p);
}

/* ── Main ───────────────────────────────────────────────────────── */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_flooded_profile_thresholds);
    RUN_TEST(test_agm_profile_thresholds);
    RUN_TEST(test_gel_profile_thresholds);
    RUN_TEST(test_temp_comp_25c_no_change);
    RUN_TEST(test_temp_comp_0c_increases_voltage);
    RUN_TEST(test_temp_comp_40c_decreases_voltage);
    RUN_TEST(test_temp_comp_agm_0c);
    RUN_TEST(test_invalid_chemistry_returns_null);
    UNITY_END();
}
