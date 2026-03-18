/**
 * test_session.c — Unit tests for session tracking module
 *
 * Covers: mAh accumulation, session encoding, stages_visited, outcome.
 */
#include "unity.h"
#include "session.h"

void setUp(void) { }
void tearDown(void) { }

/* ── mAh accumulation accuracy ──────────────────────────────────── */
void test_mah_accumulation(void) {
    session_t s;
    session_create(&s, CHEM_FLOODED, 12600, 11500);

    /* Simulate 1000 mA for 3600 seconds = 1000 mAh */
    for (uint32_t i = 0; i < 3600; i++) {
        session_accumulate(&s, 1000, 1);
    }
    TEST_ASSERT_EQUAL_UINT32(1000, s.record.mah_delivered);
}

/* ── stages_visited bitmask correctly set ───────────────────────── */
void test_stages_visited(void) {
    session_t s;
    session_create(&s, CHEM_AGM, 12600, 11500);

    session_visit_state(&s, STATE_DETECT);
    session_visit_state(&s, STATE_PRECHECK);
    session_visit_state(&s, STATE_BULK_CC);

    TEST_ASSERT(s.record.stages_visited & (1 << STATE_DETECT));
    TEST_ASSERT(s.record.stages_visited & (1 << STATE_PRECHECK));
    TEST_ASSERT(s.record.stages_visited & (1 << STATE_BULK_CC));
    TEST_ASSERT_FALSE(s.record.stages_visited & (1 << STATE_FLOAT));
}

/* ── Outcome classification ─────────────────────────────────────── */
void test_outcome_completed(void) {
    session_t s;
    session_create(&s, CHEM_GEL, 12600, 11500);
    session_finalize(&s, 13500, OUTCOME_COMPLETED, 0, 7200);
    TEST_ASSERT_EQUAL(OUTCOME_COMPLETED, s.record.outcome);
    TEST_ASSERT_EQUAL_UINT16(0, s.record.fault_code);
    TEST_ASSERT_EQUAL_UINT32(7200, s.record.duration_s);
}

void test_outcome_fault_aborted(void) {
    session_t s;
    session_create(&s, CHEM_FLOODED, 12600, 11500);
    session_finalize(&s, 12000, OUTCOME_FAULT_ABORTED, (1 << FAULT_OVERTEMPERATURE), 300);
    TEST_ASSERT_EQUAL(OUTCOME_FAULT_ABORTED, s.record.outcome);
    TEST_ASSERT(s.record.fault_code & (1 << FAULT_OVERTEMPERATURE));
}

/* ── Session record layout ──────────────────────────────────────── */
void test_session_fields(void) {
    session_t s;
    session_create(&s, CHEM_AGM, 11000, 10500);
    TEST_ASSERT_EQUAL(CHEM_AGM, s.record.profile);
    TEST_ASSERT_EQUAL_UINT16(11000, s.record.start_voltage_mv);
    TEST_ASSERT_EQUAL_UINT16(10500, s.record.start_internal_mv);
}

/* ── Main ───────────────────────────────────────────────────────── */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_mah_accumulation);
    RUN_TEST(test_stages_visited);
    RUN_TEST(test_outcome_completed);
    RUN_TEST(test_outcome_fault_aborted);
    RUN_TEST(test_session_fields);
    UNITY_END();
}
