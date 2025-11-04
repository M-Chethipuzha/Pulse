#include "listener.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>

/**
 * Set socket to non-blocking mode
 */
static int set_nonblocking(int fd) {
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags == -1) {
        LOG_ERROR("fcntl(F_GETFL) failed: %s", strerror(errno));
        return -1;
    }
    
    if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) == -1) {
        LOG_ERROR("fcntl(F_SETFL) failed: %s", strerror(errno));
        return -1;
    }
    
    return 0;
}

/**
 * Set socket options for optimal performance
 */
static int set_socket_options(int fd) {
    int optval = 1;
    
    // Enable address reuse
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval)) == -1) {
        LOG_ERROR("setsockopt(SO_REUSEADDR) failed: %s", strerror(errno));
        return -1;
    }
    
    // Enable port reuse (Linux specific)
#ifdef SO_REUSEPORT
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval)) == -1) {
        LOG_WARN("setsockopt(SO_REUSEPORT) failed: %s", strerror(errno));
        // Not fatal, continue
    }
#endif
    
    // Disable Nagle's algorithm for low latency
    if (setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval)) == -1) {
        LOG_WARN("setsockopt(TCP_NODELAY) failed: %s", strerror(errno));
        // Not fatal, continue
    }
    
    return 0;
}

int listener_init(listener_config_t *config) {
    if (!config) {
        LOG_ERROR("Invalid listener config");
        return -1;
    }
    
    // Create socket
    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        LOG_ERROR("socket() failed: %s", strerror(errno));
        return -1;
    }
    
    // Set socket options
    if (set_socket_options(sock_fd) == -1) {
        close(sock_fd);
        return -1;
    }
    
    // Set non-blocking mode
    if (set_nonblocking(sock_fd) == -1) {
        close(sock_fd);
        return -1;
    }
    
    // Bind to address and port
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(config->port);
    
    if (config->bind_address) {
        if (inet_pton(AF_INET, config->bind_address, &addr.sin_addr) != 1) {
            LOG_ERROR("Invalid bind address: %s", config->bind_address);
            close(sock_fd);
            return -1;
        }
    } else {
        addr.sin_addr.s_addr = INADDR_ANY;
    }
    
    if (bind(sock_fd, (struct sockaddr *)&addr, sizeof(addr)) == -1) {
        LOG_ERROR("bind() failed on port %d: %s", config->port, strerror(errno));
        close(sock_fd);
        return -1;
    }
    
    config->socket_fd = sock_fd;
    LOG_INFO("Listener initialized on port %d", config->port);
    
    return 0;
}

int listener_start(listener_config_t *config) {
    if (!config || config->socket_fd < 0) {
        LOG_ERROR("Invalid listener config or uninitialized socket");
        return -1;
    }
    
    int backlog = config->backlog > 0 ? config->backlog : 128;
    
    if (listen(config->socket_fd, backlog) == -1) {
        LOG_ERROR("listen() failed: %s", strerror(errno));
        return -1;
    }
    
    LOG_INFO("Listener started on port %d with backlog %d", config->port, backlog);
    
    return 0;
}

int listener_accept(listener_config_t *config) {
    if (!config || config->socket_fd < 0) {
        LOG_ERROR("Invalid listener config or uninitialized socket");
        return -1;
    }
    
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    
    int client_fd = accept(config->socket_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd == -1) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            LOG_ERROR("accept() failed: %s", strerror(errno));
        }
        return -1;
    }
    
    // Set client socket to non-blocking
    if (set_nonblocking(client_fd) == -1) {
        close(client_fd);
        return -1;
    }
    
    // Disable Nagle's algorithm
    int optval = 1;
    if (setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY, &optval, sizeof(optval)) == -1) {
        LOG_WARN("setsockopt(TCP_NODELAY) failed for client: %s", strerror(errno));
    }
    
    char client_ip[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
    LOG_DEBUG("Accepted connection from %s:%d", client_ip, ntohs(client_addr.sin_port));
    
    return client_fd;
}

void listener_cleanup(listener_config_t *config) {
    if (config && config->socket_fd >= 0) {
        close(config->socket_fd);
        config->socket_fd = -1;
        LOG_INFO("Listener cleaned up");
    }
    
    if (config && config->bind_address) {
        free(config->bind_address);
        config->bind_address = NULL;
    }
}
