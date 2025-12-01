#include <stdlib.h>
#include <string.h>

#include <caramba/log.h>
#include <caramba/mem.h>

#ifndef MEM_SIZE
#define MEM_SIZE 32 * 1024 * 1024
#endif

static size_t mem_used = 0;
static char mem_pool[MEM_SIZE];

// Needed to ensure coverage data is written on error
void __gcov_dump();

void mem_reset(void) { mem_used = 0; }

size_t mem_avail(void) { return MEM_SIZE - mem_used; }

void *mem_alloc(size_t size) {
  void *res = mem_pool + mem_used;
  size_t roundup = (size + 7) & ~7;
  if (roundup < size || roundup > MEM_SIZE - mem_used) {
    LOG_FATAL("out of memory");
  }
  mem_used += roundup;
  return res;
}

buffer_t mem_lock() {
  buffer_t res = (buffer_t){.begin = mem_pool + mem_used,
                            .ptr = mem_pool + mem_used,
                            .end = mem_pool + sizeof mem_pool};
  mem_used = sizeof mem_pool;
  return res;
}

void mem_unlock_and_commit(buffer_t *buffer) {
  mem_used -= buffer_capacity(buffer);
  (void)mem_alloc(buffer_size(buffer));
  buffer->end = mem_pool + mem_used;
}

void mem_unlock_and_rollback(buffer_t *buffer) {
  mem_used -= buffer_capacity(buffer);
  buffer->ptr = buffer->end = buffer->begin = 0;
}