#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/uio.h>
#include <unistd.h>

#include <caramba/buffer.h>
#include <caramba/http.h>
#include <caramba/json.h>
#include <caramba/log.h>
#include <caramba/macros.h>
#include <caramba/mem.h>
#include <caramba/runtime.h>

#define MAX_ATTEMPTS 3
#define SOCKET_TIMEOUT_SECS 10

const char *runtime_api_host;
const char GET_NEXT_INVOCATION_FMT[] =
    "GET /2018-06-01/runtime/invocation/next HTTP/1.1\r\nHost: %s\r\n\r\n";
struct iovec get_next_invocation_request;

static struct sockaddr_in runtime_api_addr;
static int runtime_api_sockfd = -1;

void runtime_init() {
  void install_sigsegv_handler();
  install_sigsegv_handler();

  runtime_api_host = getenv("AWS_LAMBDA_RUNTIME_API");
  if (runtime_api_host == NULL) {
    LOG_FATAL("Unable to retrieve AWS_LAMBDA_RUNTIME_API environment variable");
  }
  int len = asprintf((char **)&get_next_invocation_request.iov_base,
                     GET_NEXT_INVOCATION_FMT, runtime_api_host);
  if (len < 0) {
    LOG_FATAL("Unable to allocate memory for HTTP request");
  }
  get_next_invocation_request.iov_len = len;

  const char *colon = strchr(runtime_api_host, ':');
  if (colon == 0) {
    LOG_FATAL("No TCP port specified in AWS_LAMBDA_RUNTIME_API");
  }

  const char *host = slice_cstr((slice_t){runtime_api_host, colon});
  if (!inet_pton(AF_INET, host, &runtime_api_addr.sin_addr.s_addr)) {
    LOG_FATAL("Error %d parsing runtime api host %s: %s", errno, host,
              strerror(errno));
  }

  ++colon;
  unsigned port;
  if (slice_parse_unsigned(SLICE_STRING(colon), &port) < 0 || port == 0 ||
      port > 65535) {
    LOG_FATAL("Error parsing runtime api port %s: invalid port", colon);
  }

  runtime_api_addr.sin_family = AF_INET;
  runtime_api_addr.sin_port = htons(port);
}

static void open_connection() {
  if (runtime_api_sockfd != -1) {
    return;
  }

  runtime_api_sockfd = socket(AF_INET, SOCK_STREAM, 0);
  if (runtime_api_sockfd == -1) {
    LOG_FATAL("Error %d creating a new socket: %s", errno, strerror(errno));
  }

  struct timeval timeout = {.tv_sec = SOCKET_TIMEOUT_SECS, .tv_usec = 0};
  setsockopt(runtime_api_sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout,
             sizeof(timeout));
  setsockopt(runtime_api_sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout,
             sizeof(timeout));

  if (connect(runtime_api_sockfd, (struct sockaddr *)&runtime_api_addr,
              sizeof(runtime_api_addr)) != 0) {
    LOG_FATAL("Error %d connecting to runtime API: %s", errno, strerror(errno));
  }

  LOG_INFO("Connected to the AWS Lambda runtime server.");
}

static void close_connection() {
  if (runtime_api_sockfd != -1) {
    close(runtime_api_sockfd);
    runtime_api_sockfd = -1;
  }
}

runtime_request_t runtime_get_next_request() {
  int attempts = 0;
  while (attempts++ < MAX_ATTEMPTS) {
    mem_reset();
    open_connection();

    LOG_DEBUG("Sending next invocation request");
    iovecs_t request = {.ptr = &get_next_invocation_request, .n = 1};
    http_response_t response;
    if (http_make_request(runtime_api_sockfd, &request, &response) != 0) {
      close_connection();
    } else if (response.status_code != 200) {
      LOG_ERROR("HTTP Error %d retrieving next request: %.*s",
                response.status_code, slice_length(response.status_reason),
                response.status_reason.begin);
      close_connection();
    } else {
      if (response.m.connection_close) {
        close_connection();
      }
      const char *request_id = slice_cstr(response.m.aws_request_id);
      LOG_INFO("Received invocation request %s", request_id);
      return (runtime_request_t){.aws_request_id = request_id,
                                 .body = response.m.body,
                                 .body_length = response.m.content_length};
    }
  }
  LOG_FATAL("No lambda requests received after %d attempts", attempts);
}

static struct iovec IOV_ERROR = IOV_LITERAL("/error");
static struct iovec IOV_RESPONSE = IOV_LITERAL("/response");

static int try_send_resp(iovecs_t *request) {
  open_connection();

  http_response_t response;
  if (http_make_request(runtime_api_sockfd, request, &response) != 0) {
    return -1;
  }

  if (response.status_code < 200 || response.status_code >= 300) {
    LOG_ERROR("Failed to post lambda invocation result: %u %.*s %.*s",
              response.status_code, slice_length(response.status_reason),
              response.status_reason.begin, response.m.content_length,
              (const char *)response.m.body);
    return -1;
  } else {
    LOG_DEBUG("Lambda invocation result posted successfully: %.*s",
              response.m.content_length, (const char *)response.m.body);
  }

  if (response.m.connection_close) {
    close_connection();
  }
  return 0;
}

static void send_resp(runtime_request_t *req, bool error) {
  // Buffer must fit max unsigned int (10 digits) + null (1) = 11 bytes
  char content_length[20];
  sprintf(content_length, "%u", req->body_length);
  struct iovec vecs[] = {
      IOV_LITERAL("POST /2018-06-01/runtime/invocation/"),
      IOV_STRING(req->aws_request_id),
      error ? IOV_ERROR : IOV_RESPONSE,
      IOV_LITERAL(" HTTP/1.1\r\nHost: "),
      IOV_STRING(runtime_api_host),
      IOV_LITERAL("\r\nContent-Type: application/json\r\nContent-Length: "),
      IOV_STRING(content_length),
      IOV_LITERAL("\r\n\r\n"),
      (struct iovec){.iov_base = (void *)req->body,
                     .iov_len = req->body_length}};
  iovecs_t request = {.ptr = vecs, .n = sizeof(vecs) / sizeof(struct iovec)};

  int attempts = 0;
  while (try_send_resp(&request) != 0) {
    close_connection();
    if (++attempts == MAX_ATTEMPTS) {
      LOG_FATAL(
          "Fatal error: too many retries sending lambda invocation response");
    }
  }
}

void runtime_send_response(runtime_request_t *req) {
  send_resp(req, false);
  LOG_INFO("Successfully posted response for request %s", req->aws_request_id);
}

void runtime_send_error(runtime_request_t *req, char *type, char *message) {
  buffer_t buffer = mem_lock();
  buffer_append_slice(&buffer, SLICE_LITERAL("{\"errorMessage\":"));
  json_encode_slice(&buffer, SLICE_STRING(message));
  buffer_append_slice(&buffer, SLICE_LITERAL(",\"errorType\":"));
  json_encode_slice(&buffer, SLICE_STRING(type));
  buffer_append_slice(&buffer, SLICE_LITERAL(",\"stackTrace\":[]}"));

  if (buffer_is_full(&buffer)) {
    LOG_FATAL("Error posting lambda invocation result: too large error");
  } else {
    mem_unlock_and_commit(&buffer);
    req->body = buffer.begin;
    req->body_length = buffer_size(&buffer);
    send_resp(req, true);
    LOG_WARN("Successfully posted error details for request %s",
             req->aws_request_id);
  }
}
