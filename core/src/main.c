#include "listener.h"
#include "event_loop.h"
#include "balancer.h"
#include "proxy.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>

#define DEFAULT_PORT 8080
#define DEFAULT_BACKLOG 128

static event_loop_t *g_event_loop = NULL;

/**
 * Signal handler for graceful shutdown
 */
static void signal_handler(int signum) {
    (void)signum;
    LOG_INFO("Received shutdown signal");
    if (g_event_loop) {
        event_loop_stop(g_event_loop);
    }
}

/**
 * Setup signal handlers
 */
static void setup_signals(void) {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
    signal(SIGPIPE, SIG_IGN); // Ignore broken pipe
}

/**
 * Listener accept callback
 */
static void listener_callback(int fd, event_type_t events, void *user_data) {
    (void)fd;
    proxy_t *proxy = (proxy_t *)user_data;
    listener_config_t *listener_config = (listener_config_t *)proxy; // Simplified for now
    
    if (events & EVENT_READ) {
        // Accept new connections
        while (1) {
            int client_fd = listener_accept(listener_config);
            if (client_fd < 0) {
                break; // No more connections to accept
            }
            
            // Handle client connection
            if (proxy_handle_client(proxy, client_fd, NULL) < 0) {
                LOG_ERROR("Failed to handle client connection");
                close(client_fd);
            }
        }
    }
}

/**
 * Print usage information
 */
static void print_usage(const char *program) {
    printf("Usage: %s [options]\n", program);
    printf("Options:\n");
    printf("  -p PORT       Listen port (default: %d)\n", DEFAULT_PORT);
    printf("  -l LOG_FILE   Log file path (default: stdout)\n");
    printf("  -d            Enable debug logging\n");
    printf("  -h            Show this help message\n");
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    char *log_file = NULL;
    log_level_t log_level = LOG_LEVEL_INFO;
    
    // Parse command line arguments
    int opt;
    while ((opt = getopt(argc, argv, "p:l:dh")) != -1) {
        switch (opt) {
            case 'p':
                port = atoi(optarg);
                if (port <= 0 || port > 65535) {
                    fprintf(stderr, "Invalid port: %s\n", optarg);
                    return 1;
                }
                break;
            case 'l':
                log_file = optarg;
                break;
            case 'd':
                log_level = LOG_LEVEL_DEBUG;
                break;
            case 'h':
                print_usage(argv[0]);
                return 0;
            default:
                print_usage(argv[0]);
                return 1;
        }
    }
    
    // Initialize logger
    logger_config_t logger_config = {
        .level = log_level,
        .log_file = log_file,
        .async_mode = 1,
        .buffer_size = 1024
    };
    
    if (logger_init(&logger_config) < 0) {
        fprintf(stderr, "Failed to initialize logger\n");
        return 1;
    }
    
    LOG_INFO("Starting Pulse Load Balancer v1.0");
    
    // Setup signal handlers
    setup_signals();
    
    // Create event loop
    g_event_loop = event_loop_create();
    if (!g_event_loop) {
        LOG_FATAL("Failed to create event loop");
        logger_cleanup();
        return 1;
    }
    
    // Create load balancer
    balancer_t *balancer = balancer_create(STRATEGY_ROUND_ROBIN);
    if (!balancer) {
        LOG_FATAL("Failed to create balancer");
        event_loop_destroy(g_event_loop);
        logger_cleanup();
        return 1;
    }
    
    // Add some test backends (in production, this would come from config)
    balancer_add_backend(balancer, "127.0.0.1", 9001, 1);
    balancer_add_backend(balancer, "127.0.0.1", 9002, 1);
    balancer_add_backend(balancer, "127.0.0.1", 9003, 1);
    
    // Mark all backends as healthy (health checker will update this)
    balancer_update_backend_state(balancer, "127.0.0.1", 9001, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "127.0.0.1", 9002, BACKEND_HEALTHY);
    balancer_update_backend_state(balancer, "127.0.0.1", 9003, BACKEND_HEALTHY);
    
    // Create and initialize listener
    listener_config_t listener_config = {
        .port = port,
        .backlog = DEFAULT_BACKLOG,
        .socket_fd = -1,
        .bind_address = NULL
    };
    
    if (listener_init(&listener_config) < 0) {
        LOG_FATAL("Failed to initialize listener");
        balancer_destroy(balancer);
        event_loop_destroy(g_event_loop);
        logger_cleanup();
        return 1;
    }
    
    if (listener_start(&listener_config) < 0) {
        LOG_FATAL("Failed to start listener");
        listener_cleanup(&listener_config);
        balancer_destroy(balancer);
        event_loop_destroy(g_event_loop);
        logger_cleanup();
        return 1;
    }
    
    // Create proxy
    proxy_t *proxy = proxy_create(g_event_loop, balancer, listener_config.socket_fd);
    if (!proxy) {
        LOG_FATAL("Failed to create proxy");
        listener_cleanup(&listener_config);
        balancer_destroy(balancer);
        event_loop_destroy(g_event_loop);
        logger_cleanup();
        return 1;
    }
    
    // Add listener to event loop
    if (event_loop_add(g_event_loop, listener_config.socket_fd, EVENT_READ,
                       listener_callback, proxy) < 0) {
        LOG_FATAL("Failed to add listener to event loop");
        proxy_destroy(proxy);
        listener_cleanup(&listener_config);
        balancer_destroy(balancer);
        event_loop_destroy(g_event_loop);
        logger_cleanup();
        return 1;
    }
    
    LOG_INFO("Pulse is ready to accept connections on port %d", port);
    
    // Run event loop
    event_loop_run(g_event_loop);
    
    // Cleanup
    LOG_INFO("Shutting down gracefully...");
    proxy_destroy(proxy);
    listener_cleanup(&listener_config);
    balancer_destroy(balancer);
    event_loop_destroy(g_event_loop);
    logger_flush();
    logger_cleanup();
    
    return 0;
}
