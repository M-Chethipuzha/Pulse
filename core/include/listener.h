#ifndef LISTENER_H
#define LISTENER_H

#include <stdint.h>
#include <sys/types.h>

/**
 * Listener Configuration
 * Defines the parameters for socket listening
 */
typedef struct {
    uint16_t port;           // Port to listen on
    int backlog;             // Connection backlog size
    int socket_fd;           // Socket file descriptor
    char *bind_address;      // Address to bind to (NULL for all interfaces)
} listener_config_t;

/**
 * Initialize the listener with given configuration
 * 
 * @param config Listener configuration
 * @return 0 on success, -1 on error
 */
int listener_init(listener_config_t *config);

/**
 * Start accepting connections on the listener
 * 
 * @param config Listener configuration
 * @return 0 on success, -1 on error
 */
int listener_start(listener_config_t *config);

/**
 * Accept a new client connection
 * 
 * @param config Listener configuration
 * @return Client socket file descriptor on success, -1 on error
 */
int listener_accept(listener_config_t *config);

/**
 * Close and cleanup the listener
 * 
 * @param config Listener configuration
 */
void listener_cleanup(listener_config_t *config);

#endif // LISTENER_H
