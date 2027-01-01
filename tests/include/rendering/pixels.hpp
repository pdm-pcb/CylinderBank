#ifndef CB_TEST_PIXELS_HPP
#define CB_TEST_PIXELS_HPP

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <ios>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

namespace cb::vulkan::test
{

using Rgba8 = std::array<std::uint8_t, 4>;

inline constexpr Rgba8 black   {   0U,   0U,   0U, 255U };
inline constexpr Rgba8 red     { 255U,   0U,   0U, 255U };
inline constexpr Rgba8 green   {   0U, 255U,   0U, 255U };
inline constexpr Rgba8 blue    {   0U,   0U, 255U, 255U };
inline constexpr Rgba8 white   { 255U, 255U, 255U, 255U };
inline constexpr Rgba8 magenta { 255U,   0U, 255U, 255U };

static_assert(sizeof(Rgba8) == 4U);
static_assert(std::is_trivially_copyable_v<Rgba8>);

inline void write_bmp(std::filesystem::path const &path,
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

// Tolerance is in RGB code values. Alpha always compares exactly.
inline void expect_pixel(std::span<Rgba8 const> const pixels,
                         std::uint32_t const width,
                         std::uint32_t const height,
                         std::size_t const x,
                         std::size_t const y,
                         Rgba8 const &expected,
                         int const tolerance = 0)
{
    ASSERT_GT(width, 0U);
    ASSERT_GT(height, 0U);
    ASSERT_EQ(pixels.size() % width, 0U);
    ASSERT_EQ(pixels.size() / width, height);
    ASSERT_LT(x, width);
    ASSERT_LT(y, height);
    ASSERT_GE(tolerance, 0);

    auto const &actual = pixels[y * width + x];

    bool matches = actual[3U] == expected[3U];

    for(std::size_t i = 0U; i < 3U; ++i)
    {
        auto const difference =
            std::abs(static_cast<int>(actual[i]) - static_cast<int>(expected[i]));

        matches &= difference <= tolerance;
    }

    EXPECT_TRUE(matches) << "Pixel (" << x << ", " << y << ")"
                         << "\nExpected: " << ::testing::PrintToString(expected)
                         << "\nActual:   " << ::testing::PrintToString(actual)
                         << "\nRGB tolerance: " << tolerance;

    if(!matches && width <= 4096U && height <= 4096U)
    {
        auto const *info = ::testing::UnitTest::GetInstance()->current_test_info();
        auto name = std::string { info->test_suite_name() } + "_" + info->name();

        // Parameterized GoogleTest names contain '/', which is a path separator.
        std::replace(name.begin(), name.end(), '/', '_');
        write_bmp(name + "_failure.bmp", width, height, pixels);
    }
}

} // namespace cb::vulkan::test

#endif // CB_TEST_PIXELS_HPP
