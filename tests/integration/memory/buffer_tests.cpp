#include <gtest/gtest.h>

#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

namespace cb::vulkan
{

TEST_F(ValidatedVulkanDevice, CreatesBuffer)
{
    MemoryAllocator const allocator { *_logical_device };

    Buffer const buffer {
        allocator,
        {
            .size = 1024U,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.native()));
    EXPECT_EQ(buffer.size(), 1024U);
}

TEST_F(ValidatedVulkanDevice, RejectsZeroSizedBuffer)
{
    MemoryAllocator const allocator { *_logical_device };

    EXPECT_THROW(
        (Buffer { allocator,
            {
                .size = 0U,
                .usage = vk::BufferUsageFlagBits::eTransferDst,
            },
        }),
        std::invalid_argument
    );

}

TEST_F(ValidatedVulkanDevice, RejectsEmptyBufferUsage)
{
    MemoryAllocator const allocator { *_logical_device };

    EXPECT_THROW(
        (Buffer { allocator,
            {
                .size = 2048U,
                .usage = { },
            },
        }),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanDevice, CreatesIndependentBuffers)
{
    MemoryAllocator const allocator { *_logical_device };

    Buffer const buffer_a {
        allocator,
        {
            .size = 4096U,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
        },
    };

    Buffer const buffer_b {
        allocator,
        {
            .size = 8192U,
            .usage = vk::BufferUsageFlagBits::eVertexBuffer,
        },
    };


    ASSERT_TRUE(static_cast<bool>(buffer_a.native()));
    ASSERT_TRUE(static_cast<bool>(buffer_a.native()));

    EXPECT_EQ(buffer_a.size(), 4096U);
    EXPECT_EQ(buffer_b.size(), 8192U);

    EXPECT_NE(buffer_a.native(), buffer_b.native());
}

TEST_F(ValidatedVulkanDevice, AllocatesUploadBuffer)
{
    MemoryAllocator const allocator { *_logical_device };

    Buffer const buffer {
        allocator,
        {
            .size   = 16384U,
            .usage  = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Upload
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.native()));
    EXPECT_EQ(buffer.size(), 16384U);
}

TEST_F(ValidatedVulkanDevice, AllocatesReadbackBuffer)
{
    MemoryAllocator const allocator { *_logical_device };

    Buffer const buffer {
        allocator,
        {
            .size   = 32768U,
            .usage  = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Readback
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.native()));
    EXPECT_EQ(buffer.size(), 32768U);
}

TEST_F(ValidatedVulkanDevice, ReleasesBufferAllocation)
{
    MemoryAllocator const allocator { *_logical_device };

    ::VmaTotalStatistics stats { };
    ::vmaCalculateStatistics(allocator.native(), &stats);
    EXPECT_EQ(stats.total.statistics.allocationBytes, 0U);

    {
        Buffer const buffer {
            allocator,
            {
                .size   = 128U,
                .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            },
        };

        ASSERT_TRUE(static_cast<bool>(buffer.native()));
        EXPECT_EQ(buffer.size(), 128U);

        ::vmaCalculateStatistics(allocator.native(), &stats);
        EXPECT_EQ(stats.total.statistics.allocationBytes, 128U);
    }

    ::vmaCalculateStatistics(allocator.native(), &stats);
    EXPECT_EQ(stats.total.statistics.allocationBytes, 0U);
}

}
