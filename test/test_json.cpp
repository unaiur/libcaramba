#include <string>

#include <caramba/json.h>

#include "slice_matchers.h"

static char storage1k[1024];
static buffer_t buffer1k = buffer_from_array(storage1k, sizeof storage1k);
static buffer_t buffer8 = buffer_from_array(storage1k, 8);
static buffer_t buffer0 = buffer_from_array(0, 0);

TEST(JsonTest, encode_slice_should_fail_if_buffer_is_empty) {
  ASSERT_EQ(-1, json_encode_slice(&buffer0, SLICE_LITERAL("x")));
}

TEST(JsonTest, encode_slice_should_fail_if_slice_does_not_fit_in_buffer) {
  buffer_reset(&buffer8);
  ASSERT_EQ(-1, json_encode_slice(&buffer8, SLICE_LITERAL("01234567")));
  ASSERT_THAT(buffer_to_slice(&buffer8),
              IsEqualSlice(SLICE_LITERAL("\"0123456")));
}

TEST(JsonTest, encode_slice_should_success_if_slice_does_fit_in_buffer) {
  buffer_reset(&buffer1k);
  ASSERT_EQ(0, json_encode_slice(&buffer1k, SLICE_LITERAL("01234567")));
  ASSERT_THAT(buffer_to_slice(&buffer1k),
              IsEqualSlice(SLICE_LITERAL("\"01234567\"")));
}

TEST(JsonTest, encode_slice_should_encode_all_special_chars) {
  buffer_reset(&buffer1k);
  ASSERT_EQ(
      0, json_encode_slice(&buffer1k, SLICE_LITERAL(" \" \\ \b \f \n \r \t ")));
  ASSERT_THAT(
      buffer_to_slice(&buffer1k),
      IsEqualSlice(SLICE_LITERAL("\" \\\" \\\\ \\b \\f \\n \\r \\t \"")));
}