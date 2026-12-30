#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <array>
#include <cstdint>
#include <filesystem>
#include <span>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<ShaderModule>);
static_assert(!std::is_copy_constructible_v<ShaderModule>);
static_assert(!std::is_constructible_v<ShaderModule, ShaderModule &>);
static_assert(!std::is_constructible_v<ShaderModule, ShaderModule const &&>);
static_assert(!std::is_copy_assignable_v<ShaderModule>);
static_assert(!std::is_assignable_v<ShaderModule &, ShaderModule &>);
static_assert(!std::is_assignable_v<ShaderModule &, ShaderModule const &&>);
static_assert(std::is_nothrow_move_constructible_v<ShaderModule>);
static_assert(std::is_nothrow_move_assignable_v<ShaderModule>);
static_assert(std::is_nothrow_destructible_v<ShaderModule>);

static_assert(
    std::is_constructible_v<ShaderModule, LogicalDevice &, std::span<std::uint32_t const>>
);
static_assert(
    std::is_constructible_v<ShaderModule, LogicalDevice const &, std::span<std::uint32_t const>>
);

// Reject temporary parent objects.
static_assert(
    !std::is_constructible_v<ShaderModule, LogicalDevice &&, std::span<std::uint32_t const>>
);
static_assert(
    !std::is_constructible_v<ShaderModule, LogicalDevice const &&, std::span<std::uint32_t const>>
);

TEST_F(ValidatedVulkanDevice, CreatesVertexShaderModule)
{
    auto const path = std::filesystem::path { CB_COMPILED_SHADER_DIR } / "01triangle.vert.spv";
    auto const words = load_spirv(path);

    ShaderModule const module {
        *_logical_device,
        words,
    };

    EXPECT_TRUE(module.handle());
}

TEST_F(ValidatedVulkanDevice, CreatesFragmentShaderModule)
{
    auto const path = std::filesystem::path { CB_COMPILED_SHADER_DIR } / "01triangle.frag.spv";
    auto const words = load_spirv(path);

    ShaderModule const module {
        *_logical_device,
        words,
    };

    EXPECT_TRUE(module.handle());
}

TEST_F(ValidatedVulkanDevice, RejectsEmptyShader)
{
    std::span<std::uint32_t const> const words { };
    EXPECT_THROW((ShaderModule { *_logical_device, words }), std::invalid_argument);
}

TEST_F(ValidatedVulkanDevice, RejectsInvalidMagicNumber)
{
    std::array<std::uint32_t, 5> const header {
        0x12345678U, 0x00010600U, 0U, 1U, 0U,
    };

    EXPECT_THROW((ShaderModule { *_logical_device, header }), std::invalid_argument);
}

TEST_F(ValidatedVulkanDevice, MoveConstructsShaderModule)
{
    auto const path = std::filesystem::path { CB_COMPILED_SHADER_DIR } / "01triangle.vert.spv";
    auto const words = load_spirv(path);
    ShaderModule module_a { *_logical_device, words };
    ASSERT_TRUE(module_a.handle());

    auto const handle_a = module_a.handle();

    ShaderModule const module_b { std::move(module_a) };

    EXPECT_EQ(module_b.handle(), handle_a);
    EXPECT_FALSE(module_a.handle());
}

TEST_F(ValidatedVulkanDevice, SelfMoveAssignsShaderModule)
{
    auto const path = std::filesystem::path { CB_COMPILED_SHADER_DIR } / "01triangle.vert.spv";
    auto const words = load_spirv(path);
    ShaderModule module { *_logical_device, words };
    ASSERT_TRUE(module.handle());

    auto const original_handle = module.handle();

    module.operator=(std::move(module));

    EXPECT_EQ(module.handle(), original_handle);
}

TEST_F(ValidatedVulkanDevice, OutlivesSourceCodeStorage)
{
    ShaderModule const module = [&]()
    {
        auto const path = std::filesystem::path { CB_COMPILED_SHADER_DIR } / "01triangle.vert.spv";
        auto const code = load_spirv(path);

        return ShaderModule { *_logical_device, code };
    }();

    EXPECT_TRUE(module.handle());
}

} // namespace cb::vulkan