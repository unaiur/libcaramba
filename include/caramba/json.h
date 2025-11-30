#pragma once

/**
 * @file caramba/json.h
 * @brief Some utilities to handle JSON data.
 */

#include <caramba/buffer.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Encodes a string slice and appends it to a buffer
 * 
 * @param out buffer where the encoded string is written
 * @param in the stirng slice to encode
 * 
 * @return 0 on success, -1 on error
 * 
 * The function can only fail if the input slice does not
 * fit in the given buffer.
*/
int json_encode_slice(buffer_t *out, slice_t in);

#ifdef __cplusplus
}
#endif
