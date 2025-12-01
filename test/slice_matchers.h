#pragma once

#include <caramba/slice.h>
#include <gmock/gmock.h>
#include <gtest/gtest.h>

MATCHER(IsEmptySlice, "") { return slice_is_empty(arg); }

MATCHER_P(IsEqualSlice, value, "") { return slice_equals(value, arg); }
