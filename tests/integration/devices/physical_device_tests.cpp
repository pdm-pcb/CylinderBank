#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/devices/physical_device_eval.hpp"
#include "fixtures/ValidatedVulkanInstance.hpp"
#include "mock_physical_device.hpp"

#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

#include <gmock/gmock.h>
#include <gtest/gtest.h>
#include <stdexcept>
#include <type_traits>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{

static_assert(!std::is_default_constructible_v<PhysicalDevice>);
static_assert(!std::is_copy_constructible_v<PhysicalDevice>);
static_assert(!std::is_constructible_v<PhysicalDevice, PhysicalDevice &>);
static_assert(!std::is_constructible_v<PhysicalDevice, PhysicalDevice const &&>);
static_assert(!std::is_copy_assignable_v<PhysicalDevice>);
static_assert(!std::is_assignable_v<PhysicalDevice &, PhysicalDevice &>);
static_assert(!std::is_assignable_v<PhysicalDevice &, PhysicalDevice const &&>);
static_assert(!std::is_move_constructible_v<PhysicalDevice>);
static_assert(!std::is_move_assignable_v<PhysicalDevice>);
static_assert(std::is_nothrow_destructible_v<PhysicalDevice>);

// Default device requirements.
static_assert(std::is_constructible_v<PhysicalDevice, Instance &>);
static_assert(std::is_constructible_v<PhysicalDevice, Instance const &>);

// Reject temporary parent objects.
static_assert(!std::is_constructible_v<PhysicalDevice, Instance &&>);
static_assert(!std::is_constructible_v<PhysicalDevice, Instance const &&>);

// Explicit device requirements.
static_assert(std::is_constructible_v<PhysicalDevice, Instance &, PhysicalDeviceRequests const &>);
static_assert(
    std::is_constructible_v<PhysicalDevice, Instance const &, PhysicalDeviceRequests const &>);

// Reject temporary parent objects.
static_assert(
    !std::is_constructible_v<PhysicalDevice, Instance &&, PhysicalDeviceRequests const &>);
static_assert(
    !std::is_constructible_v<PhysicalDevice, Instance const &&, PhysicalDeviceRequests const &>);

TEST_F(ValidatedVulkanInstance, SelectsPhysicalDevice)
{
    PhysicalDevice const device { *_instance };
    EXPECT_TRUE(static_cast<bool>(*device.native()));
}

TEST_F(ValidatedVulkanInstance, SelectsCompatibleApiVersion)
{
    PhysicalDevice const device { *_instance };

    auto const available_version = device.native().getProperties().apiVersion;
    auto const device_version = device.plan().api_version;

    EXPECT_GE(device_version, vk::ApiVersion13);
    EXPECT_LE(device_version, vk::ApiVersion14);
    EXPECT_LE(device_version, available_version);
    EXPECT_LE(device_version, _instance->api_version());
}

TEST_F(ValidatedVulkanInstance, SelectsDeviceWithGraphicsQueueFamily)
{
    PhysicalDevice const device { *_instance };

    auto const families = device.native().getQueueFamilyProperties();
    auto const index = device.plan().graphics_queue_family_index;

    ASSERT_LT(index, families.size());

    auto const &family = families[index];

    EXPECT_TRUE(static_cast<bool>(family.queueFlags & vk::QueueFlagBits::eGraphics));
}

TEST_F(ValidatedVulkanInstance, SelectsRequiredFeatures)
{
    PhysicalDevice const device { *_instance };

    auto const &enabled = device.plan().features;

    EXPECT_TRUE(enabled.sync2);
    EXPECT_TRUE(enabled.dynamic_rendering);

    auto const supported =
        device.native()
            .getFeatures2<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan13Features>();

    auto const &features13 = supported.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features13.synchronization2, vk::True);
    EXPECT_EQ(features13.dynamicRendering, vk::True);
}

TEST_F(ValidatedVulkanInstance, NegotiatesOptionalFeatures)
{
    PhysicalDeviceRequests requests;
    requests.features.optional = {
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
    };

    PhysicalDevice const device { *_instance, requests };

    auto const supported = device.native().getFeatures();
    auto const &enabled = device.plan().features;

    EXPECT_EQ(enabled.fill_mode_nonsolid, supported.fillModeNonSolid == vk::True);

    EXPECT_EQ(enabled.sampler_anisotropy, supported.samplerAnisotropy == vk::True);
}

TEST_F(ValidatedVulkanInstance, ReportsUnavailableRequiredExtension)
{
    auto constexpr missing_extension =
        "VK_CYLINDERBANK_test_unavailable_required_extension";

    PhysicalDeviceRequests const requests {
        .extensions = {
            .required = { missing_extension },
            .optional = { },
        },
    };

    try
    {
        static_cast<void>(PhysicalDevice { *_instance, requests });
    }
    catch(std::runtime_error const &error)
    {
        EXPECT_THAT(error.what(), ::testing::HasSubstr(missing_extension));
        return;
    }

    FAIL() << "Physical device selection succeeded with an unavailable required extension";
}

TEST_F(ValidatedVulkanInstance, RejectsNullSurface)
{
    vk::raii::SurfaceKHR const surface { nullptr };

    EXPECT_THROW((PhysicalDevice { *_instance, { }, &surface }), std::invalid_argument);
}

} // namespace cb::vulkan