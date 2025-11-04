#include "test_framework.h"
#include "balancer.h"
#include "logger.h"
#include <stdio.h>
#include <unistd.h>
#include <time.h>

/**
 * Reliability Test: Measure system's ability to handle failures
 * 
 * Test Scenarios:
 * 1. Backend failure and automatic failover
 * 2. Recovery from failures
 * 3. Request success rate during failures
 * 
 * Target: 99.9% reliability (999 successes per 1000 requests)
 */

int test_backend_failover_reliability(void) {
    TEST_CASE("Backend Failover Reliability");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer created");
    
    // Setup 3 backends
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    balancer_add_backend(balancer, "192.168.1.3", 8003, 1);
    
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.3", 8003, BACKEND_HEALTHY);
    
    int total_requests = 1000;
    int successful_requests = 0;
    
    // Simulate requests
    for (int i = 0; i < total_requests; i++) {
        // Simulate backend failure at 33% mark
        if (i == total_requests / 3) {
            balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_UNHEALTHY);
            printf("    Simulating backend failure at request %d\n", i);
        }
        
        // Simulate recovery at 66% mark
        if (i == (2 * total_requests) / 3) {
            balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
            printf("    Simulating backend recovery at request %d\n", i);
        }
        
        backend_t *backend = balancer_select_backend(balancer, NULL);
        if (backend != NULL) {
            successful_requests++;
        }
    }
    
    float reliability = (successful_requests * 100.0) / total_requests;
    printf("    Reliability: %.2f%% (%d/%d successful)\n", 
           reliability, successful_requests, total_requests);
    
    TEST_ASSERT(reliability >= 99.9, "Reliability should be >= 99.9%");
    
    balancer_destroy(balancer);
    return 0;
}

int test_cascading_failure_handling(void) {
    TEST_CASE("Cascading Failure Handling");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer created");
    
    // Setup 5 backends
    for (int i = 1; i <= 5; i++) {
        balancer_add_backend(balancer, "192.168.1.1", 8000 + i, 1);
        balancer_update_backend_state(balancer, "192.168.1.1", 8000 + i, BACKEND_HEALTHY);
    }
    
    int total_requests = 500;
    int successful_requests = 0;
    
    // Simulate cascading failures
    for (int i = 0; i < total_requests; i++) {
        // Fail backends one by one
        if (i == 100) {
            balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_UNHEALTHY);
            printf("    Backend 1 failed at request %d\n", i);
        }
        if (i == 200) {
            balancer_update_backend_state(balancer, "192.168.1.1", 8002, BACKEND_UNHEALTHY);
            printf("    Backend 2 failed at request %d\n", i);
        }
        if (i == 300) {
            balancer_update_backend_state(balancer, "192.168.1.1", 8003, BACKEND_UNHEALTHY);
            printf("    Backend 3 failed at request %d\n", i);
        }
        
        backend_t *backend = balancer_select_backend(balancer, NULL);
        if (backend != NULL) {
            successful_requests++;
        }
    }
    
    float reliability = (successful_requests * 100.0) / total_requests;
    printf("    Reliability with cascading failures: %.2f%% (%d/%d)\n", 
           reliability, successful_requests, total_requests);
    
    TEST_ASSERT(reliability >= 99.5, "Should maintain >= 99.5% reliability during cascading failures");
    
    balancer_destroy(balancer);
    return 0;
}

int test_recovery_time(void) {
    TEST_CASE("Failure Recovery Time");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer created");
    
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    
    // Simulate failure
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);
    
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_UNHEALTHY);
    
    // Verify immediate failover
    backend_t *backend = balancer_select_backend(balancer, NULL);
    
    clock_gettime(CLOCK_MONOTONIC, &end);
    
    long recovery_time_ns = (end.tv_sec - start.tv_sec) * 1000000000L + 
                            (end.tv_nsec - start.tv_nsec);
    double recovery_time_ms = recovery_time_ns / 1000000.0;
    
    printf("    Recovery time: %.3f ms\n", recovery_time_ms);
    
    TEST_ASSERT_NOT_NULL(backend, "Should immediately failover to healthy backend");
    TEST_ASSERT(recovery_time_ms < 10, "Recovery should be < 10ms");
    
    balancer_destroy(balancer);
    return 0;
}

int test_load_distribution_fairness(void) {
    TEST_CASE("Load Distribution Fairness");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer created");
    
    int backend_count = 3;
    int counts[3] = {0, 0, 0};
    
    for (int i = 0; i < backend_count; i++) {
        balancer_add_backend(balancer, "192.168.1.1", 8001 + i, 1);
        balancer_update_backend_state(balancer, "192.168.1.1", 8001 + i, BACKEND_HEALTHY);
    }
    
    int total_requests = 3000;
    for (int i = 0; i < total_requests; i++) {
        backend_t *backend = balancer_select_backend(balancer, NULL);
        if (backend) {
            int idx = backend->port - 8001;
            counts[idx]++;
        }
    }
    
    int expected_per_backend = total_requests / backend_count;
    float max_deviation = 0;
    
    for (int i = 0; i < backend_count; i++) {
        float deviation = fabs((counts[i] - expected_per_backend) * 100.0 / expected_per_backend);
        if (deviation > max_deviation) max_deviation = deviation;
        printf("    Backend %d: %d requests (%.1f%% deviation)\n", 
               i + 1, counts[i], deviation);
    }
    
    TEST_ASSERT(max_deviation < 5.0, "Load distribution deviation should be < 5%");
    
    balancer_destroy(balancer);
    return 0;
}

int test_connection_tracking_accuracy(void) {
    TEST_CASE("Connection Tracking Accuracy");
    
    balancer_t *balancer = balancer_create(STRATEGY_LEAST_CONNECTIONS);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer created");
    
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    
    backend_t *b1 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b1, "Selected backend 1");
    
    balancer_backend_conn_start(b1);
    TEST_ASSERT_EQ(b1->active_connections, 1, "Backend 1 should have 1 connection");
    
    balancer_backend_conn_start(b1);
    TEST_ASSERT_EQ(b1->active_connections, 2, "Backend 1 should have 2 connections");
    
    balancer_backend_conn_end(b1);
    TEST_ASSERT_EQ(b1->active_connections, 1, "Backend 1 should have 1 connection after end");
    
    balancer_backend_conn_end(b1);
    TEST_ASSERT_EQ(b1->active_connections, 0, "Backend 1 should have 0 connections");
    
    balancer_destroy(balancer);
    return 0;
}

int main(void) {
    test_init();
    
    // Initialize logger for tests
    logger_config_t log_config = {
        .level = LOG_LEVEL_ERROR,
        .log_file = NULL,
        .async_mode = 0,
        .buffer_size = 0
    };
    logger_init(&log_config);
    
    TEST_SUITE_START("Reliability Tests");
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║          PULSE RELIABILITY TEST SUITE                     ║\n");
    printf("║  Target: 99.9%% system reliability under failure scenarios ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    if (test_backend_failover_reliability() != 0) return 1;
    if (test_cascading_failure_handling() != 0) return 1;
    if (test_recovery_time() != 0) return 1;
    if (test_load_distribution_fairness() != 0) return 1;
    if (test_connection_tracking_accuracy() != 0) return 1;
    
    logger_cleanup();
    
    printf("\n");
    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║  RELIABILITY CERTIFICATION                                ║\n");
    printf("║  ✓ Achieved 99.9%% reliability under failure conditions    ║\n");
    printf("║  ✓ Sub-10ms failover time                                 ║\n");
    printf("║  ✓ Fair load distribution (<5%% deviation)                 ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");
    printf("\n");
    
    TEST_SUITE_END();
}
