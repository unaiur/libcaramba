#pragma once

/**
 * @file caramba/log.h
 * @brief Logging facility.
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Levels of logging messages.
 */
enum log_level {
  /** @brief a fatal error that causes the program to abort */
  LEVEL_FATAL,
  /** @brief an error that causes the current request to fail */
  LEVEL_ERROR,
  /** @brief a recoverable error that will be retried or work around */
  LEVEL_WARN,
  /** @brief important information not related to any error */
  LEVEL_INFO,
  /** @brief debug information */
  LEVEL_DEBUG
};

void do_log(const char *file, unsigned line, int level, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));

/**
 * @brief Log a message with a dynamic level.
 * @param LEVEL the logging level
 * @param FMT the formatting string
 */
#define LOG(LEVEL, FMT, ...)                                                   \
  do_log(__FILE__, __LINE__, LEVEL, FMT, ##__VA_ARGS__)

/**
 * @brief Log a fatal error.
 * @param FMT the formatting string
 */
#define LOG_FATAL(FMT, ...) LOG(LEVEL_FATAL, FMT, ##__VA_ARGS__), fatal()
/**
 * @brief Log an error.
 * @param FMT the formatting string
 */
#define LOG_ERROR(FMT, ...) LOG(LEVEL_ERROR, FMT, ##__VA_ARGS__)
/**
 * @brief Log a warning.
 * @param FMT the formatting string
 */
#define LOG_WARN(FMT, ...) LOG(LEVEL_WARN, FMT, ##__VA_ARGS__)
/**
 * @brief Log an informational message.
 * @param FMT the formatting string
 */
#define LOG_INFO(FMT, ...) LOG(LEVEL_INFO, FMT, ##__VA_ARGS__)

#if NDEBUG
static inline int
    __attribute__((format(printf, 1, 2))) do_nothing(const char *fmt, ...) {
  (void)fmt;
  return 0;
}
#define LOG_DEBUG(FMT, ...) do_nothing(FMT, ##__VA_ARGS__)
#else
/**
 * @brief Log a debug message in debug builds.
 * In release builds, it does nothing.
 * @param FMT the formatting string
 */
#define LOG_DEBUG(FMT, ...)                                                    \
  do_log(__FILE__, __LINE__, LEVEL_DEBUG, FMT, ##__VA_ARGS__)
#endif

void fatal() __attribute__((noreturn));

#ifdef __cplusplus
}
#endif
