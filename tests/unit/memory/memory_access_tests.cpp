#include "CylinderBank/vulkan/memory/make_allocation_info.hpp"

#include <gtest/gtest.h>
#include <vk_mem_alloc.h>

namespace cb::vulkan
{

TEST(MemoryAccessTests, PrefersDeviceMemory)
{
    auto const info = make_allocation_info(MemoryAccess::DevicePreferred);
    EXPECT_EQ(info.usage, VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE);
}

TEST(MemoryAccessTests, UploadMemorySupportsSequentialWrite)
{
    auto const info = make_allocation_info(MemoryAccess::Upload);

    EXPECT_EQ(info.usage, VMA_MEMORY_USAGE_AUTO);
    EXPECT_EQ(info.flags, VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT);
}

TEST(MemoryAccessTests, ReadbackMemorySupportsRadomAccess)
{
    auto const info = make_allocation_info(MemoryAccess::Readback);

    EXPECT_EQ(info.usage, VMA_MEMORY_USAGE_AUTO);
    EXPECT_EQ(info.flags, VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT);
}

} // namespace cb::vulkan