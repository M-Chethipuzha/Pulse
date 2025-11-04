#include "test_framework.h"
#include "listener.h"
#include <stdio.h>
#include <unistd.h>

int test_listener_initialization(void) {
    TEST_CASE("Listener Initialization");
    
    listener_config_t config = {
        .port = 9999,
        .backlog = 128,
        .socket_fd = -1,
        .bind_address = NULL
    };
    
    int ret = listener_init(&config);
    TEST_ASSERT_EQ(ret, 0, "Listener should initialize successfully");
    TEST_ASSERT(config.socket_fd >= 0, "Socket FD should be valid");
    
    listener_cleanup(&config);
    return 0;
}

int test_listener_start(void) {
    TEST_CASE("Listener Start");
    
    listener_config_t config = {
        .port = 9998,
        .backlog = 128,
        .socket_fd = -1,
        .bind_address = NULL
    };
    
    int ret = listener_init(&config);
    TEST_ASSERT_EQ(ret, 0, "Listener should initialize");
    
    ret = listener_start(&config);
    TEST_ASSERT_EQ(ret, 0, "Listener should start successfully");
    
    listener_cleanup(&config);
    return 0;
}

int test_listener_invalid_port(void) {
    TEST_CASE("Listener Invalid Port");
    
    listener_config_t config = {
        .port = 0, // Invalid port
        .backlog = 128,
        .socket_fd = -1,
        .bind_address = NULL
    };
    
    int ret = listener_init(&config);
    TEST_ASSERT(ret != 0, "Should fail with invalid port");
    
    return 0;
}

int test_listener_cleanup(void) {
    TEST_CASE("Listener Cleanup");
    
    listener_config_t config = {
        .port = 9997,
        .backlog = 128,
        .socket_fd = -1,
        .bind_address = NULL
    };
    
    listener_init(&config);
    listener_start(&config);
    
    listener_cleanup(&config);
    TEST_ASSERT_EQ(config.socket_fd, -1, "Socket FD should be reset after cleanup");
    
    return 0;
}

int main(void) {
    test_init();
    
    TEST_SUITE_START("Listener Tests");
    
    if (test_listener_initialization() != 0) return 1;
    if (test_listener_start() != 0) return 1;
    if (test_listener_invalid_port() != 0) return 1;
    if (test_listener_cleanup() != 0) return 1;
    
    TEST_SUITE_END();
}
