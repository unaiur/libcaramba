#include <errno.h>
#include <stdio.h>

#include <caramba/buffer.h>
#include <caramba/http.h>
#include <caramba/log.h>

#include "http_msg.h"

int http_make_request(int fd, iovecs_t *request, http_response_t *response) {
  memset(response, 0, sizeof *response);

  if (iovecs_write_all(request, fd) < 0) {
    LOG_ERROR("HTTP request failed: error %d sending the request: %s", errno,
              strerror(errno));
    response->m.error = strerror(errno);
    return -1;
  }
  LOG_DEBUG("HTTP request sent. Waiting for the response...");

  http_parser_t parser;
  http_init_response_parser(&parser);
  int res;
  do {
    ssize_t bytes = buffer_read_once_from_fd(&parser.buffer, fd);
    if (bytes == -1) {
      LOG_ERROR("HTTP request failed: error %d receiving the response: %s",
                errno, strerror(errno));
      response->m.error = strerror(errno);
      return -1;
    }
    res = http_parse_message(&parser, &response->m, bytes == 0);
  } while (res == 1);
  return res;
}
