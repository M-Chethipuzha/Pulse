#include "event_loop.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <sys/epoll.h>

/**
 * Event data stored with each file descriptor
 */
typedef struct
{
    event_callback_t callback;
    void *user_data;
} event_data_t;

event_loop_t *event_loop_create(void)
{
    event_loop_t *loop = (event_loop_t *)malloc(sizeof(event_loop_t));
    if (!loop)
    {
        LOG_ERROR("Failed to allocate event loop");
        return NULL;
    }

    loop->epoll_fd = epoll_create1(0);
    if (loop->epoll_fd == -1)
    {
        LOG_ERROR("epoll_create1() failed: %s", strerror(errno));
        free(loop);
        return NULL;
    }

    loop->running = 0;
    loop->max_events = MAX_EVENTS;

    LOG_INFO("Event loop created with epoll fd %d", loop->epoll_fd);

    return loop;
}

int event_loop_add(event_loop_t *loop, int fd, event_type_t events,
                   event_callback_t callback, void *user_data)
{
    if (!loop || fd < 0 || !callback)
    {
        LOG_ERROR("Invalid parameters for event_loop_add");
        return -1;
    }

    // Allocate event data
    event_data_t *event_data = (event_data_t *)malloc(sizeof(event_data_t));
    if (!event_data)
    {
        LOG_ERROR("Failed to allocate event data");
        return -1;
    }

    event_data->callback = callback;
    event_data->user_data = user_data;

    // Setup epoll event
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.data.ptr = event_data;

    if (events & EVENT_READ)
    {
        ev.events |= EPOLLIN;
    }
    if (events & EVENT_WRITE)
    {
        ev.events |= EPOLLOUT;
    }

    // Edge-triggered mode for better performance
    ev.events |= EPOLLET;

    if (epoll_ctl(loop->epoll_fd, EPOLL_CTL_ADD, fd, &ev) == -1)
    {
        LOG_ERROR("epoll_ctl(ADD) failed for fd %d: %s", fd, strerror(errno));
        free(event_data);
        return -1;
    }

    LOG_DEBUG("Added fd %d to event loop", fd);

    return 0;
}

int event_loop_modify(event_loop_t *loop, int fd, event_type_t events)
{
    if (!loop || fd < 0)
    {
        LOG_ERROR("Invalid parameters for event_loop_modify");
        return -1;
    }

    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));

    if (events & EVENT_READ)
    {
        ev.events |= EPOLLIN;
    }
    if (events & EVENT_WRITE)
    {
        ev.events |= EPOLLOUT;
    }

    ev.events |= EPOLLET;

    if (epoll_ctl(loop->epoll_fd, EPOLL_CTL_MOD, fd, &ev) == -1)
    {
        LOG_ERROR("epoll_ctl(MOD) failed for fd %d: %s", fd, strerror(errno));
        return -1;
    }

    LOG_DEBUG("Modified fd %d in event loop", fd);

    return 0;
}

int event_loop_remove(event_loop_t *loop, int fd)
{
    if (!loop || fd < 0)
    {
        LOG_ERROR("Invalid parameters for event_loop_remove");
        return -1;
    }

    if (epoll_ctl(loop->epoll_fd, EPOLL_CTL_DEL, fd, NULL) == -1)
    {
        if (errno != ENOENT)
        {
            LOG_ERROR("epoll_ctl(DEL) failed for fd %d: %s", fd, strerror(errno));
            return -1;
        }
    }

    LOG_DEBUG("Removed fd %d from event loop", fd);

    return 0;
}

int event_loop_run(event_loop_t *loop)
{
    if (!loop)
    {
        LOG_ERROR("Invalid event loop");
        return -1;
    }

    struct epoll_event *events = (struct epoll_event *)malloc(
        sizeof(struct epoll_event) * loop->max_events);
    if (!events)
    {
        LOG_ERROR("Failed to allocate events array");
        return -1;
    }

    loop->running = 1;
    LOG_INFO("Event loop started");

    while (loop->running)
    {
        int nfds = epoll_wait(loop->epoll_fd, events, loop->max_events, -1);

        if (nfds == -1)
        {
            if (errno == EINTR)
            {
                continue; // Interrupted by signal, retry
            }
            LOG_ERROR("epoll_wait() failed: %s", strerror(errno));
            break;
        }

        LOG_DEBUG("Event loop iteration: %d events", nfds);

        for (int i = 0; i < nfds; i++)
        {
            event_data_t *event_data = (event_data_t *)events[i].data.ptr;
            if (!event_data)
            {
                LOG_WARN("Null event data encountered");
                continue;
            }

            event_type_t evt = 0;
            if (events[i].events & EPOLLIN)
            {
                evt |= EVENT_READ;
            }
            if (events[i].events & EPOLLOUT)
            {
                evt |= EVENT_WRITE;
            }
            if (events[i].events & (EPOLLERR | EPOLLHUP))
            {
                evt |= EVENT_ERROR;
            }

            // Invoke callback
            if (event_data->callback)
            {
                // Note: We don't have direct access to fd here in this implementation
                // In a production version, we'd store fd in event_data as well
                event_data->callback(-1, evt, event_data->user_data);
            }
        }
    }

    free(events);
    LOG_INFO("Event loop stopped");

    return 0;
}

void event_loop_stop(event_loop_t *loop)
{
    if (loop)
    {
        loop->running = 0;
        LOG_INFO("Event loop stop requested");
    }
}

void event_loop_destroy(event_loop_t *loop)
{
    if (loop)
    {
        if (loop->epoll_fd >= 0)
        {
            close(loop->epoll_fd);
        }
        free(loop);
        LOG_INFO("Event loop destroyed");
    }
}
