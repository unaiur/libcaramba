#pragma once

/**
 * @file caramba/iovecs.h
 * @brief Vectorized input/output routines
 */

#include <sys/uio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Array of input/output vectors
 * 
 * An array of iovec structures that represent some
 * content to read or write, send or receive.
 */
struct iovecs
{
    /** @brief pointer to the array of iovec strctures */
    struct iovec *ptr;
    /** @brief number of iovec structures in the array */
    int n;
};
typedef struct iovecs iovecs_t;

/**
 * @brief Writes an array of IO vectors to a file descriptor
 * 
 * @param vecs the array of IO vectors to write
 * @param fd a file descriptor
 * 
 * @returns number of bytes written on success, -1 on error.
 */
ssize_t iovecs_write_all(iovecs_t *vecs, int fd);

#ifdef __cplusplus
}
#endif
