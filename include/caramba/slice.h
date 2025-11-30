#pragma once

/**
 * @file caramba/slice.h
 * @brief Routines to handle string slices.
 */

#include <string.h>
#include <stdbool.h>
#include <sys/uio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A slice represents a region of memory delimited by two pointers.
 * 
 * The byte pointed by begin pointer is included in the slice but
 * the byte pointed by end pointer is not, that is, it is a pointer
 * past the end of the slice.
 */
struct slice {
    /** @brief pointer to the beginning of the slice. */
    const char *begin;
    /** @brief pointer past the end of the slice. */
    const char *end;
};
typedef struct slice slice_t;

/**
 * @brief Creates a slice from a literal string constant.
 */
#define SLICE_LITERAL(LIT) ((slice_t){ LIT, LIT + sizeof(LIT) - 1 })

/**
 * @brief Creates a slice from any nul-terminated string.
 */
#define SLICE_STRING(STR) ((slice_t){ (STR), (STR) + strlen(STR) })

/**
 * @brief Checks if a slice is empty
 * @return true if it is empty
 */
bool slice_is_empty(slice_t s);

/**
 * @brief Get the slice length
 * @return the slice length in bytes
 */
unsigned slice_length(slice_t s);

/**
 * @brief Checks if two slices have the same content.
 * 
 * They have the same content if their length is equal
 * and points to the same byte sequence.
 * 
 * @return true if they are equal.
 */
bool slice_equals(slice_t a, slice_t b);

/**
 * @brief Checks if two slices have the same content ignoring case
 * 
 * They have the same content if their length is equal
 * and points to the same byte sequence after converting fist
 * parameter to ASCII lowercase.
 * 
 * @param mixed_case slice with mixed case which should be converted
 *                  to lowercase before comparing.
 * @param lower_case slice already in lowercase to compare to.
 * 
 * @return true if they are equal.
 */
bool slice_equals_mixed_case(slice_t mixed_case, slice_t lower_case);

/**
 * @brief Creates a new slice without whitespace at the left (begin).
 * 
 * It creates a new slice that points to the same memory region but removing
 * all the whitespaces at the beginning.
 * 
 * We consider whitespace:
 *   * space (ascii code 32)
 *   * tab (ascii code 9)
 *   * carriage return (ascii code 13)
 * 
 * @return the new slice
 */
slice_t slice_ltrim(slice_t s);

/**
 * @brief Creates a new slice without whitespace at the right (end).
 * 
 * It creates a new slice that points to the same memory region but removing
 * all the whitespaces at the end.
 * 
 * We consider whitespace:
 *   * space (ascii code 32)
 *   * tab (ascii code 9)
 *   * carriage return (ascii code 13)
 * 
 * @return the new slice
 */
slice_t slice_rtrim(slice_t s);


/**
 * @brief Creates a new slice without whitespace from both sides
 * 
 * It creates a new slice that points to the same memory region but removing
 * all the whitespaces both at the beginning and at the end.
 * 
 * We consider whitespace:
 *   * space (ascii code 32)
 *   * tab (ascii code 9)
 *   * carriage return (ascii code 13)
 * 
 * @return the new slice
 */
slice_t slice_trim(slice_t s);

/**
 * @brief Creates a new slice from a region of a slice
 * 
 * It creates a new slice containing a subslice of the original
 * slice.
 * 
 * The new slice contains the starting position but not the ending
 * position. If the positions are out of the slice, the slice
 * length is used. For example `slice_sub(s, UINT_MAX, UINT_MAX)` returns
 * an empty slice pointing to the end of s and `slice_sub(s, 4, UINT_MAX`
 * returns an subslice from position 4 until the end of the slice.
 * 
 * @param s is the original slice
 * @param from is the position of the original slice to start from
 * @param to is the positoin of the original slice to finish at
 * 
 * @return the new slice
 */
slice_t slice_sub(slice_t s, unsigned from, unsigned to);

/**
 * @brief Convert a slice to a C string
 * 
 * It allocates the required memory using mem_alloc, copies the
 * slice contents to the new memory and adds a NUL character at
 * the end.
 * 
 * @return a pointer to the newly allocated string.
 */
char *slice_cstr(slice_t s);

/**
 * @brief Consumes bytes from a slice until a character is found
 * 
 * If the input slice contains the given delimiter character, it
 * modifies the input slice, moving the start pointer pass the
 * first occurrence of the delimiter character and returns a new
 * slice contained all the consumed bytes up to (but not including)
 * the delimiter character.
 * 
 * Otherwise, it returns a copy of the input slice, which is then
 * modified to make it empty.
 * 
 * @param input the input slice
 * @param delim the delimiter character
 * @return a slice containing the consumed bytes
 */
slice_t slice_consume_until(slice_t *input, char delim);

/**
 * @brief Parses an input slice as an unsigned integer.
 * 
 * @param s the input slice.
 * @param result a pointer to an unsigned integer where the result is stored.
 * @return 0 on success, -1 if the input slice did not contain
 *     an unsigned integer.
 */
int slice_parse_unsigned(slice_t s, unsigned *result);

/**
 * @brief Converts an input slice into a iovec structure
 * 
 * @param s the input slice
 * @return a iovec structure containing the same bytes than the input slice
 */
struct iovec slice_to_iovec(slice_t s);

#ifdef __cplusplus
}
#endif
