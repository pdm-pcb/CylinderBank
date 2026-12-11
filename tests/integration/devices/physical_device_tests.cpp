#include "fixtures/ValidatedVulkanInstance.hpp"

#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"

namespace cb::vulkan
{

namespace
{

static_assert(std::is_constructible_v<PhysicalDevice, Instance &>);
static_assert(std::is_constructible_v<PhysicalDevice, Instance const &>);
static_assert(!std::is_constructible_v<PhysicalDevice, Instance &&>);
static_assert(!std::is_constructible_v<PhysicalDevice, Instance const &&>);

static_assert(!std::is_copy_constructible_v<PhysicalDevice>);
static_assert(!std::is_copy_assignable_v   <PhysicalDevice>);
static_assert(!std::is_move_constructible_v<PhysicalDevice>);
static_assert(!std::is_move_assignable_v   <PhysicalDevice>);

}

TEST_F(ValidatedVulkanInstance, SelectsPhysicalDevice)
{
    PhysicalDevice const device { *_instance };
    EXPECT_TRUE(static_cast<bool>(*device.native()));
}

TEST_F(ValidatedVulkanInstance, SelectsCompatibleApiVersion)
{
    PhysicalDevice const device { *_instance };

    auto const available_version = device.native().getProperties().apiVersion;
    auto const selected_version = device.plan().api_version;

    EXPECT_GE(selected_version, vk::ApiVersion13);
    EXPECT_LE(selected_version, vk::ApiVersion14);
    EXPECT_LE(selected_version, available_version);
    EXPECT_LE(selected_version, _instance->api_version());
}

TEST_F(ValidatedVulkanInstance, SelectsDeviceWithGraphicsQueueFamily)
{
    PhysicalDevice const device { *_instance };

    auto const families = device.native().getQueueFamilyProperties();
    auto const index = device.plan().graphics_queue_family_index;

    ASSERT_LT(index, families.size());

    auto const &family = families[index];

    EXPECT_TRUE(static_cast<bool>(
        family.queueFlags & vk::QueueFlagBits::eGraphics
    ));
}

TEST_F(ValidatedVulkanInstance, SelectsRequiredFeatures)
{
    PhysicalDevice const device { *_instance };

    auto const &selected = device.plan().features;

    EXPECT_TRUE(selected.sync2);
    EXPECT_TRUE(selected.dynamic_rendering);

    auto const supported = device.native().getFeatures2<
        vk::PhysicalDeviceFeatures2,
        vk::PhysicalDeviceVulkan13Features
    >();

    auto const &features13 = supported.get<vk::PhysicalDeviceVulkan13Features>();

    EXPECT_EQ(features13.synchronization2, vk::True);
    EXPECT_EQ(features13.dynamicRendering, vk::True);
}

TEST_F(ValidatedVulkanInstance, NegotiatesOptionalFeatures)
{
    PhysicalDeviceRequirements requirements;
    requirements.features.optional = {
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
    };

    PhysicalDevice const device { *_instance, requirements };

    auto const supported = device.native().getFeatures();
    auto const &selected = device.plan().features;

    EXPECT_EQ(
        selected.fill_mode_nonsolid,
        supported.fillModeNonSolid == vk::True
    );

    EXPECT_EQ(
        selected.sampler_anisotropy,
        supported.samplerAnisotropy == vk::True
    );
}

} // namespace cb::vulkan