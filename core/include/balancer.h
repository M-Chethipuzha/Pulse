#ifndef BALANCER_H
#define BALANCER_H

#include <stdint.h>
#include <stddef.h>  // For size_t

/**
 * Load balancing strategies
 */
typedef enum
{
    STRATEGY_ROUND_ROBIN,
    STRATEGY_LEAST_CONNECTIONS,
    STRATEGY_WEIGHTED,
    STRATEGY_RANDOM,
    STRATEGY_IP_HASH
} balance_strategy_t;

/**
 * Backend server state
 */
typedef enum
{
    BACKEND_HEALTHY,
    BACKEND_UNHEALTHY,
    BACKEND_UNKNOWN
} backend_state_t;

/**
 * Backend server definition
 */
typedef struct
{
    char *address;               // IP address or hostname
    uint16_t port;               // Port number
    uint32_t weight;             // Weight for weighted balancing
    uint32_t active_connections; // Current active connections
    backend_state_t state;       // Health state
    void *user_data;             // Custom data
} backend_t;

/**
 * Balancer context
 */
typedef struct
{
    backend_t **backends;        // Array of backend pointers
    size_t backend_count;        // Number of backends
    size_t backend_capacity;     // Allocated capacity
    balance_strategy_t strategy; // Load balancing strategy
    uint32_t current_index;      // For round-robin
} balancer_t;

/**
 * Create a new balancer instance
 *
 * @param strategy Load balancing strategy to use
 * @return Balancer context on success, NULL on error
 */
balancer_t *balancer_create(balance_strategy_t strategy);

/**
 * Add a backend to the balancer
 *
 * @param balancer Balancer context
 * @param address Backend address
 * @param port Backend port
 * @param weight Backend weight (for weighted strategies)
 * @return 0 on success, -1 on error
 */
int balancer_add_backend(balancer_t *balancer, const char *address,
                         uint16_t port, uint32_t weight);

/**
 * Remove a backend from the balancer
 *
 * @param balancer Balancer context
 * @param address Backend address
 * @param port Backend port
 * @return 0 on success, -1 on error
 */
int balancer_remove_backend(balancer_t *balancer, const char *address, uint16_t port);

/**
 * Select the next backend based on the balancing strategy
 *
 * @param balancer Balancer context
 * @param client_ip Client IP for IP hash strategy (can be NULL)
 * @return Selected backend on success, NULL if no healthy backends
 */
backend_t *balancer_select_backend(balancer_t *balancer, const char *client_ip);

/**
 * Update backend health state
 *
 * @param balancer Balancer context
 * @param address Backend address
 * @param port Backend port
 * @param state New health state
 * @return 0 on success, -1 on error
 */
int balancer_update_backend_state(balancer_t *balancer, const char *address,
                                  uint16_t port, backend_state_t state);

/**
 * Increment active connection count for a backend
 *
 * @param backend Backend instance
 */
void balancer_backend_conn_start(backend_t *backend);

/**
 * Decrement active connection count for a backend
 *
 * @param backend Backend instance
 */
void balancer_backend_conn_end(backend_t *backend);

/**
 * Change the balancing strategy
 *
 * @param balancer Balancer context
 * @param strategy New strategy
 */
void balancer_set_strategy(balancer_t *balancer, balance_strategy_t strategy);

/**
 * Destroy the balancer and free resources
 *
 * @param balancer Balancer context
 */
void balancer_destroy(balancer_t *balancer);

#endif // BALANCER_H
