#include "CylinderBank/vulkan/devices/physical_device_queues.hpp"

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

TEST(DeviceQueueTests, PrefersCombinedQueueFamily)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::True,
        vk::True,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->graphics_index, 2U);
    EXPECT_EQ(result->present_index, 2U);
}

TEST(DeviceQueueTests, SelectsSeparateQueueFamilies)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::True,
        vk::True,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->graphics_index, 0U);
    EXPECT_EQ(result->present_index, 1U);
}

TEST(DeviceQueueTests, RejectsMissingGraphicsQueue)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eVideoDecodeKHR,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eCompute,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::True,
        vk::True,
        vk::True,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    EXPECT_FALSE(result.has_value());
}

TEST(DeviceQueueTests, RejectsMissingPresentationQueue)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::False,
        vk::False,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    EXPECT_FALSE(result.has_value());
}

TEST(DeviceQueueTests, RejectsMismatchedQueueSupportCount)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::False,
        vk::False,
    };

    EXPECT_THROW(
        static_cast<void>(select_presentation_queue_families(families, presentation_support)),
        std::invalid_argument
    );
}

TEST(DeviceQueueTests, RejectsPresentationFamilyWithZeroQueues)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 0U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::False,
        vk::True,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    EXPECT_FALSE(result.has_value());
}

TEST(DeviceQueueTests, PrefersFirstEquivalentCombinedFamily)
{
    std::vector<vk::QueueFamilyProperties> const families {
        {
            .queueFlags = vk::QueueFlagBits::eTransfer,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
        {
            .queueFlags = vk::QueueFlagBits::eGraphics,
            .queueCount = 1U,
        },
    };

    std::array<vk::Bool32, 3U> const presentation_support {
        vk::False,
        vk::True,
        vk::True,
    };

    auto const result =
        select_presentation_queue_families(families, presentation_support);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->graphics_index, 1U);
    EXPECT_EQ(result->present_index, 1U);
}

TEST(DeviceQueueTests, ReturnsGraphicsFamilyForHeadlessDevice)
{
    auto const result = unique_queue_families(123U, std::nullopt);
    ASSERT_EQ(result.size(), 1U);
    EXPECT_EQ(result.front(), 123U);
}

TEST(DeviceQueueTests, DeduplicatesCombinedQueueFamily)
{
    auto const result = unique_queue_families(123U, 123U);
    ASSERT_EQ(result.size(), 1U);
    EXPECT_EQ(result.front(), 123U);
}

TEST(DeviceQueueTests, IncludesSeparateQueueFamilies)
{
    auto const result = unique_queue_families(123U, 456U);
    ASSERT_EQ(result.size(), 2U);
    EXPECT_EQ(result.front(), 123U);
    EXPECT_EQ(result.back(), 456U);
}

TEST(DeviceQueueTests, IncludesPresentationFamilyWithIndexZero)
{
    auto const result = unique_queue_families(123U, 0U);
    ASSERT_EQ(result.size(), 2U);
    EXPECT_EQ(result.front(), 123U);
    EXPECT_EQ(result.back(), 0U);
}

} // namespace cb::vulkan