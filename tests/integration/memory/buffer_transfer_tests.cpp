#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "CylinderBank/vulkan/commands/submit_and_wait.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "one_timesubmit_and_wait.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <random>
#include <span>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanMemory, CopiesBufferContents)
{
    std::array<std::uint32_t, 4> constexpr expected {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    auto const bytes = std::as_bytes(std::span { expected });

    auto const src_size = bytes.size();
    auto const dst_size = bytes.size();

    Buffer source {
        *_allocator,
        {
            .size = src_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = dst_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = dst_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = dst_size,
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &barrier,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 4> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, CopiesPartialBufferContents)
{
    std::array<std::uint32_t, 4> constexpr original {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    std::array<std::uint32_t, 2> constexpr expected {
        0x12345678U,
        0xABCDEF01U,
    };

    auto const bytes = std::as_bytes(std::span { original });

    auto const src_size = bytes.size();
    auto const dst_size = std::as_bytes(std::span { expected }).size();

    Buffer source {
        *_allocator,
        {
            .size = src_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = dst_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = dst_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = dst_size,
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &barrier,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 2> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, CopiesFromNonzeroSourceOffset)
{
    std::array<std::uint32_t, 4> constexpr original {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    std::array<std::uint32_t, 2> constexpr expected {
        0xDEADBEEFU,
        0x87654321U,
    };

    auto const bytes = std::as_bytes(std::span { original });

    auto const src_size = bytes.size();
    auto const dst_size = std::as_bytes(std::span { expected }).size();

    Buffer source {
        *_allocator,
        {
            .size = src_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = dst_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 2U * sizeof(std::uint32_t),
        .dstOffset = 0U,
        .size = dst_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = dst_size,
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &barrier,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 2> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, WritesUploadBufferAtOffset)
{
    std::array<std::uint32_t, 2> constexpr original {
        0x12345678U,
        0xABCDEF01U,
    };

    std::array<std::uint32_t, 4> constexpr expected {
        0x00000000U,
        0x00000000U,
        0x12345678U,
        0xABCDEF01U,
    };

    auto const bytes = std::as_bytes(std::span { original });

    auto const buffer_size = std::as_bytes(std::span { expected }).size();

    Buffer source {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    // Zero it out
    std::array<std::uint32_t, 4> constexpr initial { };
    source.write_from(std::as_bytes(std::span { initial }));

    // Then copy our data at an offset
    source.write_from(bytes, 2U * sizeof(std::uint32_t));

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = buffer_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const copy_barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eClear | vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = buffer_size,
    };

    vk::DependencyInfo const copy_dependency {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &copy_barrier,
    };

    cmd_buffer.pipelineBarrier2(copy_dependency);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 4> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, ReadsReadbackBufferAtOffset)
{
    std::array<std::uint32_t, 4> constexpr original {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    std::array<std::uint32_t, 2> constexpr expected {
        0xABCDEF01U,
        0xDEADBEEFU,
    };

    auto const bytes = std::as_bytes(std::span { original });

    auto const buffer_size = bytes.size();

    Buffer source {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = buffer_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const copy_barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = buffer_size,
    };

    vk::DependencyInfo const copy_dependency {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &copy_barrier,
    };

    cmd_buffer.pipelineBarrier2(copy_dependency);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 2> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }), sizeof(std::uint32_t));
    EXPECT_EQ(actual, expected);
}

TEST_F(ValidatedVulkanMemory, CopiesLargerBufferContents)
{
    constexpr auto buffer_size = 64U * 1024U;

    std::vector<std::uint32_t> expected(buffer_size / sizeof(std::uint32_t));

    std::mt19937 generator { 42U };

    std::ranges::generate(expected, [&generator]() { return generator(); });

    auto const bytes = std::as_bytes(std::span { expected });

    auto const src_size = bytes.size();
    auto const dst_size = bytes.size();

    Buffer source {
        *_allocator,
        {
            .size = src_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = dst_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = dst_size,
    };

    vk::CopyBufferInfo2 const copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = dst_size,
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &barrier,
    };

    cmd_buffer.pipelineBarrier2(dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, (buffer_size / sizeof(std::uint32_t))> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_THAT(actual, testing::ElementsAreArray(expected));
}

TEST_F(ValidatedVulkanMemory, CopiesThroughDevicePreferredBuffer)
{
    std::array<std::uint32_t, 4> constexpr expected {
        0x12345678U,
        0xABCDEF01U,
        0xDEADBEEFU,
        0x87654321U,
    };

    auto const bytes = std::as_bytes(std::span { expected });
    auto const buffer_size = bytes.size();

    Buffer source {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::Upload,
        },
    };

    Buffer const intermediate
    {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst
                    | vk::BufferUsageFlagBits::eTransferSrc,
            .access = MemoryAccess::DevicePreferred,
        },
    };

    Buffer const destination {
        *_allocator,
        {
            .size = buffer_size,
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        },
    };

    source.write_from(bytes);

    CommandPool pool {
        *_logical_device,
        _logical_device->graphics_queue_family_index(),
    };

    auto const cmd_buffers = pool.allocate_primary_buffers();
    ASSERT_EQ(cmd_buffers.size(), 1U);

    auto const &cmd_buffer = cmd_buffers.front();

    cmd_buffer.begin(
        vk::CommandBufferBeginInfo {
            .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
        }
    );

    vk::BufferCopy2 const region {
        .srcOffset = 0U,
        .dstOffset = 0U,
        .size = buffer_size,
    };

    vk::CopyBufferInfo2 const staging_copy_info {
        .srcBuffer = source.handle(),
        .dstBuffer = intermediate.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(staging_copy_info);

    vk::BufferMemoryBarrier2 const staging_barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eCopy,
        .dstAccessMask = vk::AccessFlagBits2::eTransferRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = intermediate.handle(),
        .offset = 0U,
        .size = buffer_size,
    };

    vk::DependencyInfo const staging_dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &staging_barrier,
    };

    cmd_buffer.pipelineBarrier2(staging_dependency_info);

    vk::CopyBufferInfo2 const dst_copy_info {
        .srcBuffer = intermediate.handle(),
        .dstBuffer = destination.handle(),
        .regionCount = 1U,
        .pRegions = &region,
    };

    cmd_buffer.copyBuffer2(dst_copy_info);

    vk::BufferMemoryBarrier2 const dst_barrier {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = destination.handle(),
        .offset = 0U,
        .size = buffer_size,
    };

    vk::DependencyInfo const dst_dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &dst_barrier,
    };

    cmd_buffer.pipelineBarrier2(dst_dependency_info);

    cmd_buffer.end();

    auto const result = submit_and_wait(*_logical_device, cmd_buffer);
    ASSERT_EQ(result, vk::Result::eSuccess);

    std::array<std::uint32_t, 4> actual { };
    destination.read_into(std::as_writable_bytes(std::span { actual }));
    EXPECT_EQ(actual, expected);
}

} // namespace cb::vulkan