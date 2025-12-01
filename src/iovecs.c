#include <errno.h>

#include <caramba/iovecs.h>

#ifdef MOCK_SYSTEM_CALLS
#define writev mocked_writev
extern ssize_t (*mocked_writev)(int fd, struct iovec vecs, int nvecs);
#endif

ssize_t iovecs_write_all(iovecs_t *v, int fd) {
  size_t written = 0;
  struct iovec *vecs = v->ptr;
  int nvecs = v->n;

  while (nvecs > 0) {
    vecs->iov_len -= written;
    ssize_t res = writev(fd, vecs, nvecs);
    if (res < 0) {
      if (errno != EINTR) {
        return -1;
      }
      written = 0;
    } else {
      written = (size_t)res;
      while (written >= vecs->iov_len) {
        written -= vecs->iov_len;
        --nvecs;
        ++vecs;
      }
    }
  }
  return 0;
}
