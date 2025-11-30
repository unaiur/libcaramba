#pragma once

/**
 * @file caramba/buffer.h
 * @brief IO Buffering utilities.
 */

#include <stddef.h>
#include <caramba/slice.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Input/Output Buffer.
 * 
 * A buffer helps to process input/output efficently, allowing to aggregate
 * data in memory until a message is complete.
 *
 * See mem_reserve to check how to allocate a buffer
 */
struct buffer {
    /** points to the begining of the buffer */
    char *begin;
    /** points to the first free position in the buffer */
    char *ptr;
    /** points past the end of the buffer */
    char *end;
};

typedef struct buffer buffer_t;

/**
 * @brief Creates an empty buffer on a chunck of memory
 * 
 * @param storage pointer to begining of the buffer memory
 * @param capacity capacity of the buffer
 * @returns true if there is space left to append more data to the buffer
 */
buffer_t buffer_from_array(char *storage, size_t capacity);

/**
 * @brief Checks if a buffer is empty.
 * 
 * @param buffer a pointer to a buffer
 * @returns true if no data was written to the buffer
 */
bool buffer_is_empty(buffer_t *buffer);

/**
 * @brief Checks if a buffer is full.
 * 
 * @param buffer a pointer to a buffer
 * @returns true if there is space left to append more data to the buffer
 */
bool buffer_is_full(buffer_t *buffer);

/**
 * @brief Returns the number of bytes written into the given buffer.
 *
 * @param buffer a pointer to a buffer
 * @returns the number of used bytes
 */
unsigned buffer_size(buffer_t *buffer);

/**
 * @brief Returns the number of available bytes in the given buffer.
 *
 * @param buffer a pointer to a buffer
 * @returns the number of available bytes
 */
unsigned buffer_avail(buffer_t *buffer);

/**
 * @brief Returns the capacity of the given buffer.
 *
 * It gives how much data the buffer can hold before it is full.
 * 
 * @param buffer a pointer to a buffer
 * @returns the total size in bytes
 */
unsigned buffer_capacity(buffer_t *buffer);

/**
 * @brief Discards all the data written to a given buffer.
 * 
 * @param buffer a pointer to a buffer
 */
void buffer_reset(buffer_t *buffer);

/**
 * @brief Reads data from a file descriptor into the given buffer.
 *
 * It performs a single read from the file descriptor into
 * the buffer. If the buffer was full, returns an error.
 * 
 * @param buffer a pointer to a buffer
 * @param fd an open file descriptor
 * @returns number of bytes readed, or 0 if the file was closed or -1 on error
 */
ssize_t buffer_read_once_from_fd(buffer_t *buffer, int fd);

/**
 * @brief Reads a given number of bytes from a file descriptor.
 * 
 * It performs repeated calls to read data from the given file
 * descriptor until the given number of bytes has been read,
 * the end of file reached or an error found.
 * 
 * @param buffer a pointer to a buffer
 * @param fd an open file descriptor
 * @param nbytes number of bytes to read
 * @returns number of bytes readed or -1 on error
 */
ssize_t buffer_read_nbytes_from_fd(buffer_t *buffer, int fd, unsigned nbytes);

/**
 * @brief Reads from a file descriptor until the end.
 * 
 * It performs repeated calls to read data from the given file descriptor
 * until the end of file has been reached or an error found.
 * It is consired an error if the buffer is completely filled.
 * 
 * @param buffer a pointer to a buffer.
 * @param fd an open file descriptor.
 * @returns number of bytes readed or -1 on error.
 */
ssize_t buffer_read_from_fd_until_end(buffer_t *buffer, int fd);

/**
 * @brief Appends data to a buffer.
 * 
 * Copies the data referenced by the given data slice at the end of the given buffer.
 * If there is not enough free space in the buffer, data is copied until it is filled
 * but -1 is returned.
 * 
 * @param buffer a pointer to a buffer.
 * @param data points to the data to copy.
 * @returns number of bytes copied or -1 on error.
 */
ssize_t buffer_append_slice(buffer_t *buffer, slice_t data);

/**
 * @brief Appends byte to a buffer.
 * 
 * @param buffer a pointer to a buffer.
 * @param c byte to append.
 * @returns 1 if the bytes has been copied or -1 if the buffer was full.
 */
ssize_t buffer_append_char(buffer_t *buffer, char c);

/**
 * @brief Gets a slice containing the used portion of the buffer.
 * 
 * @param buffer a pointer to a buffer.
 * @returns the slice with the data added to the buffer.
 */
slice_t buffer_to_slice(buffer_t *buffer);

/**
 * @brief Gets a iovec containing the used portion of the buffer.
 * 
 * @param buffer a pointer to a buffer.
 * @returns the iovec structure with the data added to the buffer.
 */
struct iovec buffer_to_iovec(buffer_t *buffer);

#ifdef __cplusplus
}
#endif
