#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/ImageView.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"
#include "make_triangle_pipeline.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"

#include <cstdint>
#include <span>
#include <type_traits>
#include <array>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <vector>
#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

namespace
{

using Rgba8 = std::array<std::uint8_t, 4>;

Rgba8 constexpr black   {   0U,   0U,   0U, 255U };
Rgba8 constexpr red     { 255U,   0U,   0U, 255U };
Rgba8 constexpr green   {   0U, 255U,   0U, 255U };
Rgba8 constexpr magenta { 255U,   0U, 255U, 255U };

static_assert(sizeof(Rgba8) == 4U);
static_assert(std::is_trivially_copyable_v<Rgba8>);

void record_rgba8_readback_barriers(vk::CommandBuffer const cmd,
                                    Image const &image,
                                    Buffer const &readback,
                                    ImageAccessScope const &source)
{
    auto const full_range = full_subresource_range(image.description(),
                                                vk::ImageAspectFlagBits::eColor);

    auto const pre_readback = make_image_barrier(
        image.handle(),
        full_range,
        source,
        {
            .layout   = vk::ImageLayout::eTransferSrcOptimal,
            .stages   = vk::PipelineStageFlagBits2::eCopy,
            .access = vk::AccessFlagBits2::eTransferRead,
        }
    );

    record_image_barrier(cmd, pre_readback);

    vk::ImageSubresourceLayers const subresource = {
        .aspectMask = vk::ImageAspectFlagBits::eColor,
        .mipLevel = 0U,
        .baseArrayLayer = 0U,
        .layerCount = 1U,
    };

    vk::Extent3D const extent = {
        .width = image.description().extent.width,
        .height = image.description().extent.height,
        .depth = 1U,
    };

    vk::BufferImageCopy2 const copy_region {
        .bufferOffset = 0U,
        .bufferRowLength = 0U,
        .bufferImageHeight = 0U,
        .imageSubresource = subresource,
        .imageOffset = { .x = 0, .y = 0, .z = 0 },
        .imageExtent = extent,
    };

    vk::CopyImageToBufferInfo2 const copy_info {
        .srcImage= image.handle(),
        .srcImageLayout = vk::ImageLayout::eTransferSrcOptimal,
        .dstBuffer = readback.handle(),
        .regionCount = 1U,
        .pRegions = &copy_region,
    };

    cmd.copyImageToBuffer2(copy_info);

    vk::BufferMemoryBarrier2 const pre_host_read {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eHost,
        .dstAccessMask = vk::AccessFlagBits2::eHostRead,

        .srcQueueFamilyIndex=  vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex=  vk::QueueFamilyIgnored,

        .buffer = readback.handle(),
        .offset = 0U,
        .size = readback.size(),
    };

    vk::DependencyInfo const dependency_info {
        .bufferMemoryBarrierCount = 1U,
        .pBufferMemoryBarriers = &pre_host_read,
    };

    cmd.pipelineBarrier2(dependency_info);
}

}

void write_bmp(std::filesystem::path const &path,
               std::uint32_t const width,
               std::uint32_t const height,
               std::span<Rgba8 const> const pixels)
{
    // Deliberately limit this test utility to small images.
    // This also keeps the size calculations within uint32_t.
    if (width == 0U || height == 0U ||
        width > 4096U || height > 4096U ||
        pixels.size() != static_cast<std::size_t>(width) * height)
    {
        throw std::invalid_argument { "Invalid BMP image dimensions." };
    }

    std::uint32_t constexpr header_size = 54U;

    auto const row_bytes = width * 3U;
    auto const row_stride = (row_bytes + 3U) & ~3U;
    auto const pixel_bytes = row_stride * height;
    auto const file_size = header_size + pixel_bytes;

    std::array<std::uint8_t, header_size> header { };

    auto const put_u16 =
        [&](std::size_t const offset, std::uint16_t const value)
        {
            header[offset] =
                static_cast<std::uint8_t>(value & 0xFFU);

            header[offset + 1U] =
                static_cast<std::uint8_t>((value >> 8U) & 0xFFU);
        };

    auto const put_u32 =
        [&](std::size_t const offset, std::uint32_t const value)
        {
            for (std::size_t i = 0U; i < 4U; ++i)
            {
                header[offset + i] =
                    static_cast<std::uint8_t>(
                        (value >> (8U * i)) & 0xFFU
                    );
            }
        };

    // Bitmap file header
    put_u16(0U, 0x4D42U);  // BM signature
    put_u32(2U, file_size);
    put_u32(10U, header_size);  // Pixel data offset

    // Bitmap info header
    put_u32(14U, 40U);  // DIB header size
    put_u32(18U, width);
    put_u32(22U, height);
    put_u16(26U, 1U);   // Planes
    put_u16(28U, 24U);  // Bits per pixel
    put_u32(34U, pixel_bytes);

    std::ofstream file { path, std::ios::binary };

    if (!file)
    {
        throw std::runtime_error { "Failed to open BMP file." };
    }

    file.write(reinterpret_cast<char const *>(header.data()),
               static_cast<std::streamsize>(header.size()));

    std::vector<std::uint8_t> row(row_stride, 0U);

    // Positive BMP height means bottom-up pixel storage.
    for (auto y = height; y != 0U; --y)
    {
        auto const source_y = y - 1U;

        for (std::uint32_t x = 0U; x < width; ++x)
        {
            auto const &pixel =
                pixels[static_cast<std::size_t>(source_y) * width + x];

            auto const destination = static_cast<std::size_t>(x) * 3U;

            row[destination]      = pixel[2U]; // B
            row[destination + 1U] = pixel[1U]; // G
            row[destination + 2U] = pixel[0U]; // R
        }

        file.write(reinterpret_cast<char const *>(row.data()),
                   static_cast<std::streamsize>(row.size()));
    }

    file.close();

    if (!file)
    {
        throw std::runtime_error { "Failed to write BMP file." };
    }
}

TEST_F(ValidatedVulkanMemory, ClearsColorAttachment)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    std::array<Rgba8, width * height> actual { };

    Image const image {
        *_allocator,
        {
            .extent = { .width = width, .height = height },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { actual }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        }
    };

    auto const range = full_subresource_range(image.description(),
                                           vk::ImageAspectFlagBits::eColor);

    ImageView const view { *_logical_device, image, range };

    record_and_wait(
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_render = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_render);

            vk::RenderingAttachmentInfo const color_attachment_info {
                .imageView = view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 0.0f, 1.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering_info {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = image.description().extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment_info,
            };

            cmd.beginRendering(rendering_info);

            cmd.endRendering();

            record_rgba8_readback_barriers(
                cmd,
                image,
                readback,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );
        }
    );

    readback.read_into(std::as_writable_bytes(std::span { actual }));

    for(auto i = 0U; i < actual.size(); ++i)
    {
        ASSERT_EQ(actual[i], green) << "Pixel index: " << i;
    }
}

TEST_F(ValidatedVulkanMemory, ClearsAssymetricPartialRenderArea)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    std::array<Rgba8, width * height> actual { };

    Image const image {
        *_allocator,
        {
            .extent = { .width = width, .height = height },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferDst
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { actual }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        }
    };

    auto const range = full_subresource_range(image.description(),
                                           vk::ImageAspectFlagBits::eColor);

    ImageView const view { *_logical_device, image, range };

    record_and_wait(
        [&](vk::CommandBuffer const cmd)
        {
            auto const pre_clear = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                }
            );

            record_image_barrier(cmd, pre_clear);

            vk::ClearColorValue constexpr clear_color {
                std::array<float, 4U> { { 0.0f, 0.0f, 0.0f, 1.0f } }
            };

            cmd.clearColorImage(
                image.handle(),
                vk::ImageLayout::eTransferDstOptimal,
                clear_color,
                range
            );

            auto const pre_render = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eTransferDstOptimal,
                    .stages = vk::PipelineStageFlagBits2::eClear,
                    .access = vk::AccessFlagBits2::eTransferWrite,
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_render);

            vk::RenderingAttachmentInfo const color_attachment_info {
                .imageView = view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 1.0f, 0.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering_info {
                .renderArea = {
                    .offset = { .x = 8, .y = 20 },
                    .extent = { .width = 40, .height = 16 },
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment_info,
            };

            cmd.beginRendering(rendering_info);

            cmd.endRendering();

            record_rgba8_readback_barriers(
                cmd,
                image,
                readback,
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );
        }
    );

    readback.read_into(std::as_writable_bytes(std::span { actual }));

    for(auto y = 0U; y < height; ++y)
    {
        for(auto x = 0U; x < width; ++x)
        {
            auto const pixel = actual[y * width + x];

            if((x >= 8U && x <= 47U) && (y >= 20U && y <= 35U))
            {
                ASSERT_EQ(pixel, red) << "Pixel (" << x << ", " << y << ")";
            }
            else
            {
                ASSERT_EQ(pixel, black) << "Pixel (" << x << ", " << y << ")";
            }
        }
    }
}

TEST_F(ValidatedVulkanMemory, DrawsTriangle)
{
    std::uint32_t constexpr width = 64U;
    std::uint32_t constexpr height = 64U;

    std::array<Rgba8, width * height> actual { };

    Image const image {
        *_allocator,
        {
            .extent = { .width = width, .height = height },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    Buffer const readback {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { actual }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        }
    };

    auto const range = full_subresource_range(image.description(),
                                           vk::ImageAspectFlagBits::eColor);

    ImageView const view { *_logical_device, image, range };

    PipelineLayout const pipeline_layout { *_logical_device };
    auto const pipeline = make_triangle_pipeline(*_logical_device,
                                                 pipeline_layout,
                                                 vk::Format::eR8G8B8A8Unorm);

    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        auto const pre_render = make_image_barrier(
            image.handle(),
            range,
            {
                .layout = vk::ImageLayout::eUndefined,
                .stages = { },
                .access = { },
            },
            {
                .layout = vk::ImageLayout::eColorAttachmentOptimal,
                .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                .access = vk::AccessFlagBits2::eColorAttachmentWrite,
            }
        );

        record_image_barrier(cmd, pre_render);

        vk::RenderingAttachmentInfo const color_attachment {
            .imageView = view.handle(),
            .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
            .loadOp = vk::AttachmentLoadOp::eClear,
            .storeOp = vk::AttachmentStoreOp::eStore,
            .clearValue = vk::ClearValue {
                vk::ClearColorValue { std::array<float, 4> { 0.0f, 0.0f, 0.0f, 1.0f } },
            },
        };

        vk::RenderingInfo const rendering {
            .renderArea = {
                .offset = { .x = 0, .y = 0 },
                .extent = image.description().extent,
            },
            .layerCount = 1U,
            .colorAttachmentCount = 1U,
            .pColorAttachments = &color_attachment,
        };

        vk::Viewport const viewport {
            .x = 0.0f,
            .y = 0.0f,
            .width = static_cast<float>(image.description().extent.width),
            .height = static_cast<float>(image.description().extent.height),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };

        vk::Rect2D const scissor {
            .offset = { .x = 0, .y = 0 },
            .extent = image.description().extent,
        };

        cmd.beginRendering(rendering);
        cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());
        cmd.setViewport(0U, viewport);
        cmd.setScissor(0U, scissor);
        cmd.draw(3U,1U,0U,0U);
        cmd.endRendering();

        record_rgba8_readback_barriers(
            cmd,
            image,
            readback,
            {
                .layout = vk::ImageLayout::eColorAttachmentOptimal,
                .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                .access = vk::AccessFlagBits2::eColorAttachmentWrite,
            }
        );
    });

    readback.read_into(std::as_writable_bytes(std::span { actual }));

    auto const pixel_at =
        [&actual](std::size_t const x, std::size_t const y) -> Rgba8 const &
        {
            return actual.at(y * width + x);
        };

    // Pixels interior to the triangle
    EXPECT_EQ(pixel_at(32U, 32U), magenta);
    EXPECT_EQ(pixel_at(24U, 20U), magenta);
    EXPECT_EQ(pixel_at(40U, 20U), magenta);
    EXPECT_EQ(pixel_at(32U, 43U), magenta);

    // Pixels from the cleared background
    EXPECT_EQ(pixel_at(0U,   0U), black);
    EXPECT_EQ(pixel_at(63U,  0U), black);
    EXPECT_EQ(pixel_at(0U,  63U), black);
    EXPECT_EQ(pixel_at(63U, 63U), black);

    // Cleared background pixels nearer the triangle
    EXPECT_EQ(pixel_at(20U, 40U), black);
    EXPECT_EQ(pixel_at(24U, 43U), black);
    EXPECT_EQ(pixel_at(32U, 52U), black);

    // Run through and check that nothing else snuck in there, counting pixels for later
    uint32_t magenta_pixels = 0U;

    for(auto y = 0U; y < height; ++y)
    {
        for (std::size_t x = 0U; x < width; ++x)
        {
            auto const pixel = pixel_at(x, y);
            ASSERT_TRUE(pixel == black || pixel == magenta)
                << "Unexpected color at pixel at ( " << x << ", " << y << ")";

            if(pixel == magenta)
            {
                magenta_pixels += 1U;
            }
        }
    }

    // Given a 64x64 image, and a 32px base and width, the "ideal" number of pixels of the
    // triangle are 0.5*(32*32)=512. Then 512/4096 total pixels is 12.5% magenta. But every
    // device will vary, so the below test allows for 11.5% to 13.5% magenta.
    auto const pixel_ratio =
        static_cast<float>(magenta_pixels) / static_cast<float>(actual.size());
    EXPECT_NEAR(pixel_ratio, 0.125f, 0.01f);

    write_bmp("triangle.bmp", width, height, actual);
}

TEST_F(ValidatedVulkanMemory, ReusesPipelineAcrossRenderTargets)
{
    // First image byte array, image, and readback buffer
    std::uint32_t constexpr width_a = 64U;
    std::uint32_t constexpr height_a = 64U;

    std::array<Rgba8, width_a * height_a> actual_a { };

    Image const image_a {
        *_allocator,
        {
            .extent = { .width = width_a, .height = height_a },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const range_a = full_subresource_range(image_a.description(),
                                             vk::ImageAspectFlagBits::eColor);
    ImageView const view_a { *_logical_device, image_a, range_a };

    Buffer const readback_a {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { actual_a }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        }
    };

    // Second image byte array, image, and readback buffer
    std::uint32_t constexpr width_b = 128U;
    std::uint32_t constexpr height_b = 64U;

    std::array<Rgba8, width_b * height_b> actual_b { };

    Image const image_b {
        *_allocator,
        {
            .extent = { .width = width_b, .height = height_b },
            .format = vk::Format::eR8G8B8A8Unorm,
            .usage = vk::ImageUsageFlagBits::eColorAttachment
                     | vk::ImageUsageFlagBits::eTransferSrc,
        },
    };

    auto const range_b = full_subresource_range(image_b.description(),
                                             vk::ImageAspectFlagBits::eColor);
    ImageView const view_b { *_logical_device, image_b, range_b };

    Buffer const readback_b {
        *_allocator,
        {
            .size = std::as_writable_bytes(std::span { actual_b }).size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst,
            .access = MemoryAccess::Readback,
        }
    };

    // Pipeline
    PipelineLayout const pipeline_layout { *_logical_device };
    auto const pipeline = make_triangle_pipeline(*_logical_device,
                                                 pipeline_layout,
                                                 vk::Format::eR8G8B8A8Unorm);

    // Lambda for recording the draw call while sharing the pipeline
    auto const record_triangle_into_target =
        [&pipeline](vk::CommandBuffer const cmd,
                    Image const &image,
                    vk::ImageSubresourceRange const &range,
                    ImageView const &view)
        {
            auto const pre_render = make_image_barrier(
                image.handle(),
                range,
                {
                    .layout = vk::ImageLayout::eUndefined,
                    .stages = { },
                    .access = { },
                },
                {
                    .layout = vk::ImageLayout::eColorAttachmentOptimal,
                    .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                    .access = vk::AccessFlagBits2::eColorAttachmentWrite,
                }
            );

            record_image_barrier(cmd, pre_render);

            vk::RenderingAttachmentInfo const color_attachment {
                .imageView = view.handle(),
                .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
                .loadOp = vk::AttachmentLoadOp::eClear,
                .storeOp = vk::AttachmentStoreOp::eStore,
                .clearValue = vk::ClearValue {
                    vk::ClearColorValue { std::array<float, 4> { 0.0f, 0.0f, 0.0f, 1.0f } },
                },
            };

            vk::RenderingInfo const rendering {
                .renderArea = {
                    .offset = { .x = 0, .y = 0 },
                    .extent = image.description().extent,
                },
                .layerCount = 1U,
                .colorAttachmentCount = 1U,
                .pColorAttachments = &color_attachment,
            };

            vk::Viewport const viewport {
                .x = 0.0f,
                .y = 0.0f,
                .width = static_cast<float>(image.description().extent.width),
                .height = static_cast<float>(image.description().extent.height),
                .minDepth = 0.0f,
                .maxDepth = 1.0f,
            };

            vk::Rect2D const scissor {
                .offset = { .x = 0, .y = 0 },
                .extent = image.description().extent,
            };

            cmd.beginRendering(rendering);
            cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());
            cmd.setViewport(0U, viewport);
            cmd.setScissor(0U, scissor);
            cmd.draw(3U,1U,0U,0U);
            cmd.endRendering();
        };

    // Preparing a lambda to capture everything as in DrawsTriangle, but we're
    // only concerned about the ratio of pixel colors this time
    auto const test_pixels = [](std::span<Rgba8 const> const actual,
                                std::size_t const width,
                                std::size_t const height)
    {
        std::uint32_t magenta_pixels = 0U;

        for(auto y = 0U; y < height; ++y)
        {
            for (std::size_t x = 0U; x < width; ++x)
            {
                auto const pixel = actual[y * width + x];
                ASSERT_TRUE(pixel == black || pixel == magenta)
                    << "Unexpected color in target a at pixel at ( " << x << ", " << y << ")";

                if(pixel == magenta)
                {
                    magenta_pixels += 1U;
                }
            }
        }

        auto const pixel_ratio =
            static_cast<float>(magenta_pixels) / static_cast<float>(actual.size());
        EXPECT_NEAR(pixel_ratio, 0.125f, 0.01f);
    };

    // First draw call and readback
    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        record_triangle_into_target(cmd, image_a, range_a, view_a);

        record_rgba8_readback_barriers(
            cmd,
            image_a,
            readback_a,
            {
                .layout = vk::ImageLayout::eColorAttachmentOptimal,
                .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                .access = vk::AccessFlagBits2::eColorAttachmentWrite,
            }
        );
    });
    readback_a.read_into(std::as_writable_bytes(std::span { actual_a }));
    test_pixels(actual_a, width_a, height_a);

    // Second draw call and readback
    record_and_wait([&](vk::CommandBuffer const cmd)
    {
        record_triangle_into_target(cmd, image_b, range_b, view_b);

        record_rgba8_readback_barriers(
            cmd,
            image_b,
            readback_b,
            {
                .layout = vk::ImageLayout::eColorAttachmentOptimal,
                .stages = vk::PipelineStageFlagBits2::eColorAttachmentOutput,
                .access = vk::AccessFlagBits2::eColorAttachmentWrite,
            }
        );
    });
    readback_b.read_into(std::as_writable_bytes(std::span { actual_b }));
    test_pixels(actual_b, width_b, height_b);
}

} // namespace cb::vulkan