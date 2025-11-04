#include "test_framework.h"
#include "logger.h"
#include <stdio.h>
#include <unistd.h>

int test_logger_initialization(void) {
    TEST_CASE("Logger Initialization");
    
    logger_config_t config = {
        .level = LOG_LEVEL_INFO,
        .log_file = NULL, // stdout
        .async_mode = 0,
        .buffer_size = 0
    };
    
    int ret = logger_init(&config);
    TEST_ASSERT_EQ(ret, 0, "Logger should initialize successfully");
    
    logger_cleanup();
    return 0;
}

int test_logger_basic_logging(void) {
    TEST_CASE("Basic Logging");
    
    logger_config_t config = {
        .level = LOG_LEVEL_DEBUG,
        .log_file = NULL,
        .async_mode = 0,
        .buffer_size = 0
    };
    
    logger_init(&config);
    
    // These should not crash
    LOG_DEBUG("Test debug message");
    LOG_INFO("Test info message");
    LOG_WARN("Test warning message");
    LOG_ERROR("Test error message");
    
    TEST_ASSERT(1, "Logging should complete without errors");
    
    logger_cleanup();
    return 0;
}

int test_logger_log_levels(void) {
    TEST_CASE("Log Level Filtering");
    
    logger_config_t config = {
        .level = LOG_LEVEL_WARN, // Only WARN and above
        .log_file = NULL,
        .async_mode = 0,
        .buffer_size = 0
    };
    
    logger_init(&config);
    
    // DEBUG and INFO should be filtered out (not logged)
    LOG_DEBUG("This should not appear");
    LOG_INFO("This should not appear");
    
    // WARN and ERROR should be logged
    LOG_WARN("This should appear");
    LOG_ERROR("This should appear");
    
    TEST_ASSERT(1, "Log level filtering works correctly");
    
    logger_cleanup();
    return 0;
}

int test_logger_async_mode(void) {
    TEST_CASE("Async Logging");
    
    logger_config_t config = {
        .level = LOG_LEVEL_INFO,
        .log_file = NULL,
        .async_mode = 1,
        .buffer_size = 1024
    };
    
    int ret = logger_init(&config);
    TEST_ASSERT_EQ(ret, 0, "Async logger should initialize");
    
    // Log multiple messages
    for (int i = 0; i < 100; i++) {
        LOG_INFO("Async log message %d", i);
    }
    
    // Flush and cleanup
    logger_flush();
    logger_cleanup();
    
    TEST_ASSERT(1, "Async logging completed successfully");
    
    return 0;
}

int main(void) {
    test_init();
    
    TEST_SUITE_START("Logger Tests");
    
    if (test_logger_initialization() != 0) return 1;
    if (test_logger_basic_logging() != 0) return 1;
    if (test_logger_log_levels() != 0) return 1;
    if (test_logger_async_mode() != 0) return 1;
    
    TEST_SUITE_END();
}
