#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stddef.h>  // For size_t

#define MAX_BACKENDS 256
#define MAX_ADDRESS_LENGTH 256

/**
 * Load balancing strategy
 */
typedef enum
{
    CONFIG_STRATEGY_ROUND_ROBIN,
    CONFIG_STRATEGY_LEAST_CONNECTIONS,
    CONFIG_STRATEGY_WEIGHTED,
    CONFIG_STRATEGY_RANDOM,
    CONFIG_STRATEGY_IP_HASH
} config_strategy_t;

/**
 * Backend configuration
 */
typedef struct
{
    char address[MAX_ADDRESS_LENGTH];
    uint16_t port;
    uint32_t weight;
} config_backend_t;

/**
 * Listener configuration
 */
typedef struct
{
    uint16_t port;
    char mode[16]; // "http" or "tcp"
} config_listener_t;

/**
 * Health check configuration
 */
typedef struct
{
    uint32_t interval_sec; // Interval in seconds
    uint32_t timeout_sec;  // Timeout in seconds
    char mode[16];         // "tcp" or "http"
} config_health_check_t;

/**
 * Main configuration structure
 */
typedef struct
{
    config_listener_t listener;
    config_backend_t backends[MAX_BACKENDS];
    size_t backend_count;
    config_strategy_t strategy;
    config_health_check_t health_check;
} pulse_config_t;

/**
 * Load configuration from file
 *
 * @param filename Configuration file path (YAML or JSON)
 * @param config Output configuration structure
 * @return 0 on success, -1 on error
 */
int config_load(const char *filename, pulse_config_t *config);

/**
 * Validate configuration
 *
 * @param config Configuration to validate
 * @return 0 if valid, -1 if invalid
 */
int config_validate(const pulse_config_t *config);

/**
 * Print configuration (for debugging)
 *
 * @param config Configuration to print
 */
void config_print(const pulse_config_t *config);

/**
 * Free configuration resources
 *
 * @param config Configuration to free
 */
void config_free(pulse_config_t *config);

/**
 * Parse strategy string to enum
 *
 * @param strategy_str Strategy string
 * @return Strategy enum value
 */
config_strategy_t config_parse_strategy(const char *strategy_str);

#endif // CONFIG_H
