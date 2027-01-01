#ifndef CB_RECORD_RGBA8_READBACK_HPP
#define CB_RECORD_RGBA8_READBACK_HPP

#include "CylinderBank/vulkan/images/Image.hpp"
#include "CylinderBank/vulkan/images/image_barriers.hpp"
#include "CylinderBank/vulkan/images/image_subresource.hpp"
#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <vector>

#include <vulkan/vulkan.hpp>

using Rgba8 = std::array<std::uint8_t, 4>;

Rgba8 constexpr black      {   0U,   0U,   0U, 255U };
Rgba8 constexpr red        { 255U,   0U,   0U, 255U };
Rgba8 constexpr green      {   0U, 255U,   0U, 255U };
Rgba8 constexpr blue       {   0U,   0U, 255U, 255U };
Rgba8 constexpr magenta    { 255U,   0U, 255U, 255U };
Rgba8 constexpr terracotta { 128U,  43U,  26U, 255U };
Rgba8 constexpr teal       {  26U, 102U, 128U, 255U };

static_assert(sizeof(Rgba8) == 4U);
static_assert(std::is_trivially_copyable_v<Rgba8>);

namespace cb::vulkan
{
static void record_image_readback_barriers(vk::CommandBuffer const cmd,
                                           Image const &image,
                                           Buffer const &readback,
                                           vk::ImageAspectFlagBits aspect,
                                           ImageAccessScope const &source)
{
    auto const full_range = full_subresource_range(image.description(), aspect);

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
        .aspectMask = aspect,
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

static void write_bmp(std::filesystem::path const &path,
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

} // namespace cb::vulkan

#endif // CB_RECORD_RGBA8_READBACK_HPP