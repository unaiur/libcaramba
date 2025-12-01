#include <caramba/log.h>

#include "http_header.h"
#include "http_msg.h"

const char *HTTP_ERROR_INVALID_CONTENT_LENGTH =
    "HTTP content length is invalid";
const char *HTTP_ERROR_TOO_LARGE_CONTENT_LENGTH =
    "HTTP content length exceeds maximum allowed size";

static slice_t SLICE_CLOSE = SLICE_LITERAL("close");
static int parse_connection_header(http_message_t *message, slice_t value) {
  while (!slice_is_empty(value)) {
    slice_t option = slice_trim(slice_consume_until(&value, ','));
    if (slice_equals(option, SLICE_CLOSE)) {
      message->connection_close = true;
    } else {
      LOG_DEBUG("Ignored connection option: [[%.*s]]", slice_length(option),
                option.begin);
    }
  }
  LOG_DEBUG("Header Connection: %s",
            message->connection_close ? "persistent" : "non-persistent");
  return 0;
}

static int parse_content_length_header(http_message_t *message, slice_t value) {
  if (slice_parse_unsigned(value, &message->content_length) != 0) {
    message->error = HTTP_ERROR_INVALID_CONTENT_LENGTH;
    message->error_slice = value;
    return -1;
  }
  if (message->content_length > MAX_HTTP_MESSAGE_LENGTH) {
    message->error = HTTP_ERROR_TOO_LARGE_CONTENT_LENGTH;
    message->error_slice = value;
    return -1;
  }
  LOG_DEBUG("Header Content-Length: %u", message->content_length);
  message->is_content_bounded = true;
  return 0;
}

static int parse_aws_request_id_header(http_message_t *message, slice_t value) {
  message->aws_request_id = value;
  LOG_DEBUG("Header Lambda-Runtime-Aws-Request-Id: %.*s", slice_length(value),
            value.begin);
  return 0;
}

typedef struct {
  slice_t key;
  int (*handler)(http_message_t *response, slice_t value);
} http_header_handler_t;

static http_header_handler_t header_handlers[] = {
    {.key = SLICE_LITERAL("connection"), .handler = parse_connection_header},
    {.key = SLICE_LITERAL("content-length"),
     .handler = parse_content_length_header},
    {.key = SLICE_LITERAL("lambda-runtime-aws-request-id"),
     .handler = parse_aws_request_id_header}};

int http_parse_header(http_message_t *message, slice_t header) {
  slice_t value = header;
  slice_t key = slice_consume_until(&value, ':');
  for (unsigned i = 0; i < sizeof(header_handlers) / sizeof(*header_handlers);
       ++i) {
    if (slice_equals_mixed_case(key, header_handlers[i].key)) {
      value = slice_ltrim(value);
      while (!slice_is_empty(value) && *value.begin == '\n') {
        ++value.begin;
        value = slice_ltrim(value);
      }
      return header_handlers[i].handler(message, slice_ltrim(value));
    }
  }
  LOG_DEBUG("Ignored header: [[%.*s]]", slice_length(header), header.begin);
  return 0;
}
