/**
 * test_energy_mgmt.c — Unit tests for energy management module (US3)
 *
 * Covers: 5-tier derating curve, can_start gate, critical shutdown,
 * energy percentage estimation.
 */
#include "../unity/unity.h"
#include "../../firmware/src/app/energy_mgmt.h"
#include "../../firmware/src/config/charger_config.h"

void setUp(void) { }
void tearDown(void) { }

/* ── Tests ────────────────────────────────────────────────────── */

static void test_full_power_above_tier1(void) {
    energy_mgmt_init();
    energy_mgmt_update(11500, 25); /* Well above DERATING_TIER1_MV */
    TEST_ASSERT_EQUAL_UINT16(DERATING_TIER1_MA, energy_mgmt_get_max_current());
    const internal_battery_t *s = energy_mgmt_get_state();
    TEST_ASSERT_FALSE(s->derating_active);
}

static void test_derating_tier2(void) {
    energy_mgmt_init();
    energy_mgmt_update(10700, 25); /* Between TIER2 and TIER1 */
    TEST_ASSERT_EQUAL_UINT16(DERATING_TIER2_MA, energy_mgmt_get_max_current());
    const internal_battery_t *s = energy_mgmt_get_state();
    TEST_ASSERT_TRUE(s->derating_active);
}

static void test_derating_tier3(void) {
    energy_mgmt_init();
    energy_mgmt_update(10200, 25); /* Between TIER3 and TIER2 */
    TEST_ASSERT_EQUAL_UINT16(DERATING_TIER3_MA, energy_mgmt_get_max_current());
}

static void test_derating_tier4(void) {
    energy_mgmt_init();
    energy_mgmt_update(9700, 25); /* Between TIER4 and TIER3 */
    TEST_ASSERT_EQUAL_UINT16(DERATING_TIER4_MA, energy_mgmt_get_max_current());
}

static void test_derating_critical(void) {
    energy_mgmt_init();
    energy_mgmt_update(9400, 25); /* Below critical */
    TEST_ASSERT_EQUAL_UINT16(DERATING_CRITICAL_MA, energy_mgmt_get_max_current());
}

static void test_can_start_above_minimum(void) {
    energy_mgmt_init();
    energy_mgmt_update(10000, 25); /* Above ENERGY_MIN_START_MV */
    TEST_ASSERT_TRUE(energy_mgmt_can_start());
}

static void test_can_start_below_minimum(void) {
    energy_mgmt_init();
    energy_mgmt_update(9400, 25); /* Below ENERGY_MIN_START_MV (9500) */
    TEST_ASSERT_FALSE(energy_mgmt_can_start());
}

static void test_energy_percentage_full(void) {
    energy_mgmt_init();
    energy_mgmt_update(12600, 25); /* Fully charged 3S lithium */
    const internal_battery_t *s = energy_mgmt_get_state();
    TEST_ASSERT_EQUAL_UINT8(100, s->energy_estimate_pct);
}

static void test_energy_percentage_low(void) {
    energy_mgmt_init();
    energy_mgmt_update(9500, 25); /* Near critical */
    const internal_battery_t *s = energy_mgmt_get_state();
    TEST_ASSERT_TRUE(s->energy_estimate_pct < 30);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_full_power_above_tier1);
    RUN_TEST(test_derating_tier2);
    RUN_TEST(test_derating_tier3);
    RUN_TEST(test_derating_tier4);
    RUN_TEST(test_derating_critical);
    RUN_TEST(test_can_start_above_minimum);
    RUN_TEST(test_can_start_below_minimum);
    RUN_TEST(test_energy_percentage_full);
    RUN_TEST(test_energy_percentage_low);
    return UNITY_END();
}
