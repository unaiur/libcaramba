#pragma once

#include <caramba/buffer.h>
#include <caramba/http.h>
#include <caramba/macros.h>

#define MAX_HTTP_MESSAGE_LENGTH (1024 * 1024)
#define MAX_HTTP_REQUEST_PATH_LENGTH 4096

struct http_parser;

typedef void (*state_handler_t)(struct http_parser *st,
                                http_message_t *response);

typedef struct http_parser {
  buffer_t buffer;
  state_handler_t handler;
  const char *field_start;
} http_parser_t;

enum http_method http_parse_method(slice_t s);
bool http_message_has_body(http_message_t *msg);
http_parser_t http_init_request_parser();
http_parser_t http_init_response_parser();
int http_parse_message(http_parser_t *st, http_message_t *message,
                       bool no_more_data);
