#pragma once

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <caramba/slice.h>

MATCHER(IsEmptySlice, "")
{
    return slice_is_empty(arg);
}

MATCHER_P(IsEqualSlice, value, "")
{
    return slice_equals(value, arg);
}

static std::ostream& operator<<(std::ostream& os, slice_t value) {
    return os << "slice(" << std::string(value.begin, slice_length(value)) << ')';
}
