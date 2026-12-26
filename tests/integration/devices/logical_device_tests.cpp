#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <chrono>
#include <type_traits>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<LogicalDevice>);
static_assert(!std::is_copy_constructible_v<LogicalDevice>);
static_assert(!std::is_constructible_v<LogicalDevice, LogicalDevice &>);
static_assert(!std::is_constructible_v<LogicalDevice, LogicalDevice const &&>);
static_assert(!std::is_copy_assignable_v<LogicalDevice>);
static_assert(!std::is_assignable_v<LogicalDevice &, LogicalDevice &>);
static_assert(!std::is_assignable_v<LogicalDevice &, LogicalDevice const &&>);
static_assert(!std::is_move_constructible_v<LogicalDevice>);
static_assert(!std::is_move_assignable_v<LogicalDevice>);
static_assert(std::is_nothrow_destructible_v<LogicalDevice>);

static_assert(std::is_constructible_v<LogicalDevice, PhysicalDevice &>);
static_assert(std::is_constructible_v<LogicalDevice, PhysicalDevice const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<LogicalDevice, PhysicalDevice &&>);
static_assert(!std::is_constructible_v<LogicalDevice, PhysicalDevice const &&>);

TEST_F(ValidatedVulkanDevice, CreatesLogicalDevice)
{
    EXPECT_TRUE(static_cast<bool>(*_logical_device->native()));
}

TEST_F(ValidatedVulkanDevice, RetrievesGraphicsQueue)
{
    EXPECT_TRUE(static_cast<bool>(*_logical_device->graphics_queue()));
}

TEST_F(ValidatedVulkanDevice, PreservesGraphicsQueueFamilyIndex)
{
    EXPECT_EQ(_logical_device->graphics_queue_family_index(),
              _physical_device->plan().graphics_queue_family_index);
}

TEST_F(ValidatedVulkanDevice, RetrievesExpectedGraphicsQueue)
{
    auto const expected_queue =
        _logical_device->native().getQueue(
            _physical_device->plan().graphics_queue_family_index,
            0U
        );

    EXPECT_EQ(*_logical_device->graphics_queue(), *expected_queue);
}

TEST_F(ValidatedVulkanDevice, LogicalApiVersionMatchesPhysicalApiVersion)
{
    EXPECT_EQ(_logical_device->api_version(),
              _physical_device->plan().api_version);
}

TEST_F(ValidatedVulkanDevice, SubmitsEmptyBatch)
{
    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { },
    };

    ASSERT_EQ(fence.getStatus(), vk::Result::eNotReady);

    auto result = device.waitForFences(
        *fence,
        vk::True,
        0U
    );

    EXPECT_EQ(result, vk::Result::eTimeout);

    vk::SubmitInfo2 const submit_info { };

    queue.submit2(submit_info, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<uint64_t>(std::chrono::nanoseconds{ 5s }.count());

    result = device.waitForFences(*fence,
                                  vk::True,
                                   timeout);

    if (result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanInstance, SupportsMultipleLogicalDevices)
{
    PhysicalDevice const physical_device(*_instance);

    LogicalDevice const device_a(physical_device);
    LogicalDevice const device_b(physical_device);

    ASSERT_TRUE(static_cast<bool>(*device_a.native()));
    ASSERT_TRUE(static_cast<bool>(*device_b.native()));
    EXPECT_NE(*device_a.native(), *device_b.native());
}

TEST_F(ValidatedVulkanInstance, RealDevicePlanCreatesLogicalDevice)
{
    PhysicalDeviceRequests requests;
    requests.features.optional = {
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
    };

    PhysicalDevice const physical_device { *_instance, requests };
    ASSERT_TRUE(static_cast<bool>(*physical_device.native()));

    LogicalDevice const logical_device(physical_device);
    EXPECT_TRUE(static_cast<bool>(*logical_device.native()));
}

TEST_F(ValidatedVulkanDevice, PreservesPhysicalDeviceParent)
{
    EXPECT_EQ(&_logical_device->physical_device(), _physical_device.get());
}

TEST_F(ValidatedVulkanDevice, HasNoPresentationQueue)
{
    EXPECT_FALSE(_logical_device->present_queue().has_value());
    EXPECT_FALSE(_logical_device->present_queue_family_index().has_value());
}

} // namespace cb::vulkan
