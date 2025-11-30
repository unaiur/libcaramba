#pragma once
/** 
 * @file caramba/mem.h
 * @brief Memory management routines.
 * 
 * For most lambda functions, each invocation is independent and (almost) no state is
 * saved from request to request.
 * 
 * Therefore, a easy memory management strategy is allocate memory from a pool and
 * then free all together when a request is finished.
 * 
 * This module provides some routines to implement that strategy.
 */
#include <stddef.h>

#include <caramba/buffer.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Resets the memory pool and frees all allocated memory.
 */
void mem_reset();

/**
 * @brief Check the amount of memory available in the memory pool.
 * 
 * If the pool is locked, it return 0.
 * 
 * @return the number of available bytes
*/
size_t mem_avail();

/**
 * @brief Allocates a block of memory from the pool.
 * 
 * If the memory pool is locked or full, it aborts and
 * the program fails. To avoid it, use mem_avail to check
 * the remaining memory.
 * 
 * @param capacity the size of the block
 * 
 * @return a pointer to the allocated block.
 */
void *mem_alloc(size_t capacity);

/**
 * @brief Lock the memory pool.
 * 
 * Locks down the memory pool and returns a buffer with
 * all the remaining memory.
 * 
 * Any allocation will fail until the pool is unlocked.
 * 
 * @return a buffer administering all free memory in the pool.
 */
buffer_t mem_lock();

/**
 * @brief Commit used memory and unlock the pool.
 * 
 * Trims unused memory out of the given buffer, which must
 * be produced by mem_lock() and commits the used memory
 * in the buffer.
 * 
 * @param buffer the buffer returned by a previous mem_lock call.
 */
void mem_unlock_and_commit(buffer_t *buffer);

/**
 * @brief Discards buffer memory and unlock the pool.
 * 
 * Unlocks the memory pool and frees the memory pointed to
 * the given buffer, which should be produced by mem_lock()
 * and is reset to empty after this call.
 * 
 * @param buffer the buffer returned by a previous mem_lock call.
 */
void mem_unlock_and_rollback(buffer_t *buffer);

#ifdef __cplusplus
}
#endif
