#include <gtest/gtest.h>

#include "CylinderBank/vulkan/Instance.hpp"

namespace cb::vulkan
{

class ValidatedVulkanInstance : public ::testing::Test
{
protected:
    std::shared_ptr<DiagCollector> _diagnostics {
        std::make_shared<DiagCollector>()
    };
    std::unique_ptr<Instance> _instance;

    void SetUp() override
    {
        Instance::Config const config {
            .validation = ValidationMode::Required,
            .diagnostics = _diagnostics,
        };

        _instance = std::make_unique<Instance>(config);
    }

    void TearDown() override
    {
        _instance.reset();

        for (auto const &message : _diagnostics->snapshot())
        {
            EXPECT_NE(
                message.severity,
                vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
            ) << message.id << ": " << message.text;
        }

        EXPECT_EQ(_diagnostics->dropped_messages_count(), 0U);
    }
};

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

TEST_F(ValidatedVulkanInstance, ReceivesSubmittedDebugMessage)
{
    vk::DebugUtilsMessengerCallbackDataEXT const msg_data {
        .pMessageIdName = "InstanceIntegration::ReceivesSubmittedDebugMessage",
        .messageIdNumber = 1U,
        .pMessage = "CB Instance integration debug warning."
    };

    _instance->native().submitDebugUtilsMessageEXT(
        vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning,
        vk::DebugUtilsMessageTypeFlagBitsEXT::eGeneral,
        msg_data
    );

    auto const messages = _diagnostics->snapshot();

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
}

} // namespace cb::vulkan