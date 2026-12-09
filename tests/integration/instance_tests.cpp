#include <gtest/gtest.h>

#include "CylinderBank/vulkan/Instance.hpp"

namespace cb::vulkan
{

TEST(InstanceIntegration, CreatesHeadlessInstance)
{
    Instance const instance { };
    EXPECT_TRUE(static_cast<bool>(*instance.native()));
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

TEST(InstanceIntegration, EnablesRequiredValidation)
{
    Instance::Config const config {
        .validation_mode = ValidationMode::Required
    };

    Instance const instance { config };
    EXPECT_TRUE(instance.validation_enabled());

    EXPECT_TRUE(std::ranges::contains(
        instance.enabled_extensions(),
        VK_EXT_DEBUG_UTILS_EXTENSION_NAME
    ));
}

} // namespace cb::vulkan