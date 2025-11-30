#include <errno.h>

#include <caramba/iovecs.h>

#ifdef MOCK_SYSTEM_CALLS
#define writev mocked_writev
extern ssize_t (*mocked_writev)(int fd, struct iovec vecs, int nvecs);
#endif

ssize_t iovecs_write_all(iovecs_t *v, int fd)
{
    ssize_t written = 0;
    struct iovec *vecs = v->ptr;
    int nvecs = v->n;

    while (nvecs > 0) {
        vecs->iov_len -= written;
	    written = writev(fd, vecs, nvecs);
        if (written < 0) {
            if (errno != EINTR) {
                return -1;
            }
        } else {
            while ((size_t)written >= vecs->iov_len) {
                written -= vecs->iov_len;
                --nvecs;
                ++vecs;
            }
        }
    }
    return 0;
}
