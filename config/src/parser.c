#include "config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/**
 * Simple YAML/key-value parser
 * This is a simplified parser for demonstration purposes
 * In production, use a proper YAML library like libyaml
 */

static void trim_whitespace(char *str)
{
    char *end;

    // Trim leading space
    while (isspace((unsigned char)*str))
        str++;

    if (*str == 0)
        return;

    // Trim trailing space
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end))
        end--;
    end[1] = '\0';
}

static int parse_listener(FILE *fp, pulse_config_t *config)
{
    char line[256];

    while (fgets(line, sizeof(line), fp))
    {
        trim_whitespace(line);

        if (strncmp(line, "- port:", 7) == 0)
        {
            config->listener.port = atoi(line + 7);
        }
        else if (strncmp(line, "mode:", 5) == 0)
        {
            trim_whitespace(line + 5);
            strncpy(config->listener.mode, line + 5, sizeof(config->listener.mode) - 1);
        }
        else if (line[0] != '-' && line[0] != ' ' && strlen(line) > 0)
        {
            // End of listener section
            break;
        }
    }

    return 0;
}

static int parse_backends(FILE *fp, pulse_config_t *config)
{
    char line[256];
    config_backend_t *current_backend = NULL;

    while (fgets(line, sizeof(line), fp))
    {
        trim_whitespace(line);

        if (strncmp(line, "- address:", 10) == 0)
        {
            if (config->backend_count >= MAX_BACKENDS)
            {
                fprintf(stderr, "Too many backends (max: %d)\n", MAX_BACKENDS);
                return -1;
            }
            current_backend = &config->backends[config->backend_count++];
            current_backend->weight = 1; // Default weight

            // Parse address:port
            char *addr_str = line + 10;
            trim_whitespace(addr_str);

            char *colon = strchr(addr_str, ':');
            if (colon)
            {
                *colon = '\0';
                strncpy(current_backend->address, addr_str, MAX_ADDRESS_LENGTH - 1);
                current_backend->port = atoi(colon + 1);
            }
        }
        else if (strncmp(line, "weight:", 7) == 0 && current_backend)
        {
            current_backend->weight = atoi(line + 7);
        }
        else if (line[0] != '-' && line[0] != ' ' && strlen(line) > 0)
        {
            // End of backends section
            break;
        }
    }

    return 0;
}

static int parse_health_check(FILE *fp, pulse_config_t *config)
{
    char line[256];

    while (fgets(line, sizeof(line), fp))
    {
        trim_whitespace(line);

        if (strncmp(line, "interval:", 9) == 0)
        {
            char *val = line + 9;
            trim_whitespace(val);
            config->health_check.interval_sec = atoi(val);
        }
        else if (strncmp(line, "timeout:", 8) == 0)
        {
            char *val = line + 8;
            trim_whitespace(val);
            config->health_check.timeout_sec = atoi(val);
        }
        else if (strncmp(line, "mode:", 5) == 0)
        {
            char *val = line + 5;
            trim_whitespace(val);
            strncpy(config->health_check.mode, val, sizeof(config->health_check.mode) - 1);
        }
        else if (line[0] != ' ' && strlen(line) > 0)
        {
            // End of health_check section
            break;
        }
    }

    return 0;
}

config_strategy_t config_parse_strategy(const char *strategy_str)
{
    if (strcmp(strategy_str, "round_robin") == 0)
    {
        return CONFIG_STRATEGY_ROUND_ROBIN;
    }
    else if (strcmp(strategy_str, "least_connections") == 0)
    {
        return CONFIG_STRATEGY_LEAST_CONNECTIONS;
    }
    else if (strcmp(strategy_str, "weighted") == 0)
    {
        return CONFIG_STRATEGY_WEIGHTED;
    }
    else if (strcmp(strategy_str, "random") == 0)
    {
        return CONFIG_STRATEGY_RANDOM;
    }
    else if (strcmp(strategy_str, "ip_hash") == 0)
    {
        return CONFIG_STRATEGY_IP_HASH;
    }

    return CONFIG_STRATEGY_ROUND_ROBIN; // Default
}

int config_load(const char *filename, pulse_config_t *config)
{
    if (!filename || !config)
    {
        fprintf(stderr, "Invalid parameters for config_load\n");
        return -1;
    }

    // Initialize config with defaults
    memset(config, 0, sizeof(pulse_config_t));
    config->listener.port = 8080;
    strcpy(config->listener.mode, "http");
    config->strategy = CONFIG_STRATEGY_ROUND_ROBIN;
    config->health_check.interval_sec = 5;
    config->health_check.timeout_sec = 2;
    strcpy(config->health_check.mode, "tcp");

    FILE *fp = fopen(filename, "r");
    if (!fp)
    {
        fprintf(stderr, "Failed to open config file: %s\n", filename);
        return -1;
    }

    char line[256];
    while (fgets(line, sizeof(line), fp))
    {
        trim_whitespace(line);

        if (strncmp(line, "listeners:", 10) == 0)
        {
            parse_listener(fp, config);
        }
        else if (strncmp(line, "backends:", 9) == 0)
        {
            parse_backends(fp, config);
        }
        else if (strncmp(line, "strategy:", 9) == 0)
        {
            char *strategy_str = line + 9;
            trim_whitespace(strategy_str);
            config->strategy = config_parse_strategy(strategy_str);
        }
        else if (strncmp(line, "health_check:", 13) == 0)
        {
            parse_health_check(fp, config);
        }
    }

    fclose(fp);

    printf("Configuration loaded from %s\n", filename);

    return 0;
}

int config_validate(const pulse_config_t *config)
{
    if (!config)
    {
        fprintf(stderr, "Null configuration\n");
        return -1;
    }

    if (config->listener.port == 0 || config->listener.port > 65535)
    {
        fprintf(stderr, "Invalid listener port: %d\n", config->listener.port);
        return -1;
    }

    if (config->backend_count == 0)
    {
        fprintf(stderr, "No backends configured\n");
        return -1;
    }

    for (size_t i = 0; i < config->backend_count; i++)
    {
        const config_backend_t *backend = &config->backends[i];
        if (strlen(backend->address) == 0)
        {
            fprintf(stderr, "Backend %zu has empty address\n", i);
            return -1;
        }
        if (backend->port == 0 || backend->port > 65535)
        {
            fprintf(stderr, "Backend %zu has invalid port: %d\n", i, backend->port);
            return -1;
        }
    }

    if (config->health_check.interval_sec == 0)
    {
        fprintf(stderr, "Invalid health check interval\n");
        return -1;
    }

    printf("Configuration validated successfully\n");
    return 0;
}

void config_print(const pulse_config_t *config)
{
    if (!config)
    {
        return;
    }

    printf("\n=== Pulse Configuration ===\n");
    printf("Listener:\n");
    printf("  Port: %d\n", config->listener.port);
    printf("  Mode: %s\n", config->listener.mode);

    printf("\nBackends (%zu):\n", config->backend_count);
    for (size_t i = 0; i < config->backend_count; i++)
    {
        const config_backend_t *backend = &config->backends[i];
        printf("  [%zu] %s:%d (weight: %u)\n",
               i, backend->address, backend->port, backend->weight);
    }

    printf("\nStrategy: ");
    switch (config->strategy)
    {
    case CONFIG_STRATEGY_ROUND_ROBIN:
        printf("Round Robin\n");
        break;
    case CONFIG_STRATEGY_LEAST_CONNECTIONS:
        printf("Least Connections\n");
        break;
    case CONFIG_STRATEGY_WEIGHTED:
        printf("Weighted\n");
        break;
    case CONFIG_STRATEGY_RANDOM:
        printf("Random\n");
        break;
    case CONFIG_STRATEGY_IP_HASH:
        printf("IP Hash\n");
        break;
    }

    printf("\nHealth Check:\n");
    printf("  Interval: %u seconds\n", config->health_check.interval_sec);
    printf("  Timeout: %u seconds\n", config->health_check.timeout_sec);
    printf("  Mode: %s\n", config->health_check.mode);
    printf("===========================\n\n");
}

void config_free(pulse_config_t *config)
{
    if (config)
    {
        memset(config, 0, sizeof(pulse_config_t));
    }
}
