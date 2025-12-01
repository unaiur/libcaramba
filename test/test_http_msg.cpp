#include <string>

#include <caramba/mem.h>

#include "slice_matchers.h"

extern "C" {
#include "../src/http_msg.h"
};

static slice_t SIMPLE_HTTP_RESPONSE = SLICE_LITERAL("HTTP/1.1 200 Okay\r\n"
                                                    "Content-Length: \r\n 4\r\n"
                                                    "\r\n"
                                                    "abcd");

static slice_t HTTP_RESPONSE_UNBOUNDED = SLICE_LITERAL("HTTP/1.1 200 Okay\r\n"
                                                       "\r\n"
                                                       "abcd");

static slice_t HTTP_RESPONSE_WITH_UNIX_NEWLINES =
    SLICE_LITERAL("HTTP/1.1 200 Okay\n"
                  "Content-Length: \n 4\n"
                  "\n"
                  "abcd");

static slice_t HTTP_1_0_RESPONSE = SLICE_LITERAL("HTTP/1.0 200 Okay\r\n"
                                                 "Content-Length: 4\r\n"
                                                 "\r\n"
                                                 "abcd");

static slice_t HTTP_RESPONSE_INVALID_STATUS_CODE =
    SLICE_LITERAL("HTTP/1.1 20Z Okay\r\n"
                  "Content-Length: 4\r\n"
                  "\r\n"
                  "abcd");

static slice_t HTTP_RESPONSE_SHORT_STATUS_CODE =
    SLICE_LITERAL("HTTP/1.1 20 Okay\r\n"
                  "Content-Length: 4\r\n"
                  "\r\n"
                  "abcd");

static slice_t HTTP_RESPONSE_INVALID_HEADER =
    SLICE_LITERAL("HTTP/1.1 200 Okay\r\n"
                  "Content-Length: ZZ\r\n"
                  "\r\n"
                  "abcd");

static slice_t HTTP_RESPONSE_INCOMPLETE =
    SLICE_LITERAL("HTTP/1.1 200 Okay\r\n"
                  "Content-Length: \r\n 4\r\n"
                  "\r\n"
                  "ab");

class HttpMsgTest : public testing::Test {
protected:
  void SetUp() override { mem_reset(); }

  void ValidateSimpleHttpMessage(bool bounded = true,
                                 bool close_connection = false) {
    ASSERT_EQ(4, message->content_length);
    ASSERT_EQ(message->is_content_bounded, bounded);
    ASSERT_EQ(message->connection_close, close_connection);
    ASSERT_THAT(message->aws_request_id, IsEmptySlice());

    slice_t body = {(char *)message->body,
                    message->content_length + (char *)message->body};
    ASSERT_THAT(body, IsEqualSlice(SLICE_LITERAL("abcd")));
    ASSERT_EQ(0, message->error);
    ASSERT_THAT(message->error_slice, IsEmptySlice());
  }

  void AssertAllocatedMemory(size_t length) {
    char *ptr = (char *)mem_alloc(1);
    ASSERT_LE(length, ptr - parser.buffer.begin);
  }

  http_message_t *message;
  http_parser_t parser;
};

class HttpResponseTest : public HttpMsgTest {
protected:
  void SetUp() override {
    HttpMsgTest::SetUp();
    memset(&response, 0, sizeof response);
    parser = http_init_response_parser();
    message = &response.m;
  }

  void ValidateSimpleHttpResponse(bool bounded = true,
                                  bool close_connection = false) {
    ASSERT_THAT(response.status_reason, IsEqualSlice(SLICE_LITERAL("Okay")));
    ASSERT_EQ(200, response.status_code);
    ValidateSimpleHttpMessage(bounded, close_connection);
  }

  http_response_t response;
};

TEST_F(HttpResponseTest, handle_bytes_should_parse_a_full_message) {
  buffer_append_slice(&parser.buffer, SIMPLE_HTTP_RESPONSE);
  ASSERT_EQ(0, http_parse_message(&parser, &response.m, false));
  ValidateSimpleHttpResponse();
  AssertAllocatedMemory(slice_length(SIMPLE_HTTP_RESPONSE));
}

TEST_F(HttpResponseTest,
       handle_bytes_should_parse_a_response_with_unix_newlines) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_WITH_UNIX_NEWLINES);
  ASSERT_EQ(0, http_parse_message(&parser, &response.m, false));
  ValidateSimpleHttpResponse();
  AssertAllocatedMemory(slice_length(HTTP_RESPONSE_WITH_UNIX_NEWLINES));
}

TEST_F(HttpResponseTest,
       handle_bytes_should_parse_a_full_message_and_extra_garbage) {
  buffer_append_slice(&parser.buffer, SIMPLE_HTTP_RESPONSE);
  buffer_append_slice(&parser.buffer, SLICE_LITERAL("\r\n"));
  ASSERT_EQ(0, http_parse_message(&parser, &response.m, false));

  ValidateSimpleHttpResponse(true, true);
  AssertAllocatedMemory(slice_length(SIMPLE_HTTP_RESPONSE));
}

class HttpResponseSplitTest : public HttpResponseTest,
                              public ::testing::WithParamInterface<unsigned> {};
TEST_P(HttpResponseSplitTest, handle_bytes_should_handle_split_at_any_point) {
  unsigned point = GetParam();
  buffer_append_slice(&parser.buffer,
                      slice_sub(SIMPLE_HTTP_RESPONSE, 0, point));
  ASSERT_EQ(1, http_parse_message(&parser, &response.m, false));
  buffer_append_slice(&parser.buffer,
                      slice_sub(SIMPLE_HTTP_RESPONSE, point, UINT_MAX));
  ASSERT_EQ(0, http_parse_message(&parser, &response.m, false));

  ValidateSimpleHttpResponse();
  AssertAllocatedMemory(slice_length(SIMPLE_HTTP_RESPONSE));
}

INSTANTIATE_TEST_SUITE_P(HttpResponseSplitTests, HttpResponseSplitTest,
                         testing::Range(1U,
                                        slice_length(SIMPLE_HTTP_RESPONSE)));

TEST_F(HttpResponseTest, handle_bytes_should_fail_on_unsupported_version) {
  buffer_append_slice(&parser.buffer, HTTP_1_0_RESPONSE);

  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));
  // Extra call after error should not have any effect
  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));

  ASSERT_TRUE(response.m.connection_close);
  ASSERT_THAT(response.m.error,
              testing::StrEq("HTTP version is not supported"));
  ASSERT_THAT(response.m.error_slice, IsEqualSlice(SLICE_LITERAL("HTTP/1.0")));
  AssertAllocatedMemory(slice_length(HTTP_1_0_RESPONSE));
}

TEST_F(HttpResponseTest, handle_bytes_should_fail_on_invalid_status_code) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_INVALID_STATUS_CODE);

  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));

  ASSERT_THAT(response.m.error, testing::StrEq("HTTP status code is invalid"));
  ASSERT_THAT(response.m.error_slice, IsEqualSlice(SLICE_LITERAL("20Z")));
  AssertAllocatedMemory(slice_length(HTTP_RESPONSE_INVALID_STATUS_CODE));
}

TEST_F(HttpResponseTest, handle_bytes_should_fail_on_short_status_code) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_SHORT_STATUS_CODE);

  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));

  ASSERT_THAT(response.m.error, testing::StrEq("HTTP status code is invalid"));
  ASSERT_THAT(response.m.error_slice, IsEqualSlice(SLICE_LITERAL("20")));
  AssertAllocatedMemory(slice_length(HTTP_RESPONSE_SHORT_STATUS_CODE));
}

TEST_F(HttpResponseTest, handle_bytes_should_fail_on_invalid_header) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_INVALID_HEADER);

  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));

  ASSERT_THAT(response.m.error,
              testing::StrEq("HTTP content length is invalid"));
  ASSERT_THAT(response.m.error_slice, IsEqualSlice(SLICE_LITERAL("ZZ")));
  AssertAllocatedMemory(slice_length(HTTP_RESPONSE_INVALID_HEADER));
}

TEST_F(HttpResponseTest, handle_bytes_should_handle_unbounded_messages) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_UNBOUNDED);

  ASSERT_EQ(1, http_parse_message(&parser, &response.m, false));
  ASSERT_EQ(0, http_parse_message(&parser, &response.m, true));

  ValidateSimpleHttpResponse(false, true);
  AssertAllocatedMemory(slice_length(HTTP_RESPONSE_UNBOUNDED));
}

TEST_F(
    HttpResponseTest,
    handle_bytes_should_fail_if_connection_closes_before_message_is_complete) {
  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_INCOMPLETE);

  ASSERT_EQ(1, http_parse_message(&parser, &response.m, false));
  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, true));

  ASSERT_THAT(response.m.error,
              testing::StrEq("TCP connection closed unexpectedly"));
  ASSERT_THAT(response.m.error_slice, IsEmptySlice());
}

TEST_F(HttpResponseTest, handle_bytes_should_fail_on_huge_request) {
  char buffer1k[1024];
  memset(buffer1k, 'A', 1024);
  slice_t s = {buffer1k, buffer1k + 1024};

  buffer_append_slice(&parser.buffer, HTTP_RESPONSE_UNBOUNDED);
  for (int i = 0; i < 1024; ++i) {
    ASSERT_EQ(1, http_parse_message(&parser, &response.m, false));
    buffer_append_slice(&parser.buffer, s);
  }
  ASSERT_EQ(-1, http_parse_message(&parser, &response.m, false));

  ASSERT_THAT(response.m.error, testing::StrEq("HTTP message is too large"));
  ASSERT_THAT(response.m.error_slice, IsEmptySlice());
}

class HttpRequestTest : public HttpMsgTest {
protected:
  void SetUp() override {
    HttpMsgTest::SetUp();
    memset(&request, 0, sizeof request);
    parser = http_init_request_parser();
    message = &request.m;
  }
  http_request_t request;
};

TEST_F(HttpRequestTest, parse_should_fail_on_too_long_method) {
  slice_t s = SLICE_LITERAL("MYSUPERLONGMETHOD / HTTP/1.1\r\n\r\n");
  buffer_append_slice(&parser.buffer, s);

  ASSERT_EQ(-1, http_parse_message(&parser, message, false));

  ASSERT_THAT(message->error, testing::StrEq("HTTP method is not supported"));
  ASSERT_THAT(message->error_slice, IsEqualSlice(SLICE_LITERAL("MYSUPERLO")));
  AssertAllocatedMemory(slice_length(s));
}

TEST_F(HttpRequestTest, parse_should_fail_on_too_long_path) {
  char buffer5k[5 * 1024];
  memset(buffer5k, '/', sizeof buffer5k);
  buffer_append_slice(&parser.buffer, SLICE_LITERAL("GET "));
  buffer_append_slice(&parser.buffer,
                      (slice_t){buffer5k, buffer5k + sizeof buffer5k});
  buffer_append_slice(&parser.buffer, SLICE_LITERAL(" HTTP/1.1\n\n"));

  ASSERT_EQ(-1, http_parse_message(&parser, message, false));

  ASSERT_THAT(message->error, testing::StrEq("HTTP path is too large"));
}

TEST_F(HttpRequestTest, parse_should_fail_on_unsupported_version) {
  buffer_append_slice(&parser.buffer, SLICE_LITERAL("GET / HTTP/1.0\r\n\r\n"));

  ASSERT_EQ(-1, http_parse_message(&parser, &request.m, false));

  ASSERT_TRUE(request.m.connection_close);
  ASSERT_THAT(request.m.error, testing::StrEq("HTTP version is not supported"));
  ASSERT_THAT(request.m.error_slice, IsEqualSlice(SLICE_LITERAL("HTTP/1.0")));
  AssertAllocatedMemory(18); // length of "GET / HTTP/1.0\r\n\r\n"
}

static const slice_t HTTP_REQUEST_VALID =
    SLICE_LITERAL("GET / HTTP/1.1\r\n\r\n");
class HttpRequestSplitTest : public HttpRequestTest,
                             public ::testing::WithParamInterface<unsigned> {};
TEST_P(HttpRequestSplitTest, handle_bytes_should_handle_split_at_any_point) {

  unsigned point = GetParam();
  buffer_append_slice(&parser.buffer, slice_sub(HTTP_REQUEST_VALID, 0, point));
  ASSERT_EQ(1, http_parse_message(&parser, &request.m, false));
  buffer_append_slice(&parser.buffer,
                      slice_sub(HTTP_REQUEST_VALID, point, UINT_MAX));
  ASSERT_EQ(0, http_parse_message(&parser, &request.m, false));

  ASSERT_EQ(0, request.m.content_length);
  ASSERT_TRUE(request.m.is_content_bounded);
  ASSERT_FALSE(request.m.connection_close);
  ASSERT_EQ(nullptr, request.m.error);
  AssertAllocatedMemory(slice_length(HTTP_REQUEST_VALID));
}
INSTANTIATE_TEST_SUITE_P(HttpRequestSplitTests, HttpRequestSplitTest,
                         testing::Range(1U, slice_length(HTTP_REQUEST_VALID)));
