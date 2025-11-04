#include "proxy.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>

#define DEFAULT_BUFFER_SIZE 8192

/**
 * Set socket to non-blocking mode
 */
static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        return -1;
    }
    return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

/**
 * Connect to backend server
 */
static int connect_to_backend(backend_t *backend) {
    if (!backend) {
        return -1;
    }
    
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        LOG_ERROR("Failed to create backend socket: %s", strerror(errno));
        return -1;
    }
    
    // Set non-blocking
    if (set_nonblocking(fd) == -1) {
        close(fd);
        return -1;
    }
    
    // Connect to backend
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(backend->port);
    
    if (inet_pton(AF_INET, backend->address, &addr.sin_addr) != 1) {
        LOG_ERROR("Invalid backend address: %s", backend->address);
        close(fd);
        return -1;
    }
    
    int ret = connect(fd, (struct sockaddr *)&addr, sizeof(addr));
    if (ret == -1 && errno != EINPROGRESS) {
        LOG_ERROR("Failed to connect to backend %s:%d: %s", 
                  backend->address, backend->port, strerror(errno));
        close(fd);
        return -1;
    }
    
    LOG_DEBUG("Connecting to backend %s:%d", backend->address, backend->port);
    
    return fd;
}

/**
 * Client to backend data transfer callback
 */
static void client_read_callback(int fd, event_type_t events, void *user_data) {
    proxy_conn_t *conn = (proxy_conn_t *)user_data;
    
    if (!conn || conn->state == PROXY_STATE_CLOSED) {
        return;
    }
    
    if (events & EVENT_ERROR) {
        LOG_ERROR("Error on client socket");
        proxy_close_connection(conn);
        return;
    }
    
    if (events & EVENT_READ) {
        ssize_t nread = recv(conn->client_fd, 
                             conn->client_buffer + conn->client_buffer_size,
                             DEFAULT_BUFFER_SIZE - conn->client_buffer_size, 0);
        
        if (nread <= 0) {
            if (nread == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
                LOG_DEBUG("Client connection closed");
                proxy_close_connection(conn);
            }
            return;
        }
        
        conn->client_buffer_size += nread;
        LOG_DEBUG("Read %zd bytes from client", nread);
        
        // Try to send to backend
        if (conn->backend_fd >= 0 && conn->client_buffer_size > 0) {
            ssize_t nsent = send(conn->backend_fd,
                                 conn->client_buffer + conn->client_buffer_offset,
                                 conn->client_buffer_size - conn->client_buffer_offset, 0);
            
            if (nsent > 0) {
                conn->client_buffer_offset += nsent;
                conn->bytes_sent += nsent;
                LOG_DEBUG("Sent %zd bytes to backend", nsent);
                
                // Buffer fully sent
                if (conn->client_buffer_offset >= conn->client_buffer_size) {
                    conn->client_buffer_size = 0;
                    conn->client_buffer_offset = 0;
                }
            }
        }
    }
}

/**
 * Backend to client data transfer callback
 */
static void backend_read_callback(int fd, event_type_t events, void *user_data) {
    proxy_conn_t *conn = (proxy_conn_t *)user_data;
    
    if (!conn || conn->state == PROXY_STATE_CLOSED) {
        return;
    }
    
    if (events & EVENT_ERROR) {
        LOG_ERROR("Error on backend socket");
        proxy_close_connection(conn);
        return;
    }
    
    if (events & EVENT_READ) {
        ssize_t nread = recv(conn->backend_fd,
                             conn->backend_buffer + conn->backend_buffer_size,
                             DEFAULT_BUFFER_SIZE - conn->backend_buffer_size, 0);
        
        if (nread <= 0) {
            if (nread == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
                LOG_DEBUG("Backend connection closed");
                proxy_close_connection(conn);
            }
            return;
        }
        
        conn->backend_buffer_size += nread;
        LOG_DEBUG("Read %zd bytes from backend", nread);
        
        // Try to send to client
        if (conn->client_fd >= 0 && conn->backend_buffer_size > 0) {
            ssize_t nsent = send(conn->client_fd,
                                 conn->backend_buffer + conn->backend_buffer_offset,
                                 conn->backend_buffer_size - conn->backend_buffer_offset, 0);
            
            if (nsent > 0) {
                conn->backend_buffer_offset += nsent;
                conn->bytes_received += nsent;
                LOG_DEBUG("Sent %zd bytes to client", nsent);
                
                // Buffer fully sent
                if (conn->backend_buffer_offset >= conn->backend_buffer_size) {
                    conn->backend_buffer_size = 0;
                    conn->backend_buffer_offset = 0;
                }
            }
        }
    }
}

proxy_t *proxy_create(event_loop_t *loop, balancer_t *balancer, int listener_fd) {
    if (!loop || !balancer || listener_fd < 0) {
        LOG_ERROR("Invalid parameters for proxy_create");
        return NULL;
    }
    
    proxy_t *proxy = (proxy_t *)malloc(sizeof(proxy_t));
    if (!proxy) {
        LOG_ERROR("Failed to allocate proxy");
        return NULL;
    }
    
    proxy->loop = loop;
    proxy->balancer = balancer;
    proxy->listener_fd = listener_fd;
    proxy->buffer_size = DEFAULT_BUFFER_SIZE;
    
    LOG_INFO("Proxy created");
    
    return proxy;
}

int proxy_handle_client(proxy_t *proxy, int client_fd, const char *client_ip) {
    if (!proxy || client_fd < 0) {
        LOG_ERROR("Invalid parameters for proxy_handle_client");
        return -1;
    }
    
    // Select backend
    backend_t *backend = balancer_select_backend(proxy->balancer, client_ip);
    if (!backend) {
        LOG_ERROR("No available backend for client");
        close(client_fd);
        return -1;
    }
    
    // Connect to backend
    int backend_fd = connect_to_backend(backend);
    if (backend_fd < 0) {
        close(client_fd);
        return -1;
    }
    
    // Create proxy connection
    proxy_conn_t *conn = (proxy_conn_t *)malloc(sizeof(proxy_conn_t));
    if (!conn) {
        LOG_ERROR("Failed to allocate proxy connection");
        close(client_fd);
        close(backend_fd);
        return -1;
    }
    
    conn->client_fd = client_fd;
    conn->backend_fd = backend_fd;
    conn->backend = backend;
    conn->state = PROXY_STATE_CONNECTED;
    conn->loop = proxy->loop;
    
    // Allocate buffers
    conn->client_buffer = (char *)malloc(proxy->buffer_size);
    conn->backend_buffer = (char *)malloc(proxy->buffer_size);
    
    if (!conn->client_buffer || !conn->backend_buffer) {
        LOG_ERROR("Failed to allocate buffers");
        free(conn->client_buffer);
        free(conn->backend_buffer);
        free(conn);
        close(client_fd);
        close(backend_fd);
        return -1;
    }
    
    conn->client_buffer_size = 0;
    conn->client_buffer_offset = 0;
    conn->backend_buffer_size = 0;
    conn->backend_buffer_offset = 0;
    conn->bytes_sent = 0;
    conn->bytes_received = 0;
    
    // Register with event loop
    event_loop_add(proxy->loop, client_fd, EVENT_READ, client_read_callback, conn);
    event_loop_add(proxy->loop, backend_fd, EVENT_READ, backend_read_callback, conn);
    
    // Update backend connection count
    balancer_backend_conn_start(backend);
    
    LOG_INFO("Established proxy connection: client_fd=%d, backend=%s:%d",
             client_fd, backend->address, backend->port);
    
    return 0;
}

void proxy_close_connection(proxy_conn_t *conn) {
    if (!conn) {
        return;
    }
    
    if (conn->state == PROXY_STATE_CLOSED) {
        return;
    }
    
    conn->state = PROXY_STATE_CLOSED;
    
    // Remove from event loop
    if (conn->loop) {
        if (conn->client_fd >= 0) {
            event_loop_remove(conn->loop, conn->client_fd);
            close(conn->client_fd);
        }
        if (conn->backend_fd >= 0) {
            event_loop_remove(conn->loop, conn->backend_fd);
            close(conn->backend_fd);
        }
    }
    
    // Update backend connection count
    if (conn->backend) {
        balancer_backend_conn_end(conn->backend);
    }
    
    LOG_INFO("Closed proxy connection: sent=%lu, received=%lu",
             conn->bytes_sent, conn->bytes_received);
    
    // Free resources
    free(conn->client_buffer);
    free(conn->backend_buffer);
    free(conn);
}

void proxy_destroy(proxy_t *proxy) {
    if (proxy) {
        free(proxy);
        LOG_INFO("Proxy destroyed");
    }
}
