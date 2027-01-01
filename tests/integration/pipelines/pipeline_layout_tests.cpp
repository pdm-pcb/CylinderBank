#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"
#include "fixtures/ValidatedVulkanMemory.hpp"

#include <gtest/gtest.h>
#include <type_traits>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<PipelineLayout>);
static_assert(!std::is_copy_constructible_v<PipelineLayout>);
static_assert(!std::is_constructible_v<PipelineLayout, PipelineLayout &>);
static_assert(!std::is_constructible_v<PipelineLayout, PipelineLayout const &&>);
static_assert(!std::is_copy_assignable_v<PipelineLayout>);
static_assert(!std::is_assignable_v<PipelineLayout &, PipelineLayout &>);
static_assert(!std::is_assignable_v<PipelineLayout &, PipelineLayout const &&>);
static_assert(std::is_nothrow_move_constructible_v<PipelineLayout>);
static_assert(std::is_nothrow_move_assignable_v<PipelineLayout>);
static_assert(std::is_nothrow_destructible_v<PipelineLayout>);

using Layouts = std::span<vk::DescriptorSetLayout const>;
using Ranges  = std::span<vk::PushConstantRange const>;

static_assert(std::is_constructible_v<PipelineLayout, LogicalDevice &, Layouts, Ranges>);
static_assert(std::is_constructible_v<PipelineLayout, LogicalDevice const &, Layouts, Ranges>);

static_assert(!std::is_constructible_v<PipelineLayout, LogicalDevice &&, Layouts, Ranges>);
static_assert(!std::is_constructible_v<PipelineLayout, LogicalDevice const &&, Layouts, Ranges>);

TEST_F(ValidatedVulkanDevice, CreatesEmptyPipelineLayout)
{
    PipelineLayout const layout { *_logical_device, { }, { }};
    EXPECT_TRUE(layout.handle());
}

TEST_F(ValidatedVulkanDevice, MoveConstructsPipelineLayout)
{
    PipelineLayout layout_a { *_logical_device, { }, { } };
    ASSERT_TRUE(layout_a.handle());

    auto const handle_a = layout_a.handle();

    PipelineLayout const layout_b { std::move(layout_a) };
    ASSERT_TRUE(layout_b.handle());

    EXPECT_EQ(layout_b.handle(), handle_a);
    EXPECT_FALSE(layout_a.handle());
}

TEST_F(ValidatedVulkanDevice, MoveAssignsPipelineLayout)
{
    PipelineLayout layout_a { *_logical_device, { }, { } };
    ASSERT_TRUE(layout_a.handle());

    auto const handle_a = layout_a.handle();

    PipelineLayout layout_b { *_logical_device, { }, { } };
    ASSERT_TRUE(layout_b.handle());

    ASSERT_NE(layout_a.handle(), layout_b.handle());
    layout_b.operator=(std::move(layout_a));

    EXPECT_EQ(layout_b.handle(), handle_a);
    EXPECT_FALSE(layout_a.handle());
}

TEST_F(ValidatedVulkanDevice, SelfMoveAssignsPipelineLayout)
{
    PipelineLayout layout { *_logical_device, { }, { } };
    ASSERT_TRUE(layout.handle());

    auto const original_handle = layout.handle();

    layout.operator=(std::move(layout));

    EXPECT_EQ(layout.handle(), original_handle);
}

// Rejects a null handle within a nonempty span
TEST_F(ValidatedVulkanDevice, RejectsNullDescriptorSetLayoutAmongValidLayouts)
{
    auto const valid_layout =
        _logical_device->native().createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo { });

    std::array const layouts { *valid_layout, vk::DescriptorSetLayout { } };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, layouts, { } }),
        std::invalid_argument
    );
}

// Respects the physical device's descriptor set limit
TEST_F(ValidatedVulkanDevice, RejectsTooManyDescriptorSetLayouts)
{
    auto const valid_layout =
        _logical_device->native().createDescriptorSetLayout(vk::DescriptorSetLayoutCreateInfo { });

    auto const limits = _logical_device->physical_device().native().getProperties().limits;
    auto const too_many = static_cast<std::uint64_t>(limits.maxBoundDescriptorSets) + 1U;

    std::vector<vk::DescriptorSetLayout> layouts(too_many, *valid_layout);

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, layouts, { } }),
        std::invalid_argument
    );
}

// Rejects a meaningless range
TEST_F(ValidatedVulkanDevice, RejectsZeroSizedPushConstantRange)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eFragment,
            .offset = 4U,
            .size = 0U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Enforces offset alignment independently of size
TEST_F(ValidatedVulkanDevice, RejectsMisalignedPushConstantOffset)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eFragment,
            .offset = 5U,
            .size = 16U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Enforces size alignment independently of offset
TEST_F(ValidatedVulkanDevice, RejectsMisalignedPushConstantSize)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eFragment,
            .offset = 8U,
            .size = 31U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

TEST_F(ValidatedVulkanDevice, RejectsMisalignedPushRange)
{
    std::array constexpr invalid_ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 2U,
            .size = 16U,
        },
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 0U,
            .size = 14U,
        },
    };

    for(auto const &range : invalid_ranges)
    {
        EXPECT_THROW(
            static_cast<void>(PipelineLayout {
                *_logical_device,
                {},
                std::span { &range, 1U },
            }),
            std::invalid_argument);
    }
}

// Rejects a range starting outside available storage
TEST_F(ValidatedVulkanDevice, RejectsPushConstantOffsetOutsideDeviceLimits)
{
    auto const limits = _logical_device->physical_device().native().getProperties().limits;
    auto const too_big = limits.maxPushConstantsSize;

    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = too_big,
            .size = 8U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Rejects a range starting within storage but extending beyond it
TEST_F(ValidatedVulkanDevice, RejectsPushConstantRangeExceedingDeviceLimits)
{
    auto const limits = _logical_device->physical_device().native().getProperties().limits;
    auto const too_big = limits.maxPushConstantsSize;

    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = too_big - 4U,
            .size = 8U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Requires at least one consuming shader stage
TEST_F(ValidatedVulkanDevice, RejectsEmptyPushConstantStageMask)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = { },
            .offset = 4U,
            .size = 32U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Rejects repeated stages, even when their byte ranges don't overlap
TEST_F(ValidatedVulkanDevice, RejectsDuplicatePushConstantStages)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 0U,
            .size = 16U,
        },
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 32U,
            .size = 8U,
        },
    };

    EXPECT_THROW(
        static_cast<void>(PipelineLayout { *_logical_device, { }, ranges }),
        std::invalid_argument
    );
}

// Ensures we haven't incorrectly prohibited byte-range overlap
TEST_F(ValidatedVulkanDevice, AcceptsOverlappingRangesWithDisjointStages)
{
    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 0U,
            .size = 16U,
        },
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eFragment,
            .offset = 8U,
            .size = 16U,
        },
    };

    auto const layout = PipelineLayout { *_logical_device, { }, ranges };
    EXPECT_TRUE(layout.handle());
}

// Verifies successful creation with meaningful resource bindings
TEST_F(ValidatedVulkanDevice, CreatesPipelineLayoutWithDescriptorSetsAndPushConstants)
{
    vk::DescriptorSetLayoutBinding const binding {
        .binding = 0U,
        .descriptorType = vk::DescriptorType::eUniformBuffer,
        .descriptorCount = 1U,
        .stageFlags = vk::ShaderStageFlagBits::eVertex,
    };

    auto const set_layout =
        _logical_device->native().createDescriptorSetLayout({
            .bindingCount = 1U,
            .pBindings = &binding,
        });

    std::array const layouts { *set_layout };

    std::array const ranges {
        vk::PushConstantRange {
            .stageFlags = vk::ShaderStageFlagBits::eVertex,
            .offset = 0U,
            .size = 32U,
        },
    };

    PipelineLayout const layout { *_logical_device, layouts, ranges };

    EXPECT_TRUE(layout.handle());
}

} // namespace cb::vulkan