#pragma once
/**
 * @file caramba/macros.h
 * @brief Some utility macros.
 */

/** @brief return the maximum value between a and b */
#define max(a, b)                                                              \
  ({                                                                           \
    __typeof__(a) _a = (a);                                                    \
    __typeof__(b) _b = (b);                                                    \
    _a > _b ? _a : _b;                                                         \
  })

/** @brief return the minimum value between a and b */
#define min(a, b)                                                              \
  ({                                                                           \
    __typeof__(a) _a = (a);                                                    \
    __typeof__(b) _b = (b);                                                    \
    _a < _b ? _a : _b;                                                         \
  })

/** @brief Initializes a iovec structure from a buffer */
#define IOV_BUFFER(BUF, LEN)                                                   \
  (struct iovec) { .iov_base = (void *)(BUF), .iov_len = (LEN) }

/** @brief Initializes a iovec structure from a string */
#define IOV_STRING(STR) IOV_BUFFER(STR, strlen(STR))

/** @brief Initializes a iovec structure from a literal string constant  */
#define IOV_LITERAL(LIT) IOV_BUFFER(LIT, sizeof(LIT) - 1)