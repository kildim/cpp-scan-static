#include <gtest/gtest.h>

#include "scan.hpp"

TEST(Scan, Placeholder) {
    static_assert(stdx::scan<stdx::details::format_string{}, stdx::details::fixed_string{}, int>().i == 42);
    SUCCEED();
}
