#ifndef LOGGER_H
#define LOGGER_H

#include <stdarg.h>

/**
 * Log levels
 */
typedef enum {
    LOG_LEVEL_DEBUG,
    LOG_LEVEL_INFO,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR,
    LOG_LEVEL_FATAL
} log_level_t;

/**
 * Logger configuration
 */
typedef struct {
    log_level_t level;           // Minimum log level
    char *log_file;              // Log file path (NULL for stdout)
    int async_mode;              // Enable async logging
    size_t buffer_size;          // Async buffer size
} logger_config_t;

/**
 * Initialize the logger
 * 
 * @param config Logger configuration
 * @return 0 on success, -1 on error
 */
int logger_init(logger_config_t *config);

/**
 * Log a message
 * 
 * @param level Log level
 * @param format Printf-style format string
 * @param ... Format arguments
 */
void logger_log(log_level_t level, const char *format, ...);

/**
 * Log debug message
 */
#define LOG_DEBUG(...) logger_log(LOG_LEVEL_DEBUG, __VA_ARGS__)

/**
 * Log info message
 */
#define LOG_INFO(...) logger_log(LOG_LEVEL_INFO, __VA_ARGS__)

/**
 * Log warning message
 */
#define LOG_WARN(...) logger_log(LOG_LEVEL_WARN, __VA_ARGS__)

/**
 * Log error message
 */
#define LOG_ERROR(...) logger_log(LOG_LEVEL_ERROR, __VA_ARGS__)

/**
 * Log fatal message
 */
#define LOG_FATAL(...) logger_log(LOG_LEVEL_FATAL, __VA_ARGS__)

/**
 * Flush async log buffer
 * 
 * @return 0 on success, -1 on error
 */
int logger_flush(void);

/**
 * Cleanup and close the logger
 */
void logger_cleanup(void);

#endif // LOGGER_H
