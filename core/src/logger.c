#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_LOG_MESSAGE 2048
#define ASYNC_BUFFER_SIZE 1024

/**
 * Logger state
 */
typedef struct
{
    log_level_t level;
    FILE *log_file;
    int async_mode;
    pthread_t async_thread;
    pthread_mutex_t mutex;
    char **log_buffer;
    size_t buffer_size;
    size_t buffer_head;
    size_t buffer_tail;
    int running;
} logger_state_t;

static logger_state_t g_logger = {
    .level = LOG_LEVEL_INFO,
    .log_file = NULL,
    .async_mode = 0,
    .running = 0};

/**
 * Get log level name
 */
static const char *get_level_name(log_level_t level)
{
    switch (level)
    {
    case LOG_LEVEL_DEBUG:
        return "DEBUG";
    case LOG_LEVEL_INFO:
        return "INFO";
    case LOG_LEVEL_WARN:
        return "WARN";
    case LOG_LEVEL_ERROR:
        return "ERROR";
    case LOG_LEVEL_FATAL:
        return "FATAL";
    default:
        return "UNKNOWN";
    }
}

/**
 * Get current timestamp string
 */
static void get_timestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", tm_info);
}

/**
 * Async logging thread
 */
static void *async_log_thread(void *arg)
{
    (void)arg;

    while (g_logger.running)
    {
        pthread_mutex_lock(&g_logger.mutex);

        while (g_logger.buffer_head != g_logger.buffer_tail)
        {
            char *message = g_logger.log_buffer[g_logger.buffer_tail];
            if (message)
            {
                FILE *out = g_logger.log_file ? g_logger.log_file : stdout;
                fprintf(out, "%s", message);
                fflush(out);
                free(message);
                g_logger.log_buffer[g_logger.buffer_tail] = NULL;
            }
            g_logger.buffer_tail = (g_logger.buffer_tail + 1) % g_logger.buffer_size;
        }

        pthread_mutex_unlock(&g_logger.mutex);
        usleep(10000); // 10ms
    }

    return NULL;
}

int logger_init(logger_config_t *config)
{
    if (!config)
    {
        return -1;
    }

    g_logger.level = config->level;

    // Open log file if specified
    if (config->log_file)
    {
        g_logger.log_file = fopen(config->log_file, "a");
        if (!g_logger.log_file)
        {
            fprintf(stderr, "Failed to open log file: %s\n", config->log_file);
            return -1;
        }
    }

    // Setup async logging if requested
    if (config->async_mode)
    {
        g_logger.async_mode = 1;
        g_logger.buffer_size = config->buffer_size > 0 ? config->buffer_size : ASYNC_BUFFER_SIZE;

        g_logger.log_buffer = (char **)calloc(g_logger.buffer_size, sizeof(char *));
        if (!g_logger.log_buffer)
        {
            fprintf(stderr, "Failed to allocate log buffer\n");
            if (g_logger.log_file)
            {
                fclose(g_logger.log_file);
            }
            return -1;
        }

        g_logger.buffer_head = 0;
        g_logger.buffer_tail = 0;
        g_logger.running = 1;

        pthread_mutex_init(&g_logger.mutex, NULL);

        if (pthread_create(&g_logger.async_thread, NULL, async_log_thread, NULL) != 0)
        {
            fprintf(stderr, "Failed to create async log thread\n");
            free(g_logger.log_buffer);
            if (g_logger.log_file)
            {
                fclose(g_logger.log_file);
            }
            return -1;
        }
    }

    logger_log(LOG_LEVEL_INFO, "Logger initialized (async: %s)",
               config->async_mode ? "yes" : "no");

    return 0;
}

void logger_log(log_level_t level, const char *format, ...)
{
    if (level < g_logger.level)
    {
        return;
    }

    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));

    char message[MAX_LOG_MESSAGE];
    int offset = snprintf(message, sizeof(message), "[%s] [%s] ",
                          timestamp, get_level_name(level));

    va_list args;
    va_start(args, format);
    vsnprintf(message + offset, sizeof(message) - offset, format, args);
    va_end(args);

    // Add newline
    size_t len = strlen(message);
    if (len < sizeof(message) - 1)
    {
        message[len] = '\n';
        message[len + 1] = '\0';
    }

    if (g_logger.async_mode)
    {
        // Add to async buffer
        pthread_mutex_lock(&g_logger.mutex);

        size_t next_head = (g_logger.buffer_head + 1) % g_logger.buffer_size;
        if (next_head != g_logger.buffer_tail)
        {
            g_logger.log_buffer[g_logger.buffer_head] = strdup(message);
            g_logger.buffer_head = next_head;
        }
        else
        {
            // Buffer full, drop message
            fprintf(stderr, "Log buffer full, dropping message\n");
        }

        pthread_mutex_unlock(&g_logger.mutex);
    }
    else
    {
        // Synchronous logging
        FILE *out = g_logger.log_file ? g_logger.log_file : stdout;
        fprintf(out, "%s", message);
        fflush(out);
    }
}

int logger_flush(void)
{
    if (g_logger.async_mode)
    {
        pthread_mutex_lock(&g_logger.mutex);

        while (g_logger.buffer_head != g_logger.buffer_tail)
        {
            char *message = g_logger.log_buffer[g_logger.buffer_tail];
            if (message)
            {
                FILE *out = g_logger.log_file ? g_logger.log_file : stdout;
                fprintf(out, "%s", message);
                fflush(out);
                free(message);
                g_logger.log_buffer[g_logger.buffer_tail] = NULL;
            }
            g_logger.buffer_tail = (g_logger.buffer_tail + 1) % g_logger.buffer_size;
        }

        pthread_mutex_unlock(&g_logger.mutex);
    }
    else if (g_logger.log_file)
    {
        fflush(g_logger.log_file);
    }
    else
    {
        fflush(stdout);
    }

    return 0;
}

void logger_cleanup(void)
{
    if (g_logger.async_mode && g_logger.running)
    {
        g_logger.running = 0;
        pthread_join(g_logger.async_thread, NULL);
        pthread_mutex_destroy(&g_logger.mutex);

        // Free remaining buffer contents
        for (size_t i = 0; i < g_logger.buffer_size; i++)
        {
            free(g_logger.log_buffer[i]);
        }
        free(g_logger.log_buffer);
    }

    if (g_logger.log_file)
    {
        fclose(g_logger.log_file);
        g_logger.log_file = NULL;
    }

    LOG_INFO("Logger cleanup completed");
}
