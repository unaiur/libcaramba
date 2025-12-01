#include <limits.h>
#include <stdlib.h>

#include <caramba/macros.h>
#include <caramba/slice.h>
#include <caramba/mem.h>

static inline bool space(char c)
{
    return c == ' ' || c == '\t' || c == '\r';
}

bool slice_is_empty(slice_t s)
{
    return s.begin == s.end;
}

unsigned slice_length(slice_t s)
{
    return s.end - s.begin;
}

bool slice_equals(slice_t a, slice_t b)
{
    size_t l = slice_length(a);
    return l == slice_length(b) && memcmp(a.begin, b.begin, l) == 0;
}

static inline char asciitolow(char c)
{
    if (c >= 'A' && c <= 'Z')
        return c | 32;
    return c;
}

bool slice_equals_mixed_case(slice_t mixed_case, slice_t lower_case) {
    size_t l = slice_length(mixed_case);
    if (l != slice_length(lower_case)) {
        return false;
    }
    const char *a = mixed_case.begin, *b = lower_case.begin;
    while (l--) {
        if (asciitolow(*a++) != *b++) {
            return false;
        }
    }
    return true;
}

slice_t slice_ltrim(slice_t s)
{
    while (s.begin != s.end && space(*s.begin)) {
        ++s.begin;
    }
    return s;
}

slice_t slice_rtrim(slice_t s)
{
    while (s.begin != s.end && space(s.end[-1])) {
        s.end -= 1;
    }
    return s;
}

slice_t slice_trim(slice_t s)
{
    return slice_ltrim(slice_rtrim(s));
}

slice_t slice_sub(slice_t s, unsigned from, unsigned to)
{
    to = min(to, slice_length(s));
    from = min(from, to);
    return (slice_t){s.begin + from, s.begin + to};
}

char *slice_cstr(slice_t s)
{
    unsigned l = slice_length(s);
    char *res = mem_alloc(l + 1);
    memcpy(res, s.begin, l);
    res[l] = 0;
    return res;
}

slice_t slice_consume_until(slice_t *input, char c)
{
    slice_t result = *input;
    char *ptr = memchr(input->begin, c, slice_length(*input));
    if (ptr == 0) {
        input->begin = input->end;
    } else {
        result.end = ptr;
        input->begin = ptr + 1;
    }
    return result;
}

static inline bool digit(char c)
{
    return c >= '0' && c <= '9';
}

int slice_parse_unsigned(slice_t s, unsigned *result)
{
    const char *ptr = s.begin;
    unsigned value  = 0;
    if (ptr == s.end) {
        return -1;
    }
    do {
        char c = *ptr++;
        if (!digit(c)) {
            return -1;
        }
        unsigned digit_val = c - '0';
        if (value > (UINT_MAX - digit_val) / 10) {
            return -1;  // Overflow detected
        }
        value = value * 10 + digit_val;
    } while (ptr != s.end);
    *result = value;
    return 0;
}

struct iovec slice_to_iovec(slice_t s)
{
    return (struct iovec) { .iov_base = (void *)s.begin, .iov_len = slice_length(s) };
}
