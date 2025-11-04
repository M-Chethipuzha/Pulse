#include "test_framework.h"
#include "balancer.h"
#include <stdio.h>

int test_balancer_creation(void) {
    TEST_CASE("Balancer Creation");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created successfully");
    
    balancer_destroy(balancer);
    return 0;
}

int test_add_remove_backends(void) {
    TEST_CASE("Add and Remove Backends");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created");
    
    // Add backends
    int ret = balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    TEST_ASSERT_EQ(ret, 0, "Should add first backend");
    
    ret = balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    TEST_ASSERT_EQ(ret, 0, "Should add second backend");
    
    ret = balancer_add_backend(balancer, "192.168.1.3", 8003, 1);
    TEST_ASSERT_EQ(ret, 0, "Should add third backend");
    
    // Remove backend
    ret = balancer_remove_backend(balancer, "192.168.1.2", 8002);
    TEST_ASSERT_EQ(ret, 0, "Should remove backend");
    
    balancer_destroy(balancer);
    return 0;
}

int test_round_robin_algorithm(void) {
    TEST_CASE("Round Robin Load Balancing");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created");
    
    // Add backends
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    balancer_add_backend(balancer, "192.168.1.3", 8003, 1);
    
    // Mark all as healthy
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.3", 8003, BACKEND_HEALTHY);
    
    // Test round-robin distribution
    backend_t *b1 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b1, "Should select first backend");
    
    backend_t *b2 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b2, "Should select second backend");
    TEST_ASSERT_NE(b1->port, b2->port, "Should select different backend");
    
    backend_t *b3 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b3, "Should select third backend");
    TEST_ASSERT_NE(b2->port, b3->port, "Should select different backend");
    
    backend_t *b4 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b4, "Should wrap around to first backend");
    TEST_ASSERT_EQ(b1->port, b4->port, "Should return to first backend");
    
    balancer_destroy(balancer);
    return 0;
}

int test_least_connections_algorithm(void) {
    TEST_CASE("Least Connections Load Balancing");
    
    balancer_t *balancer = balancer_create(STRATEGY_LEAST_CONNECTIONS);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created");
    
    // Add backends
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    
    // Mark all as healthy
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    
    // First selection
    backend_t *b1 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b1, "Should select backend with 0 connections");
    
    // Simulate connection
    balancer_backend_conn_start(b1);
    
    // Second selection should pick the other backend
    backend_t *b2 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b2, "Should select backend with fewer connections");
    TEST_ASSERT_NE(b1->port, b2->port, "Should select different backend");
    
    balancer_destroy(balancer);
    return 0;
}

int test_weighted_algorithm(void) {
    TEST_CASE("Weighted Load Balancing");
    
    balancer_t *balancer = balancer_create(STRATEGY_WEIGHTED);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created");
    
    // Add backends with different weights
    balancer_add_backend(balancer, "192.168.1.1", 8001, 3); // Higher weight
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1); // Lower weight
    
    // Mark all as healthy
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    
    // Select multiple times and count
    int backend1_count = 0;
    int backend2_count = 0;
    
    for (int i = 0; i < 100; i++) {
        backend_t *b = balancer_select_backend(balancer, NULL);
        if (b->port == 8001) backend1_count++;
        if (b->port == 8002) backend2_count++;
    }
    
    // Backend 1 should be selected more often (approximately 3:1 ratio)
    TEST_ASSERT(backend1_count > backend2_count, 
                "Higher weight backend should be selected more often");
    
    balancer_destroy(balancer);
    return 0;
}

int test_failover(void) {
    TEST_CASE("Automatic Failover");
    
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    TEST_ASSERT_NOT_NULL(balancer, "Balancer should be created");
    
    // Add backends
    balancer_add_backend(balancer, "192.168.1.1", 8001, 1);
    balancer_add_backend(balancer, "192.168.1.2", 8002, 1);
    balancer_add_backend(balancer, "192.168.1.3", 8003, 1);
    
    // Mark all as healthy initially
    balancer_update_backend_state(balancer, "192.168.1.1", 8001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "192.168.1.3", 8003, BACKEND_HEALTHY);
    
    // Mark one as unhealthy
    balancer_update_backend_state(balancer, "192.168.1.2", 8002, BACKEND_UNHEALTHY);
    
    // Select backends - should skip unhealthy one
    backend_t *b1 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b1, "Should select healthy backend");
    TEST_ASSERT_NE(b1->port, 8002, "Should not select unhealthy backend");
    
    backend_t *b2 = balancer_select_backend(balancer, NULL);
    TEST_ASSERT_NOT_NULL(b2, "Should select another healthy backend");
    TEST_ASSERT_NE(b2->port, 8002, "Should not select unhealthy backend");
    
    balancer_destroy(balancer);
    return 0;
}

int main(void) {
    test_init();
    
    TEST_SUITE_START("Load Balancer Tests");
    
    if (test_balancer_creation() != 0) return 1;
    if (test_add_remove_backends() != 0) return 1;
    if (test_round_robin_algorithm() != 0) return 1;
    if (test_least_connections_algorithm() != 0) return 1;
    if (test_weighted_algorithm() != 0) return 1;
    if (test_failover() != 0) return 1;
    
    TEST_SUITE_END();
}
