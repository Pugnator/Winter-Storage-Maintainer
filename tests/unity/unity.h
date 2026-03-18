/* Unity - Test Framework for C
 * Minimal stub — in a real project, vendor the full Unity source from
 * https://github.com/ThrowTheSwitch/Unity
 *
 * This is a lightweight implementation sufficient for the BikeCharger
 * test suite. For production use, replace with the full Unity release.
 */
#ifndef UNITY_H
#define UNITY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

/* ── Test tracking ──────────────────────────────────────────────── */
extern int unity_tests_run;
extern int unity_tests_failed;
extern int unity_current_failed;
extern const char *unity_current_test;

#define UNITY_BEGIN() \
    do { unity_tests_run = 0; unity_tests_failed = 0; } while(0)

static inline int unity_end(void) {
    printf("\n-----------------------\n");
    printf("%d Tests %d Failures\n", unity_tests_run, unity_tests_failed);
    return (unity_tests_failed > 0) ? 1 : 0;
}
#define UNITY_END() unity_end()

/* setUp/tearDown must be provided by each test file */
extern void setUp(void);
extern void tearDown(void);

#define RUN_TEST(func) \
    do { \
        unity_current_test = #func; \
        unity_current_failed = 0; \
        setUp(); \
        func(); \
        tearDown(); \
        unity_tests_run++; \
        if (unity_current_failed) { \
            unity_tests_failed++; \
        } else { \
            printf("."); \
        } \
    } while(0)

/* ── Assertion macros ───────────────────────────────────────────── */
#define UNITY_FAIL(msg, line) \
    do { \
        printf("\nFAIL: %s (line %d): %s\n", unity_current_test, line, msg); \
        unity_current_failed = 1; \
        return; \
    } while(0)

#define TEST_ASSERT(condition) \
    do { if (!(condition)) UNITY_FAIL("TEST_ASSERT failed: " #condition, __LINE__); } while(0)

#define TEST_ASSERT_TRUE(condition) TEST_ASSERT(condition)
#define TEST_ASSERT_FALSE(condition) TEST_ASSERT(!(condition))

#define TEST_ASSERT_EQUAL(expected, actual) \
    do { if ((expected) != (actual)) { \
        printf("\nFAIL: %s (line %d): Expected %d, got %d\n", \
               unity_current_test, __LINE__, (int)(expected), (int)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_EQUAL_INT(expected, actual) TEST_ASSERT_EQUAL(expected, actual)

#define TEST_ASSERT_EQUAL_UINT16(expected, actual) \
    do { if ((uint16_t)(expected) != (uint16_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected %u, got %u\n", \
               unity_current_test, __LINE__, (unsigned)(uint16_t)(expected), (unsigned)(uint16_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_EQUAL_UINT32(expected, actual) \
    do { if ((uint32_t)(expected) != (uint32_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected %u, got %u\n", \
               unity_current_test, __LINE__, (unsigned)(uint32_t)(expected), (unsigned)(uint32_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_EQUAL_INT8(expected, actual) \
    do { if ((int8_t)(expected) != (int8_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected %d, got %d\n", \
               unity_current_test, __LINE__, (int)(int8_t)(expected), (int)(int8_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_NOT_NULL(pointer) \
    do { if ((pointer) == NULL) UNITY_FAIL("Expected non-NULL", __LINE__); } while(0)

#define TEST_ASSERT_NULL(pointer) \
    do { if ((pointer) != NULL) UNITY_FAIL("Expected NULL", __LINE__); } while(0)

#define TEST_ASSERT_EQUAL_STRING(expected, actual) \
    do { if (strcmp((expected), (actual)) != 0) { \
        printf("\nFAIL: %s (line %d): Expected \"%s\", got \"%s\"\n", \
               unity_current_test, __LINE__, (expected), (actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_INT_WITHIN(delta, expected, actual) \
    do { int _d = (int)(actual) - (int)(expected); \
         if (_d < 0) _d = -_d; \
         if (_d > (int)(delta)) { \
             printf("\nFAIL: %s (line %d): %d not within %d of %d\n", \
                    unity_current_test, __LINE__, (int)(actual), (int)(delta), (int)(expected)); \
             unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_UINT16_WITHIN(delta, expected, actual) \
    TEST_ASSERT_INT_WITHIN(delta, expected, actual)

#define TEST_ASSERT_GREATER_THAN(threshold, actual) \
    do { if ((int)(actual) <= (int)(threshold)) { \
        printf("\nFAIL: %s (line %d): %d not greater than %d\n", \
               unity_current_test, __LINE__, (int)(actual), (int)(threshold)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_LESS_THAN(threshold, actual) \
    do { if ((int)(actual) >= (int)(threshold)) { \
        printf("\nFAIL: %s (line %d): %d not less than %d\n", \
               unity_current_test, __LINE__, (int)(actual), (int)(threshold)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_GREATER_OR_EQUAL(threshold, actual) \
    do { if ((int)(actual) < (int)(threshold)) { \
        printf("\nFAIL: %s (line %d): %d not >= %d\n", \
               unity_current_test, __LINE__, (int)(actual), (int)(threshold)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_LESS_OR_EQUAL(threshold, actual) \
    do { if ((int)(actual) > (int)(threshold)) { \
        printf("\nFAIL: %s (line %d): %d not <= %d\n", \
               unity_current_test, __LINE__, (int)(actual), (int)(threshold)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_BITS(mask, expected, actual) \
    do { if (((uint32_t)(expected) & (uint32_t)(mask)) != ((uint32_t)(actual) & (uint32_t)(mask))) { \
        printf("\nFAIL: %s (line %d): Bits mismatch (mask 0x%X)\n", \
               unity_current_test, __LINE__, (unsigned)(mask)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_FAIL_MESSAGE(msg) UNITY_FAIL(msg, __LINE__)
#define TEST_IGNORE_MESSAGE(msg) \
    do { printf("\nIGNORE: %s: %s\n", unity_current_test, msg); return; } while(0)
#define TEST_IGNORE() TEST_IGNORE_MESSAGE("Ignored")

#define TEST_ASSERT_EQUAL_HEX16(expected, actual) \
    do { if ((uint16_t)(expected) != (uint16_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected 0x%04X, got 0x%04X\n", \
               unity_current_test, __LINE__, (unsigned)(uint16_t)(expected), (unsigned)(uint16_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_BITS_HIGH(mask, actual) \
    do { if (((uint32_t)(actual) & (uint32_t)(mask)) != (uint32_t)(mask)) { \
        printf("\nFAIL: %s (line %d): Expected bits 0x%X high in 0x%X\n", \
               unity_current_test, __LINE__, (unsigned)(mask), (unsigned)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_MESSAGE(condition, msg) \
    do { if (!(condition)) UNITY_FAIL(msg, __LINE__); } while(0)

#define TEST_ASSERT_TRUE_MESSAGE(condition, msg) TEST_ASSERT_MESSAGE(condition, msg)

#define TEST_ASSERT_FALSE_MESSAGE(condition, msg) TEST_ASSERT_MESSAGE(!(condition), msg)

#define TEST_ASSERT_EQUAL_MESSAGE(expected, actual, msg) \
    do { if ((expected) != (actual)) UNITY_FAIL(msg, __LINE__); } while(0)

#define TEST_ASSERT_EQUAL_INT8(expected, actual) \
    do { if ((int8_t)(expected) != (int8_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected %d, got %d\n", \
               unity_current_test, __LINE__, (int)(int8_t)(expected), (int)(int8_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_EQUAL_UINT8(expected, actual) \
    do { if ((uint8_t)(expected) != (uint8_t)(actual)) { \
        printf("\nFAIL: %s (line %d): Expected %u, got %u\n", \
               unity_current_test, __LINE__, (unsigned)(uint8_t)(expected), (unsigned)(uint8_t)(actual)); \
        unity_current_failed = 1; return; \
    } } while(0)

#define TEST_ASSERT_NOT_EQUAL(expected, actual) \
    do { if ((expected) == (actual)) { \
        printf("\nFAIL: %s (line %d): Expected not %d\n", \
               unity_current_test, __LINE__, (int)(expected)); \
        unity_current_failed = 1; return; \
    } } while(0)

#endif /* UNITY_H */
