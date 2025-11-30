#include <caramba/json.h>

int json_encode_slice(buffer_t *out, slice_t in)
{
    buffer_append_char(out, '\"');
    while (!buffer_is_full(out) && !slice_is_empty(in)) {
        char c = *in.begin++;
        switch (c) {
            case '"':
                buffer_append_char(out, '\\');
                buffer_append_char(out, '"');
                break;
            case '\\':
                buffer_append_char(out, '\\');
                buffer_append_char(out, '\\');
                break;
            case '\b':
                buffer_append_char(out, '\\');
                buffer_append_char(out, 'b');
                break;
            case '\f':
                buffer_append_char(out, '\\');
                buffer_append_char(out, 'f');
                break;
            case '\n':
                buffer_append_char(out, '\\');
                buffer_append_char(out, 'n');
                break;
            case '\r':
                buffer_append_char(out, '\\');
                buffer_append_char(out, 'r');
                break;
            case '\t':
                buffer_append_char(out, '\\');
                buffer_append_char(out, 't');
                break;
            default:
                buffer_append_char(out, c);
        }
    }
    if (buffer_is_full(out)) {
        return -1;
    }
    buffer_append_char(out, '\"');
    return 0;
}
