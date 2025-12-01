#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include <caramba/log.h>

static const char *LEVEL_NAME[] = {"FATAL", "ERROR", "WARN", "INFO", "DEBUG"};

void do_log(const char *file, unsigned line, int level, const char *fmt, ...) {
  char message[1024];
  char *last_slash = strrchr(file, '/');
  if (last_slash != 0) {
    file = last_slash + 1;
  }
  va_list args;
  va_start(args, fmt);
  vsnprintf(message, sizeof message, fmt, args);

  // timestamp buffer must fit: "YYYY-MM-DD HH:MM:SS" (19) + ".XXXXXX" (7) +
  // null (1) = 27 bytes
  char timestamp[32];
  struct timeval tv;
  struct tm tm;
  gettimeofday(&tv, NULL);
  strftime(timestamp, sizeof timestamp, "%Y-%m-%d %H:%M:%S",
           gmtime_r(&tv.tv_sec, &tm));
  // Format adds max 7 chars (.XXXXXX), buffer has 13 bytes remaining after
  // strftime
  sprintf(timestamp + strlen(timestamp), ".%06ld", tv.tv_usec);
  fprintf(stderr, "%s %s [%s:%u] %s\n", timestamp, LEVEL_NAME[level], file,
          line, message);
}

void fatal() {
#ifdef COVERAGE_ENABLED
  void __gcov_dump();
  __gcov_dump(), abort();
#else
  abort();
#endif
}