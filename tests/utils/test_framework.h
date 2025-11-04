#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Test statistics */
typedef struct
{
    int total_tests;
    int passed_tests;
    int failed_tests;
} test_stats_t;

extern test_stats_t g_test_stats;

/* Test assertion macros */
#define TEST_ASSERT(condition, message)                        \
    do                                                         \
    {                                                          \
        g_test_stats.total_tests++;                            \
        if (!(condition))                                      \
        {                                                      \
            printf("  ✗ FAIL: %s\n", message);                 \
            printf("    Line %d in %s\n", __LINE__, __FILE__); \
            g_test_stats.failed_tests++;                       \
            return -1;                                         \
        }                                                      \
        else                                                   \
        {                                                      \
            printf("  ✓ PASS: %s\n", message);                 \
            g_test_stats.passed_tests++;                       \
        }                                                      \
    } while (0)

#define TEST_ASSERT_EQ(a, b, message) \
    TEST_ASSERT((a) == (b), message)

#define TEST_ASSERT_NE(a, b, message) \
    TEST_ASSERT((a) != (b), message)

#define TEST_ASSERT_NULL(ptr, message) \
    TEST_ASSERT((ptr) == NULL, message)

#define TEST_ASSERT_NOT_NULL(ptr, message) \
    TEST_ASSERT((ptr) != NULL, message)

#define TEST_ASSERT_STR_EQ(a, b, message) \
    TEST_ASSERT(strcmp((a), (b)) == 0, message)

/* Test suite macros */
#define TEST_SUITE_START(name) \
    printf("\n=== Test Suite: %s ===\n", name)

#define TEST_CASE(name) \
    printf("\n[Test Case: %s]\n", name)

#define TEST_SUITE_END()                                                  \
    printf("\n=== Test Suite Complete ===\n");                            \
    printf("Total:  %d\n", g_test_stats.total_tests);                     \
    printf("Passed: %d (%.1f%%)\n", g_test_stats.passed_tests,            \
           100.0 * g_test_stats.passed_tests / g_test_stats.total_tests); \
    printf("Failed: %d (%.1f%%)\n", g_test_stats.failed_tests,            \
           100.0 * g_test_stats.failed_tests / g_test_stats.total_tests); \
    return g_test_stats.failed_tests > 0 ? 1 : 0

/* Test utilities */
void test_init(void);
void test_sleep_ms(int ms);

#endif // TEST_FRAMEWORK_H
