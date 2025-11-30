#include <string>

#include "slice_matchers.h"

static slice_t sliceNull = (slice_t){0, 0};
static slice_t slice0 = SLICE_STRING("");
static slice_t slice8 = SLICE_LITERAL("01234567");
static slice_t slice10 = SLICE_LITERAL("0123456789");
static slice_t sliceAtoH = SLICE_LITERAL("ABCDEFGH");

TEST(SliceTest, empty_slice_tests) {
    EXPECT_TRUE(slice_is_empty(slice0));
    EXPECT_EQ(0, slice_length(slice0));
    EXPECT_TRUE(slice_equals(slice0, sliceNull));
    EXPECT_FALSE(slice_equals(slice0, slice8));
    EXPECT_THAT(slice_trim(slice0), IsEmptySlice());
    EXPECT_THAT(slice_sub(slice0, 1, 4), IsEmptySlice());
    EXPECT_THAT(std::string(slice_cstr(slice0)), testing::IsEmpty());
}

TEST(SliceTest, is_empty_should_not_return_true_on_non_empty_slice)
{
    ASSERT_FALSE(slice_is_empty(slice8));
}

TEST(SliceTest, length_should_report_correct_length)
{
    ASSERT_EQ(8, slice_length(slice8));
}

TEST(SliceTest, equals_should_not_match_a_prefix)
{
    EXPECT_FALSE(slice_equals(slice8, slice10));
    EXPECT_FALSE(slice_equals(slice10, slice8));
}

TEST(SliceTest, equals_should_not_match_different_string_with_same_length)
{
    EXPECT_FALSE(slice_equals(slice8, sliceAtoH));
}

TEST(SliceTest, ltrim_should_only_skip_spaces_at_the_beginning)
{
    EXPECT_THAT(slice_ltrim(SLICE_LITERAL(" \t\r x y\t \r")),
        IsEqualSlice(SLICE_LITERAL("x y\t \r")));
}

TEST(SliceTest, ltrim_should_return_empty_slice_when_only_spaces)
{
    EXPECT_THAT(slice_ltrim(SLICE_LITERAL(" \t\r \t \r")), IsEmptySlice());
}

TEST(SliceTest, rtrim_should_only_skip_spaces_at_the_end)
{
    EXPECT_THAT(slice_rtrim(SLICE_LITERAL(" \t\r x y\t \r")),
        IsEqualSlice(SLICE_LITERAL(" \t\r x y")));
}

TEST(SliceTest, rtrim_should_return_empty_slice_when_only_spaces)
{
    EXPECT_THAT(slice_rtrim(SLICE_LITERAL(" \t\r \t \r")), IsEmptySlice());
}

TEST(SliceTest, trim_removes_spaces_at_both_ends)
{
    EXPECT_THAT(slice_trim(SLICE_LITERAL(" \t\r x y\t \r")),
        IsEqualSlice(SLICE_LITERAL("x y")));
}

TEST(SliceTest, trim_should_return_empty_slice_when_only_spaces)
{
    EXPECT_THAT(slice_trim(SLICE_LITERAL(" \t\r \t \r")), IsEmptySlice());
}

TEST(SliceTest, sub_should_return_a_valid_substring)
{
    EXPECT_THAT(slice_sub(slice8, 6, 8), IsEqualSlice(SLICE_LITERAL("67")));
}

TEST(SliceTest, sub_should_stop_at_the_tail_of_the_slice)
{
    EXPECT_THAT(slice_sub(slice8, 6, 4000), IsEqualSlice(SLICE_LITERAL("67")));
}

TEST(SliceTest, sub_should_return_empty_slice_when_both_from_and_to_are_past_the_end)
{
    EXPECT_THAT(slice_sub(slice8, 3000, 4000), IsEmptySlice());
}

TEST(SliceTest, cstr_should_return_a_valid_c_string)
{
    const char str[] = "ABCD";
    EXPECT_THAT(slice_cstr(SLICE_LITERAL(str)), testing::StrEq(str));
}

TEST(SliceTest, consume_until_should_split_the_input_if_delimiter_is_found)
{
    slice_t s = slice8;
    EXPECT_THAT(slice_consume_until(&s, '4'), IsEqualSlice(SLICE_LITERAL("0123")));
    EXPECT_THAT(s, IsEqualSlice(SLICE_LITERAL("567")));
}

TEST(SliceTest, consume_until_should_return_full_slice_if_delimiter_is_not_found)
{
    slice_t s = slice8;
    EXPECT_THAT(slice_consume_until(&s, ':'), IsEqualSlice(slice8));
    EXPECT_THAT(s, IsEmptySlice());
}

TEST(SliceTest, parse_unsigned_should_fail_if_a_non_digit_is_found)
{
    unsigned v;
    EXPECT_EQ(-1, slice_parse_unsigned(SLICE_LITERAL("1a"), &v));
}

TEST(SliceTest, parse_unsigned_should_fail_if_spaces_are_found)
{
    unsigned v;
    EXPECT_EQ(-1, slice_parse_unsigned(SLICE_LITERAL("1 "), &v));
}

TEST(SliceTest, parse_unsigned_should_parse_valid_numbers)
{
    unsigned v;
    ASSERT_EQ(0, slice_parse_unsigned(slice8, &v));
    ASSERT_EQ(1234567, v);
}

TEST(SliceTest, to_iovec)
{
    struct iovec iov = slice_to_iovec(slice8);
    ASSERT_EQ(slice8.begin, iov.iov_base);
    ASSERT_EQ(8, iov.iov_len);
}