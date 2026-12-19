#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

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

static_assert(std::is_constructible_v<PipelineLayout, LogicalDevice &>);
static_assert(std::is_constructible_v<PipelineLayout, LogicalDevice const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<PipelineLayout, LogicalDevice &&>);
static_assert(!std::is_constructible_v<PipelineLayout, LogicalDevice const &&>);

TEST_F(ValidatedVulkanDevice, CreatesEmptyPipelineLayout)
{
    PipelineLayout const layout { *_logical_device };
    EXPECT_TRUE(layout.handle());
}

TEST_F(ValidatedVulkanDevice, MoveConstructsPipelineLayout)
{
    PipelineLayout layout_a { *_logical_device };
    ASSERT_TRUE(layout_a.handle());

    auto const handle_a = layout_a.handle();

    PipelineLayout const layout_b { std::move(layout_a) };
    ASSERT_TRUE(layout_b.handle());

    EXPECT_EQ(layout_b.handle(), handle_a);
    EXPECT_FALSE(layout_a.handle());
}

TEST_F(ValidatedVulkanDevice, MoveAssignsPipelineLayout)
{
    PipelineLayout layout_a { *_logical_device };
    ASSERT_TRUE(layout_a.handle());

    auto const handle_a = layout_a.handle();

    PipelineLayout layout_b { *_logical_device };
    ASSERT_TRUE(layout_b.handle());

    ASSERT_NE(layout_a.handle(), layout_b.handle());
    layout_b.operator=(std::move(layout_a));

    EXPECT_EQ(layout_b.handle(), handle_a);
    EXPECT_FALSE(layout_a.handle());
}

TEST_F(ValidatedVulkanDevice, SelfMoveAssignsPipelineLayout)
{
    PipelineLayout layout { *_logical_device };
    ASSERT_TRUE(layout.handle());

    auto const original_handle = layout.handle();

    layout.operator=(std::move(layout));

    EXPECT_EQ(layout.handle(), original_handle);
}

} // namespace cb::vulkan