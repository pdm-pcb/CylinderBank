#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include <gtest/gtest.h>
#include <array>
#include <cstdint>
#include <filesystem>

namespace cb::vulkan
{

TEST(SpirvTests, AcceptsRecognizableHeader)
{
    std::array<std::uint32_t, 5> const header {
        0x07230203U,
        0x00010600U,
        0U,
        1U,
        0U,
    };

    EXPECT_NO_THROW(validate_spirv_header(header));
}

TEST(SpirvTests, RejectsEmptyHeader)
{
    std::array<std::uint32_t, 5> const header { };
    EXPECT_THROW(validate_spirv_header(header), std::invalid_argument);
}

TEST(SpirvTests, RejectsInvalidMagicNumber)
{
    std::array<std::uint32_t, 5> const header {
        0x12345678U,
        0x00010600U,
        0U,
        1U,
        0U,
    };

    EXPECT_THROW(validate_spirv_header(header), std::invalid_argument);
}

TEST(SpirvTests, RejectsTruncatedHeader)
{
    std::array<std::uint32_t, 4> const header {
        0x07230203U,
        0x00010600U,
        0U,
        1U,
    };

    EXPECT_THROW(validate_spirv_header(header), std::invalid_argument);
}

TEST(SpirvTests, RejectsMissingFile)
{
    std::filesystem::path const path { "fakedir/fakefile.spv" };
    EXPECT_THROW(static_cast<void>(load_spirv(path)), std::runtime_error);
}

TEST(SpirvTests, RejectsEmptyFile)
{
    auto const path = std::filesystem::path { CB_SPIRV_FIXTURE_DIR } / "empty.spv";
    EXPECT_THROW(static_cast<void>(load_spirv(path)), std::invalid_argument);
}

TEST(SpirvTests, RejectsUnalignedFileSize)
{
    auto const path = std::filesystem::path { CB_SPIRV_FIXTURE_DIR } / "unaligned.spv";
    EXPECT_THROW(static_cast<void>(load_spirv(path)), std::invalid_argument);
}

TEST(SpirvTests, RejectsFileWithInvalidMagicNumber)
{
    auto const path = std::filesystem::path { CB_SPIRV_FIXTURE_DIR } / "bad_magic_number.spv";
    EXPECT_THROW(static_cast<void>(load_spirv(path)), std::invalid_argument);
}

} // namespace cb::vulkan