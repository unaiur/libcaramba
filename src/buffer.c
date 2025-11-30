#include <errno.h>
#include <unistd.h>

#include <caramba/buffer.h>
#include <caramba/log.h>
#include <caramba/macros.h>

buffer_t buffer_from_array(char *storage, size_t capacity)
{
    return (buffer_t) { storage, storage, storage + capacity };
}

bool buffer_is_empty(buffer_t *buffer)
{
    return buffer->begin == buffer->ptr;
}

bool buffer_is_full(buffer_t *buffer)
{
    return buffer->end == buffer->ptr;
}

unsigned buffer_size(buffer_t *buffer)
{
    return buffer->ptr - buffer->begin;
}

unsigned buffer_avail(buffer_t *buffer)
{
    return buffer->end - buffer->ptr;
}

unsigned buffer_capacity(buffer_t *buffer)
{
    return buffer->end - buffer->begin;
}

void buffer_reset(buffer_t *buffer)
{
    buffer->ptr = buffer->begin;
}

ssize_t buffer_append_slice(buffer_t *buffer, slice_t data)
{
    unsigned data_len = slice_length(data);
    unsigned len = min(data_len, buffer_avail(buffer));
    memcpy(buffer->ptr, data.begin, len);
    buffer->ptr += len;
    return len < data_len ? -1 : (ssize_t)len;
}

ssize_t buffer_append_char(buffer_t *buffer, char c)
{
    if (buffer->ptr != buffer->end) {
        *(buffer->ptr)++ = c;
        return 1;
    }
    return -1;
}

static ssize_t _read_fd(buffer_t *buffer, int fd, unsigned nbytes)
{
    ssize_t bytes;
    
    do {
        bytes = read(fd, buffer->ptr, nbytes);
    } while (bytes < 0 && errno == EINTR);

    if (bytes < 0) {
        LOG_ERROR("Error %d reading from file descriptor: %s", errno, strerror(errno));
        return -1;
    }
    buffer->ptr += bytes;
    return bytes;
}

ssize_t buffer_read_once_from_fd(buffer_t *buffer, int fd)
{
    if (buffer_is_full(buffer)) {
        LOG_ERROR("Error reading from file descriptor: out of memory");
        return -1;
    }
    return _read_fd(buffer, fd, buffer_avail(buffer));
}

ssize_t buffer_read_nbytes_from_fd(buffer_t *buffer, int fd, unsigned nbytes)
{
    if (nbytes > buffer_avail(buffer)) {
        LOG_ERROR("Error reading from file descriptor: out of memory");
        return -1;
    }
    ssize_t result = 0;
    while (nbytes > 0) {
        ssize_t bytes = _read_fd(buffer, fd, nbytes);
        if (bytes < 0) {
            return -1;
        }
        if (bytes == 0) {
            return result;
        }
        result += bytes;
        nbytes -= bytes;
    }
    return result;
}

ssize_t buffer_read_from_fd_until_end(buffer_t *buffer, int fd)
{
    ssize_t unused = buffer_avail(buffer);
    ssize_t result = buffer_read_nbytes_from_fd(buffer, fd, unused);
    if (result != unused) {
        return result;
    }
    LOG_ERROR("Error reading from file descriptor: out of memory");
    return -1;
}

slice_t buffer_to_slice(buffer_t *buffer)
{
    return (slice_t) {buffer->begin, buffer->ptr};
}

struct iovec buffer_to_iovec(buffer_t *buffer)
{
    return (struct iovec){.iov_base = buffer->begin, .iov_len = buffer_size(buffer)};
}
