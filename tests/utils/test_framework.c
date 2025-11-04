#include "test_framework.h"
#include <unistd.h>

test_stats_t g_test_stats = {0, 0, 0};

void test_init(void)
{
    g_test_stats.total_tests = 0;
    g_test_stats.passed_tests = 0;
    g_test_stats.failed_tests = 0;
}

void test_sleep_ms(int ms)
{
    usleep(ms * 1000);
}
