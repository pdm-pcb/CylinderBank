#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/DiagCollector.hpp"
#include "CylinderBank/vulkan/validation.hpp"
#include "fixtures/ValidatedVulkanInstance.hpp"

#include <gtest/gtest.h>
#include <algorithm>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

static_assert(std::is_default_constructible_v<Instance>);
static_assert(!std::is_copy_constructible_v<Instance>);
static_assert(!std::is_constructible_v<Instance, Instance &>);
static_assert(!std::is_constructible_v<Instance, Instance const &&>);
static_assert(!std::is_copy_assignable_v<Instance>);
static_assert(!std::is_assignable_v<Instance &, Instance &>);
static_assert(!std::is_assignable_v<Instance &, Instance const &&>);
static_assert(!std::is_move_constructible_v<Instance>);
static_assert(!std::is_move_assignable_v<Instance>);
static_assert(std::is_nothrow_destructible_v<Instance>);

// Configuration is read during construction; temporaries are allowed.
static_assert(std::is_constructible_v<Instance, Instance::Config &>);
static_assert(std::is_constructible_v<Instance, Instance::Config const &>);
static_assert(std::is_constructible_v<Instance, Instance::Config &&>);
static_assert(std::is_constructible_v<Instance, Instance::Config const &&>);

TEST(InstanceIntegration, CreatesHeadlessInstance)
{
    Instance const instance { };
    EXPECT_TRUE(static_cast<bool>(*(instance.native())));
}

TEST_F(ValidatedVulkanInstance, CreatesHeadlessInstance)
{
    EXPECT_TRUE(static_cast<bool>(*(_instance->native())));
}

TEST(InstanceIntegration, NegotiatesApiVersion)
{
    vk::raii::Context const context;

    auto const available_version = context.enumerateInstanceVersion();

    auto const expected_version =
        available_version >= vk::ApiVersion14
        ? vk::ApiVersion14
        : vk::ApiVersion13;

    Instance const instance { };

    EXPECT_EQ(instance.api_version(), expected_version);
}

TEST(InstanceIntegration, RejectsMissingRequiredExtension)
{
    Instance::Config const config {
        .app_name = "InstanceIntegration::RejectsMissingRequiredExtension",
        .extensions = {
            .required = {"VK_EXT_MAKE_BELIEVE" },
            .optional = { },
        },
    };

    EXPECT_THROW((Instance{config}), std::runtime_error);
}

TEST(InstanceIntegration, EnablesRequestedExtension)
{
    Instance::Config const config {
        .app_name = "InstanceIntegration::EnablesRequestedExtension",
        .extensions = {
            .required = {VK_EXT_DEBUG_UTILS_EXTENSION_NAME },
            .optional = { },
        },
    };

    Instance const instance { config };

    EXPECT_TRUE(std::ranges::contains(
        instance.enabled_extensions(),
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME
    ));
}

TEST(InstanceIntegration, SupportsParallelInstances)
{
    Instance const first { };
    Instance const second { };

    EXPECT_TRUE(static_cast<bool>(*first.native()));
    EXPECT_TRUE(static_cast<bool>(*second.native()));

    EXPECT_NE(*first.native(), *second.native());
}

TEST(InstanceIntegration, ValidationDisabledByDefault)
{
    Instance const instance;
    EXPECT_FALSE(instance.validation_enabled());
}

TEST_F(ValidatedVulkanInstance, EnablesRequiredValidation)
{
    EXPECT_TRUE(_instance->validation_enabled());

    EXPECT_TRUE(std::ranges::contains(
        _instance->enabled_extensions(),
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME
    ));
}

TEST(InstanceIntegration, ReceivesSubmittedDebugMessage)
{
    auto const diagnostics = std::make_shared<DiagCollector>();

    Instance const instance {
        Instance::Config {
            .validation = ValidationMode::Required,
            .diagnostics = diagnostics,
        },
    };

    vk::DebugUtilsMessengerCallbackDataEXT const msg_data {
        .pMessageIdName = "InstanceIntegration::ReceivesSubmittedDebugMessage",
        .messageIdNumber = 1U,
        .pMessage = "CB Instance integration debug warning."
    };

    instance.native().submitDebugUtilsMessageEXT(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral,
        msg_data
    );

    auto const messages = diagnostics->snapshot();

    auto const found = std::ranges::find_if(
        messages,
        [](auto const &message)
        {
            return message.id == "InstanceIntegration::ReceivesSubmittedDebugMessage"
                && message.text == "CB Instance integration debug warning.";
        }
    );

    ASSERT_NE(found, messages.end());
    EXPECT_EQ(found->severity, vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning);

    EXPECT_EQ(diagnostics->dropped_messages_count(), 0U);
}

} // namespace cb::vulkan