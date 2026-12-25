#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include <cstdint>
#include <filesystem>
#include <gtest/gtest.h>

namespace cb::vulkan
{

TEST(CompiledSpirvTests, LoadsVertexShader)
{
    auto const path = std::filesystem::path { CB_TRIANGLE_SHADER_DIR } / "01triangle.vert.spv";
    auto const words = load_spirv(path);

    ASSERT_GE(words.size(), 5U);
    EXPECT_EQ(words.front(), 0x07230203U);
    EXPECT_EQ(words.size() * sizeof(std::uint32_t), std::filesystem::file_size(path));
}

TEST(CompiledSpirvTests, LoadsFragmentShader)
{
    auto const path = std::filesystem::path { CB_TRIANGLE_SHADER_DIR } / "01triangle.frag.spv";
    auto const words = load_spirv(path);

    ASSERT_GE(words.size(), 5U);
    EXPECT_EQ(words.front(), 0x07230203U);
    EXPECT_EQ(words.size() * sizeof(std::uint32_t), std::filesystem::file_size(path));
}

} // namespace cb::vulkan