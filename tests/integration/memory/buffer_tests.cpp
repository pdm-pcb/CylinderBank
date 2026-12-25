#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <vk_mem_alloc.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<Buffer>);
static_assert(!std::is_copy_constructible_v<Buffer>);
static_assert(!std::is_constructible_v<Buffer, Buffer &>);
static_assert(!std::is_constructible_v<Buffer, Buffer const &&>);
static_assert(!std::is_copy_assignable_v<Buffer>);
static_assert(!std::is_assignable_v<Buffer &, Buffer &>);
static_assert(!std::is_assignable_v<Buffer &, Buffer const &&>);
static_assert(std::is_nothrow_move_constructible_v<Buffer>);
static_assert(std::is_nothrow_move_assignable_v<Buffer>);
static_assert(std::is_nothrow_destructible_v<Buffer>);

static_assert(std::is_constructible_v<Buffer, MemoryAllocator &, Buffer::Config const &>);
static_assert(std::is_constructible_v<Buffer, MemoryAllocator const &, Buffer::Config const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<Buffer, MemoryAllocator &&, Buffer::Config const &>);
static_assert(!std::is_constructible_v<Buffer, MemoryAllocator const &&, Buffer::Config const &>);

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

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));
    EXPECT_EQ(buffer.size(), 1024U);
}

TEST_F(ValidatedVulkanMemory, RejectsZeroSizedBuffer)
{
    EXPECT_THROW(
        (Buffer {
            *_allocator,
            {
                .size = 0U,
                .usage = vk::BufferUsageFlagBits::eTransferDst,
            },
        }),
        std::invalid_argument
    );

}

TEST_F(ValidatedVulkanMemory, RejectsEmptyBufferUsage)
{
    EXPECT_THROW(
        (Buffer {
            *_allocator,
            {
                .size = 2048U,
                .usage = { },
            },
        }),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanMemory, CreatesIndependentBuffers)
{
    Buffer const buffer_a {
        *_allocator,
        {
            .size = 4096U,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
        },
    };

    Buffer const buffer_b {
        *_allocator,
        {
            .size = 8192U,
            .usage = vk::BufferUsageFlagBits::eVertexBuffer,
        },
    };


    ASSERT_TRUE(static_cast<bool>(buffer_a.handle()));
    ASSERT_TRUE(static_cast<bool>(buffer_b.handle()));

    EXPECT_EQ(buffer_a.size(), 4096U);
    EXPECT_EQ(buffer_b.size(), 8192U);

    EXPECT_NE(buffer_a.handle(), buffer_b.handle());
}

TEST_F(ValidatedVulkanMemory, AllocatesUploadBuffer)
{
    Buffer const buffer {
        *_allocator,
        {
            .size   = 16384U,
            .usage  = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Upload
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));
    EXPECT_EQ(buffer.size(), 16384U);
}

TEST_F(ValidatedVulkanMemory, AllocatesReadbackBuffer)
{
    Buffer const buffer {
        *_allocator,
        {
            .size   = 32768U,
            .usage  = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Readback
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));
    EXPECT_EQ(buffer.size(), 32768U);
}

TEST_F(ValidatedVulkanMemory, ReleasesBufferAllocation)
{
    ::VmaTotalStatistics stats { };
    ::vmaCalculateStatistics(_allocator->handle(), &stats);

    EXPECT_EQ(stats.total.statistics.allocationCount, 0U);
    EXPECT_EQ(stats.total.statistics.allocationBytes, 0U);

    {
        Buffer const buffer {
            *_allocator,
            {
                .size   = 128U,
                .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            },
        };

        ASSERT_TRUE(static_cast<bool>(buffer.handle()));
        EXPECT_EQ(buffer.size(), 128U);

        ::vmaCalculateStatistics(_allocator->handle(), &stats);
        EXPECT_EQ(stats.total.statistics.allocationCount, 1U);
        EXPECT_GE(stats.total.statistics.allocationBytes, buffer.size());
    }

    ::vmaCalculateStatistics(_allocator->handle(), &stats);
    EXPECT_EQ(stats.total.statistics.allocationCount, 0U);
    EXPECT_EQ(stats.total.statistics.allocationBytes, 0U);
}

TEST_F(ValidatedVulkanMemory, DevicePreferredBufferRejectsHostWrite)
{
    Buffer buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::DevicePreferred
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 3> data {
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03}
    };

    EXPECT_THROW(
        buffer.write_from(data),
        std::logic_error
    );
}

TEST_F(ValidatedVulkanMemory, DevicePreferredBufferRejectsHostRead)
{
    Buffer const buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::DevicePreferred
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 3> data {
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03}
    };

    EXPECT_THROW(
        buffer.read_into(data),
        std::logic_error
    );
}

TEST_F(ValidatedVulkanMemory, UploadBufferRejectsHostRead)
{
    Buffer const buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::Upload
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 3> data {
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03}
    };

    EXPECT_THROW(
        buffer.read_into(data),
        std::logic_error
    );
}

TEST_F(ValidatedVulkanMemory, ReadbackBufferRejectsHostWrite)
{
    Buffer buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::Readback
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 3> data {
        std::byte{0x01},
        std::byte{0x02},
        std::byte{0x03}
    };

    EXPECT_THROW(
        buffer.write_from(data),
        std::logic_error
    );
}

TEST_F(ValidatedVulkanMemory, AcceptsEmptyUploadWrite)
{
    Buffer buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::Upload
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 0> data { };

    EXPECT_NO_THROW(buffer.write_from(data));
}

TEST_F(ValidatedVulkanMemory, AcceptsEmptyReadbackRead)
{
    Buffer const buffer {
        *_allocator,
        {
            .size   = 256U,
            .usage  = vk::BufferUsageFlagBits::eVertexBuffer,
            .access = MemoryAccess::Readback
        },
    };

    ASSERT_TRUE(static_cast<bool>(buffer.handle()));

    std::array<std::byte, 0> data { };

    EXPECT_NO_THROW(buffer.read_into(data));
}

}
