#ifndef EVENT_LOOP_H
#define EVENT_LOOP_H

#include <stdint.h>

#define MAX_EVENTS 1024

/**
 * Event types
 */
typedef enum {
    EVENT_READ = 1,
    EVENT_WRITE = 2,
    EVENT_ERROR = 4
} event_type_t;

/**
 * Event callback function type
 */
typedef void (*event_callback_t)(int fd, event_type_t events, void *user_data);

/**
 * Event loop context
 */
typedef struct {
    int epoll_fd;                    // Epoll file descriptor
    int running;                     // Event loop running flag
    int max_events;                  // Maximum events to process per iteration
} event_loop_t;

/**
 * Initialize the event loop
 * 
 * @return Event loop context on success, NULL on error
 */
event_loop_t *event_loop_create(void);

/**
 * Add a file descriptor to the event loop
 * 
 * @param loop Event loop context
 * @param fd File descriptor to monitor
 * @param events Event types to monitor (EVENT_READ | EVENT_WRITE)
 * @param callback Callback function to invoke on events
 * @param user_data User data to pass to callback
 * @return 0 on success, -1 on error
 */
int event_loop_add(event_loop_t *loop, int fd, event_type_t events, 
                   event_callback_t callback, void *user_data);

/**
 * Modify monitoring parameters for a file descriptor
 * 
 * @param loop Event loop context
 * @param fd File descriptor
 * @param events New event types to monitor
 * @return 0 on success, -1 on error
 */
int event_loop_modify(event_loop_t *loop, int fd, event_type_t events);

/**
 * Remove a file descriptor from the event loop
 * 
 * @param loop Event loop context
 * @param fd File descriptor to remove
 * @return 0 on success, -1 on error
 */
int event_loop_remove(event_loop_t *loop, int fd);

/**
 * Run the event loop (blocking)
 * 
 * @param loop Event loop context
 * @return 0 on clean exit, -1 on error
 */
int event_loop_run(event_loop_t *loop);

/**
 * Stop the event loop
 * 
 * @param loop Event loop context
 */
void event_loop_stop(event_loop_t *loop);

/**
 * Destroy the event loop and free resources
 * 
 * @param loop Event loop context
 */
void event_loop_destroy(event_loop_t *loop);

#endif // EVENT_LOOP_H
