#include "CylinderBank/vulkan/memory/validate_buffer_range.hpp"

#include <gtest/gtest.h>
#include <stdexcept>

namespace cb::vulkan
{

TEST(ValidateRangeTests, AcceptsEntireBufferRange)
{
    EXPECT_NO_THROW(validate_buffer_range(64U, 0U, 64U));
}

TEST(ValidateRangeTests, AcceptsPartialBufferRange)
{
    EXPECT_NO_THROW(validate_buffer_range(64U, 32U, 32U));
}

TEST(ValidateRangeTests, AcceptsEmptyRangeAtBufferEnd)
{
    EXPECT_NO_THROW(validate_buffer_range(64U, 64U, 0U));
}

TEST(ValidateRangeTests, RejectsNonemptyRangeAtBufferEnd)
{
    EXPECT_THROW(validate_buffer_range(64U, 64U, 1U), std::out_of_range);
}

TEST(ValidateRangeTests, RejectsRangeExceedingBufferSize)
{
    EXPECT_THROW(validate_buffer_range(64U, 32U, 33U), std::out_of_range);
}

TEST(ValidateRangeTests, RejectsOverflowingRange)
{
    EXPECT_THROW(validate_buffer_range(64U, UINT64_MAX, 4U), std::out_of_range);
}

} // namespace cb::vulkan