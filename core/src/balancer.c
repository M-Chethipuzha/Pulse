#include "balancer.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INITIAL_BACKEND_CAPACITY 16

/**
 * Hash function for IP hash strategy
 */
static uint32_t hash_ip(const char *ip) {
    if (!ip) return 0;
    
    uint32_t hash = 5381;
    int c;
    
    while ((c = *ip++)) {
        hash = ((hash << 5) + hash) + c;
    }
    
    return hash;
}

balancer_t *balancer_create(balance_strategy_t strategy) {
    balancer_t *balancer = (balancer_t *)malloc(sizeof(balancer_t));
    if (!balancer) {
        LOG_ERROR("Failed to allocate balancer");
        return NULL;
    }
    
    balancer->backends = (backend_t **)malloc(sizeof(backend_t *) * INITIAL_BACKEND_CAPACITY);
    if (!balancer->backends) {
        LOG_ERROR("Failed to allocate backends array");
        free(balancer);
        return NULL;
    }
    
    balancer->backend_count = 0;
    balancer->backend_capacity = INITIAL_BACKEND_CAPACITY;
    balancer->strategy = strategy;
    balancer->current_index = 0;
    
    LOG_INFO("Balancer created with strategy %d", strategy);
    
    return balancer;
}

int balancer_add_backend(balancer_t *balancer, const char *address, 
                         uint16_t port, uint32_t weight) {
    if (!balancer || !address) {
        LOG_ERROR("Invalid parameters for balancer_add_backend");
        return -1;
    }
    
    // Check if we need to expand capacity
    if (balancer->backend_count >= balancer->backend_capacity) {
        size_t new_capacity = balancer->backend_capacity * 2;
        backend_t **new_backends = (backend_t **)realloc(
            balancer->backends, sizeof(backend_t *) * new_capacity);
        
        if (!new_backends) {
            LOG_ERROR("Failed to expand backends array");
            return -1;
        }
        
        balancer->backends = new_backends;
        balancer->backend_capacity = new_capacity;
    }
    
    // Create new backend
    backend_t *backend = (backend_t *)malloc(sizeof(backend_t));
    if (!backend) {
        LOG_ERROR("Failed to allocate backend");
        return -1;
    }
    
    backend->address = strdup(address);
    if (!backend->address) {
        LOG_ERROR("Failed to duplicate backend address");
        free(backend);
        return -1;
    }
    
    backend->port = port;
    backend->weight = weight > 0 ? weight : 1;
    backend->active_connections = 0;
    backend->state = BACKEND_UNKNOWN;
    backend->user_data = NULL;
    
    balancer->backends[balancer->backend_count++] = backend;
    
    LOG_INFO("Added backend %s:%d (weight: %u)", address, port, weight);
    
    return 0;
}

int balancer_remove_backend(balancer_t *balancer, const char *address, uint16_t port) {
    if (!balancer || !address) {
        LOG_ERROR("Invalid parameters for balancer_remove_backend");
        return -1;
    }
    
    for (size_t i = 0; i < balancer->backend_count; i++) {
        backend_t *backend = balancer->backends[i];
        if (strcmp(backend->address, address) == 0 && backend->port == port) {
            // Found the backend to remove
            free(backend->address);
            free(backend);
            
            // Shift remaining backends
            for (size_t j = i; j < balancer->backend_count - 1; j++) {
                balancer->backends[j] = balancer->backends[j + 1];
            }
            
            balancer->backend_count--;
            LOG_INFO("Removed backend %s:%d", address, port);
            
            return 0;
        }
    }
    
    LOG_WARN("Backend %s:%d not found", address, port);
    return -1;
}

backend_t *balancer_select_backend(balancer_t *balancer, const char *client_ip) {
    if (!balancer || balancer->backend_count == 0) {
        LOG_ERROR("Invalid balancer or no backends available");
        return NULL;
    }
    
    // Count healthy backends
    size_t healthy_count = 0;
    for (size_t i = 0; i < balancer->backend_count; i++) {
        if (balancer->backends[i]->state == BACKEND_HEALTHY) {
            healthy_count++;
        }
    }
    
    if (healthy_count == 0) {
        LOG_WARN("No healthy backends available");
        return NULL;
    }
    
    backend_t *selected = NULL;
    
    switch (balancer->strategy) {
        case STRATEGY_ROUND_ROBIN: {
            // Find next healthy backend in round-robin order
            for (size_t i = 0; i < balancer->backend_count; i++) {
                size_t index = (balancer->current_index + i) % balancer->backend_count;
                if (balancer->backends[index]->state == BACKEND_HEALTHY) {
                    selected = balancer->backends[index];
                    balancer->current_index = (index + 1) % balancer->backend_count;
                    break;
                }
            }
            break;
        }
        
        case STRATEGY_LEAST_CONNECTIONS: {
            // Find backend with least active connections
            uint32_t min_connections = UINT32_MAX;
            for (size_t i = 0; i < balancer->backend_count; i++) {
                backend_t *backend = balancer->backends[i];
                if (backend->state == BACKEND_HEALTHY && 
                    backend->active_connections < min_connections) {
                    min_connections = backend->active_connections;
                    selected = backend;
                }
            }
            break;
        }
        
        case STRATEGY_WEIGHTED: {
            // Weighted round-robin
            uint32_t total_weight = 0;
            for (size_t i = 0; i < balancer->backend_count; i++) {
                if (balancer->backends[i]->state == BACKEND_HEALTHY) {
                    total_weight += balancer->backends[i]->weight;
                }
            }
            
            if (total_weight > 0) {
                uint32_t rand_weight = rand() % total_weight;
                uint32_t cumulative = 0;
                
                for (size_t i = 0; i < balancer->backend_count; i++) {
                    backend_t *backend = balancer->backends[i];
                    if (backend->state == BACKEND_HEALTHY) {
                        cumulative += backend->weight;
                        if (rand_weight < cumulative) {
                            selected = backend;
                            break;
                        }
                    }
                }
            }
            break;
        }
        
        case STRATEGY_RANDOM: {
            // Random selection among healthy backends
            size_t rand_index = rand() % healthy_count;
            size_t count = 0;
            for (size_t i = 0; i < balancer->backend_count; i++) {
                if (balancer->backends[i]->state == BACKEND_HEALTHY) {
                    if (count == rand_index) {
                        selected = balancer->backends[i];
                        break;
                    }
                    count++;
                }
            }
            break;
        }
        
        case STRATEGY_IP_HASH: {
            // Hash client IP to select backend
            if (client_ip) {
                uint32_t hash = hash_ip(client_ip);
                size_t index = hash % healthy_count;
                size_t count = 0;
                
                for (size_t i = 0; i < balancer->backend_count; i++) {
                    if (balancer->backends[i]->state == BACKEND_HEALTHY) {
                        if (count == index) {
                            selected = balancer->backends[i];
                            break;
                        }
                        count++;
                    }
                }
            } else {
                // Fallback to round-robin if no client IP
                for (size_t i = 0; i < balancer->backend_count; i++) {
                    if (balancer->backends[i]->state == BACKEND_HEALTHY) {
                        selected = balancer->backends[i];
                        break;
                    }
                }
            }
            break;
        }
    }
    
    if (selected) {
        LOG_DEBUG("Selected backend %s:%d", selected->address, selected->port);
    }
    
    return selected;
}

int balancer_update_backend_state(balancer_t *balancer, const char *address, 
                                   uint16_t port, backend_state_t state) {
    if (!balancer || !address) {
        LOG_ERROR("Invalid parameters for balancer_update_backend_state");
        return -1;
    }
    
    for (size_t i = 0; i < balancer->backend_count; i++) {
        backend_t *backend = balancer->backends[i];
        if (strcmp(backend->address, address) == 0 && backend->port == port) {
            backend->state = state;
            LOG_INFO("Backend %s:%d state updated to %d", address, port, state);
            return 0;
        }
    }
    
    LOG_WARN("Backend %s:%d not found", address, port);
    return -1;
}

void balancer_backend_conn_start(backend_t *backend) {
    if (backend) {
        backend->active_connections++;
        LOG_DEBUG("Backend %s:%d connections: %u", 
                  backend->address, backend->port, backend->active_connections);
    }
}

void balancer_backend_conn_end(backend_t *backend) {
    if (backend && backend->active_connections > 0) {
        backend->active_connections--;
        LOG_DEBUG("Backend %s:%d connections: %u", 
                  backend->address, backend->port, backend->active_connections);
    }
}

void balancer_set_strategy(balancer_t *balancer, balance_strategy_t strategy) {
    if (balancer) {
        balancer->strategy = strategy;
        LOG_INFO("Balancer strategy changed to %d", strategy);
    }
}

void balancer_destroy(balancer_t *balancer) {
    if (balancer) {
        for (size_t i = 0; i < balancer->backend_count; i++) {
            backend_t *backend = balancer->backends[i];
            if (backend) {
                free(backend->address);
                free(backend);
            }
        }
        free(balancer->backends);
        free(balancer);
        LOG_INFO("Balancer destroyed");
    }
}
