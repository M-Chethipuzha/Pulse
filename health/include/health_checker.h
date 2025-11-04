#ifndef HEALTH_CHECKER_H
#define HEALTH_CHECKER_H

#include <stdint.h>
#include <stddef.h>  // For size_t
#include <pthread.h> // For pthread_t
#include <time.h>

/**
 * Health check mode
 */
typedef enum
{
    HEALTH_CHECK_TCP,
    HEALTH_CHECK_HTTP
} health_check_mode_t;

/**
 * Backend health status
 */
typedef enum
{
    HEALTH_STATUS_UNKNOWN,
    HEALTH_STATUS_HEALTHY,
    HEALTH_STATUS_UNHEALTHY
} health_status_t;

/**
 * Backend target for health checking
 */
typedef struct
{
    char *address;
    uint16_t port;
    health_status_t status;
    time_t last_check;
    uint32_t consecutive_failures;
    void *user_data;
} health_target_t;

/**
 * Health checker callback function
 * Called when a backend's health status changes
 */
typedef void (*health_status_callback_t)(const char *address, uint16_t port,
                                         health_status_t status, void *user_data);

/**
 * Health checker context
 */
typedef struct
{
    health_target_t **targets;
    size_t target_count;
    size_t target_capacity;

    health_check_mode_t mode;
    uint32_t interval_sec;
    uint32_t timeout_sec;
    uint32_t failure_threshold;

    health_status_callback_t callback;
    void *callback_data;

    int running;
    pthread_t thread;
} health_checker_t;

/**
 * Create a new health checker instance
 *
 * @param mode Health check mode (TCP or HTTP)
 * @param interval_sec Check interval in seconds
 * @param timeout_sec Timeout for each check in seconds
 * @param callback Status change callback
 * @param callback_data User data for callback
 * @return Health checker context on success, NULL on error
 */
health_checker_t *health_checker_create(health_check_mode_t mode,
                                        uint32_t interval_sec,
                                        uint32_t timeout_sec,
                                        health_status_callback_t callback,
                                        void *callback_data);

/**
 * Add a target to monitor
 *
 * @param checker Health checker context
 * @param address Backend address
 * @param port Backend port
 * @return 0 on success, -1 on error
 */
int health_checker_add_target(health_checker_t *checker,
                              const char *address,
                              uint16_t port);

/**
 * Remove a target from monitoring
 *
 * @param checker Health checker context
 * @param address Backend address
 * @param port Backend port
 * @return 0 on success, -1 on error
 */
int health_checker_remove_target(health_checker_t *checker,
                                 const char *address,
                                 uint16_t port);

/**
 * Start the health checker
 *
 * @param checker Health checker context
 * @return 0 on success, -1 on error
 */
int health_checker_start(health_checker_t *checker);

/**
 * Stop the health checker
 *
 * @param checker Health checker context
 */
void health_checker_stop(health_checker_t *checker);

/**
 * Get the current status of a target
 *
 * @param checker Health checker context
 * @param address Backend address
 * @param port Backend port
 * @return Health status
 */
health_status_t health_checker_get_status(health_checker_t *checker,
                                          const char *address,
                                          uint16_t port);

/**
 * Destroy the health checker and free resources
 *
 * @param checker Health checker context
 */
void health_checker_destroy(health_checker_t *checker);

#endif // HEALTH_CHECKER_H
