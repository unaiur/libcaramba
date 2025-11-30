#pragma once

#include <caramba/http.h>

int http_parse_header(http_message_t *message, slice_t header);
