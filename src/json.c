#include <caramba/json.h>
#include <stdio.h>

static void json_encode_control_char(buffer_t *out, unsigned char c) {
  char buf[7];
  snprintf(buf, sizeof(buf), "\\u%04x", c);
  buffer_append_slice(out, (slice_t){buf, buf + 6});
}

int json_encode_slice(buffer_t *out, slice_t in) {
  buffer_append_char(out, '\"');
  while (!buffer_is_full(out) && !slice_is_empty(in)) {
    unsigned char c = *in.begin++;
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
      if (c < 0x20) {
        json_encode_control_char(out, c);
      } else {
        buffer_append_char(out, c);
      }
    }
  }
  if (buffer_is_full(out)) {
    return -1;
  }
  buffer_append_char(out, '\"');
  return 0;
}
