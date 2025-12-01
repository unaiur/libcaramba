#include <string>

extern "C" {
#include "../src/http_header.h"
};

#include "slice_matchers.h"

TEST(HttpHeaderTest, parse_header_should_ignore_unknown_headers) {
  http_message_t message;
  memset(&message, 0, sizeof message);
  const http_message_t orig_message = message;

  ASSERT_EQ(0, http_parse_header(&message, SLICE_LITERAL("X-Header-A: 1234")));
  ASSERT_EQ(0, memcmp(&orig_message, &message, sizeof message));
}

TEST(HttpHeaderTest, parse_header_should_correctly_parse_connection_header) {
  http_message_t message = {};
  ASSERT_EQ(0,
            http_parse_header(
                &message,
                SLICE_LITERAL("Connection:\r\n 1234, close, somethingelse")));
  ASSERT_TRUE(message.connection_close);
}

TEST(HttpHeaderTest,
     parse_header_should_correctly_parse_invalid_connection_header) {
  http_message_t message = {};
  ASSERT_EQ(0, http_parse_header(
                   &message,
                   SLICE_LITERAL("Connection:\r\n 1234 close, somethingelse")));
  ASSERT_FALSE(message.connection_close);
}

TEST(HttpHeaderTest,
     parse_header_should_fail_on_invalid_content_length_header) {
  http_message_t message = {};
  ASSERT_EQ(-1, http_parse_header(
                    &message, SLICE_LITERAL("Content-Length:\r\n 1234 close")));
}

TEST(HttpHeaderTest, parse_header_should_accept_valid_content_length_header) {
  http_message_t message = {};
  ASSERT_EQ(0, http_parse_header(
                   &message, SLICE_LITERAL("Content-Length:\r\n \r\n 1234")));
  ASSERT_EQ(1234, message.content_length);
  ASSERT_TRUE(message.is_content_bounded);
}

TEST(HttpHeaderTest, parse_header_should_accept_aws_request_id_header) {
  http_message_t message = {};
  ASSERT_EQ(
      0, http_parse_header(
             &message, SLICE_LITERAL("LAMBDA-RUNTIME-AWS-REQUEST-ID: 1234")));
  ASSERT_THAT(message.aws_request_id, IsEqualSlice(SLICE_LITERAL("1234")));
}
