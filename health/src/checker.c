#include "health_checker.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/select.h>
#include <pthread.h>

#define INITIAL_TARGET_CAPACITY 16
#define HTTP_HEALTH_CHECK_REQUEST "GET / HTTP/1.0\r\n\r\n"
#define FAILURE_THRESHOLD 3

/**
 * Perform TCP health check
 */
static health_status_t tcp_health_check(const char *address, uint16_t port, uint32_t timeout_sec) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Set non-blocking
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, address, &addr.sin_addr) != 1) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Try to connect
    int ret = connect(sock, (struct sockaddr *)&addr, sizeof(addr));
    if (ret < 0 && errno != EINPROGRESS) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Wait for connection with timeout
    fd_set write_fds;
    FD_ZERO(&write_fds);
    FD_SET(sock, &write_fds);
    
    struct timeval timeout;
    timeout.tv_sec = timeout_sec;
    timeout.tv_usec = 0;
    
    ret = select(sock + 1, NULL, &write_fds, NULL, &timeout);
    
    close(sock);
    
    if (ret > 0 && FD_ISSET(sock, &write_fds)) {
        return HEALTH_STATUS_HEALTHY;
    }
    
    return HEALTH_STATUS_UNHEALTHY;
}

/**
 * Perform HTTP health check
 */
static health_status_t http_health_check(const char *address, uint16_t port, uint32_t timeout_sec) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Set non-blocking
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
    
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    
    if (inet_pton(AF_INET, address, &addr.sin_addr) != 1) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Try to connect
    int ret = connect(sock, (struct sockaddr *)&addr, sizeof(addr));
    if (ret < 0 && errno != EINPROGRESS) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Wait for connection
    fd_set write_fds;
    FD_ZERO(&write_fds);
    FD_SET(sock, &write_fds);
    
    struct timeval timeout;
    timeout.tv_sec = timeout_sec;
    timeout.tv_usec = 0;
    
    ret = select(sock + 1, NULL, &write_fds, NULL, &timeout);
    
    if (ret <= 0 || !FD_ISSET(sock, &write_fds)) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Send HTTP request
    const char *request = HTTP_HEALTH_CHECK_REQUEST;
    ssize_t sent = send(sock, request, strlen(request), 0);
    
    if (sent <= 0) {
        close(sock);
        return HEALTH_STATUS_UNHEALTHY;
    }
    
    // Wait for response
    fd_set read_fds;
    FD_ZERO(&read_fds);
    FD_SET(sock, &read_fds);
    
    timeout.tv_sec = timeout_sec;
    timeout.tv_usec = 0;
    
    ret = select(sock + 1, &read_fds, NULL, NULL, &timeout);
    
    if (ret > 0 && FD_ISSET(sock, &read_fds)) {
        char buffer[256];
        ssize_t nread = recv(sock, buffer, sizeof(buffer) - 1, 0);
        
        close(sock);
        
        if (nread > 0) {
            buffer[nread] = '\0';
            // Check for HTTP 200 response
            if (strstr(buffer, "200") != NULL) {
                return HEALTH_STATUS_HEALTHY;
            }
        }
    } else {
        close(sock);
    }
    
    return HEALTH_STATUS_UNHEALTHY;
}

/**
 * Health checker thread
 */
static void *health_checker_thread(void *arg) {
    health_checker_t *checker = (health_checker_t *)arg;
    
    printf("Health checker thread started\n");
    
    while (checker->running) {
        for (size_t i = 0; i < checker->target_count; i++) {
            health_target_t *target = checker->targets[i];
            if (!target) continue;
            
            health_status_t old_status = target->status;
            health_status_t new_status;
            
            // Perform health check
            if (checker->mode == HEALTH_CHECK_HTTP) {
                new_status = http_health_check(target->address, target->port, checker->timeout_sec);
            } else {
                new_status = tcp_health_check(target->address, target->port, checker->timeout_sec);
            }
            
            target->last_check = time(NULL);
            
            // Update consecutive failures
            if (new_status == HEALTH_STATUS_UNHEALTHY) {
                target->consecutive_failures++;
            } else {
                target->consecutive_failures = 0;
            }
            
            // Determine final status based on failure threshold
            if (target->consecutive_failures >= FAILURE_THRESHOLD) {
                new_status = HEALTH_STATUS_UNHEALTHY;
            } else if (target->consecutive_failures == 0) {
                new_status = HEALTH_STATUS_HEALTHY;
            } else {
                // Keep old status during threshold period
                new_status = old_status;
            }
            
            target->status = new_status;
            
            // Notify callback on status change
            if (new_status != old_status && checker->callback) {
                checker->callback(target->address, target->port, new_status, checker->callback_data);
            }
        }
        
        // Sleep for interval
        sleep(checker->interval_sec);
    }
    
    printf("Health checker thread stopped\n");
    
    return NULL;
}

health_checker_t *health_checker_create(health_check_mode_t mode,
                                        uint32_t interval_sec,
                                        uint32_t timeout_sec,
                                        health_status_callback_t callback,
                                        void *callback_data) {
    health_checker_t *checker = (health_checker_t *)malloc(sizeof(health_checker_t));
    if (!checker) {
        return NULL;
    }
    
    checker->targets = (health_target_t **)malloc(sizeof(health_target_t *) * INITIAL_TARGET_CAPACITY);
    if (!checker->targets) {
        free(checker);
        return NULL;
    }
    
    checker->target_count = 0;
    checker->target_capacity = INITIAL_TARGET_CAPACITY;
    checker->mode = mode;
    checker->interval_sec = interval_sec > 0 ? interval_sec : 5;
    checker->timeout_sec = timeout_sec > 0 ? timeout_sec : 2;
    checker->failure_threshold = FAILURE_THRESHOLD;
    checker->callback = callback;
    checker->callback_data = callback_data;
    checker->running = 0;
    
    printf("Health checker created (mode: %s, interval: %us, timeout: %us)\n",
           mode == HEALTH_CHECK_HTTP ? "HTTP" : "TCP",
           checker->interval_sec, checker->timeout_sec);
    
    return checker;
}

int health_checker_add_target(health_checker_t *checker, const char *address, uint16_t port) {
    if (!checker || !address) {
        return -1;
    }
    
    // Check if we need to expand capacity
    if (checker->target_count >= checker->target_capacity) {
        size_t new_capacity = checker->target_capacity * 2;
        health_target_t **new_targets = (health_target_t **)realloc(
            checker->targets, sizeof(health_target_t *) * new_capacity);
        
        if (!new_targets) {
            return -1;
        }
        
        checker->targets = new_targets;
        checker->target_capacity = new_capacity;
    }
    
    health_target_t *target = (health_target_t *)malloc(sizeof(health_target_t));
    if (!target) {
        return -1;
    }
    
    target->address = strdup(address);
    if (!target->address) {
        free(target);
        return -1;
    }
    
    target->port = port;
    target->status = HEALTH_STATUS_UNKNOWN;
    target->last_check = 0;
    target->consecutive_failures = 0;
    target->user_data = NULL;
    
    checker->targets[checker->target_count++] = target;
    
    printf("Added health check target: %s:%d\n", address, port);
    
    return 0;
}

int health_checker_remove_target(health_checker_t *checker, const char *address, uint16_t port) {
    if (!checker || !address) {
        return -1;
    }
    
    for (size_t i = 0; i < checker->target_count; i++) {
        health_target_t *target = checker->targets[i];
        if (strcmp(target->address, address) == 0 && target->port == port) {
            free(target->address);
            free(target);
            
            // Shift remaining targets
            for (size_t j = i; j < checker->target_count - 1; j++) {
                checker->targets[j] = checker->targets[j + 1];
            }
            
            checker->target_count--;
            printf("Removed health check target: %s:%d\n", address, port);
            
            return 0;
        }
    }
    
    return -1;
}

int health_checker_start(health_checker_t *checker) {
    if (!checker || checker->running) {
        return -1;
    }
    
    checker->running = 1;
    
    if (pthread_create(&checker->thread, NULL, health_checker_thread, checker) != 0) {
        checker->running = 0;
        return -1;
    }
    
    printf("Health checker started\n");
    
    return 0;
}

void health_checker_stop(health_checker_t *checker) {
    if (checker && checker->running) {
        checker->running = 0;
        pthread_join(checker->thread, NULL);
        printf("Health checker stopped\n");
    }
}

health_status_t health_checker_get_status(health_checker_t *checker,
                                           const char *address,
                                           uint16_t port) {
    if (!checker || !address) {
        return HEALTH_STATUS_UNKNOWN;
    }
    
    for (size_t i = 0; i < checker->target_count; i++) {
        health_target_t *target = checker->targets[i];
        if (strcmp(target->address, address) == 0 && target->port == port) {
            return target->status;
        }
    }
    
    return HEALTH_STATUS_UNKNOWN;
}

void health_checker_destroy(health_checker_t *checker) {
    if (checker) {
        health_checker_stop(checker);
        
        for (size_t i = 0; i < checker->target_count; i++) {
            health_target_t *target = checker->targets[i];
            if (target) {
                free(target->address);
                free(target);
            }
        }
        
        free(checker->targets);
        free(checker);
        
        printf("Health checker destroyed\n");
    }
}
