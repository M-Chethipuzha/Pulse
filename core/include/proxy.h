#ifndef PROXY_H
#define PROXY_H

#include "balancer.h"
#include "event_loop.h"

/**
 * Proxy connection state
 */
typedef enum {
    PROXY_STATE_CONNECTING,
    PROXY_STATE_CONNECTED,
    PROXY_STATE_CLOSING,
    PROXY_STATE_CLOSED
} proxy_state_t;

/**
 * Proxy connection context
 * Manages bidirectional data flow between client and backend
 */
typedef struct {
    int client_fd;               // Client socket
    int backend_fd;              // Backend socket
    backend_t *backend;          // Selected backend
    proxy_state_t state;         // Connection state
    
    char *client_buffer;         // Buffer for client -> backend data
    size_t client_buffer_size;   // Size of data in client buffer
    size_t client_buffer_offset; // Bytes already sent
    
    char *backend_buffer;        // Buffer for backend -> client data
    size_t backend_buffer_size;  // Size of data in backend buffer
    size_t backend_buffer_offset;// Bytes already sent
    
    event_loop_t *loop;          // Event loop reference
    uint64_t bytes_sent;         // Total bytes sent to backend
    uint64_t bytes_received;     // Total bytes received from backend
} proxy_conn_t;

/**
 * Proxy context (manages all connections)
 */
typedef struct {
    event_loop_t *loop;          // Event loop
    balancer_t *balancer;        // Load balancer
    int listener_fd;             // Listener socket
    size_t buffer_size;          // Default buffer size
} proxy_t;

/**
 * Create a new proxy instance
 * 
 * @param loop Event loop
 * @param balancer Load balancer
 * @param listener_fd Listener socket
 * @return Proxy context on success, NULL on error
 */
proxy_t *proxy_create(event_loop_t *loop, balancer_t *balancer, int listener_fd);

/**
 * Handle a new client connection
 * 
 * @param proxy Proxy context
 * @param client_fd Client socket
 * @param client_ip Client IP address
 * @return 0 on success, -1 on error
 */
int proxy_handle_client(proxy_t *proxy, int client_fd, const char *client_ip);

/**
 * Close a proxy connection
 * 
 * @param conn Proxy connection context
 */
void proxy_close_connection(proxy_conn_t *conn);

/**
 * Destroy the proxy and free resources
 * 
 * @param proxy Proxy context
 */
void proxy_destroy(proxy_t *proxy);

#endif // PROXY_H
