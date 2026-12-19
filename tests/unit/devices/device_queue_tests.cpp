#include "CylinderBank/vulkan/devices/device_queues.hpp"

#include <gtest/gtest.h>
#include <vector>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(noexcept(select_graphics_queue_family({ })));

TEST(DeviceQueueTests, RejectsEmptyQueueFamilies)
{
    auto const result = select_graphics_queue_family({});

    EXPECT_FALSE(result.has_value());
}

TEST(DeviceQueueTests, SelectsGraphicsQueueFamily)
{
    std::vector<vk::QueueFamilyProperties> const families = {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    auto const result = select_graphics_queue_family(families);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 0U);
}

TEST(DeviceQueueTests, ReturnsCorrectFamilyIndex)
{
    std::vector<vk::QueueFamilyProperties> const families = {
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics
                            | vk::QueueFlagBits::eCompute,
            .queueCount = 2U,
        },
    };

    auto const result = select_graphics_queue_family(families);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, 2U);
}

TEST(DeviceQueueTests, RejectsFamilyWithoutGraphicsQueue)
{
    std::vector<vk::QueueFamilyProperties> const families = {
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U,
        },
    };

    auto const result = select_graphics_queue_family(families);

    EXPECT_FALSE(result.has_value());
}

TEST(DeviceQueueTests, RejectsFamilyWithGraphicsButZeroQueues)
{
    std::vector<vk::QueueFamilyProperties> const families = {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 0U,
        },
    };

    auto const result = select_graphics_queue_family(families);

    EXPECT_FALSE(result.has_value());
}

} // namespace cb::vulkan