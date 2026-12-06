#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

#include <CylinderBank/vulkan/api_version.hpp>

namespace cb::vulkan
{
    TEST(ApiVersion, PreferVulkan14)
    {
        auto const result = negotiate_api_version(vk::ApiVersion14);
        ASSERT_TRUE(result.has_value());

        EXPECT_EQ(result.value(), vk::ApiVersion14);
    }
    TEST(ApiVersion, FallbackToVulkan13)
    {
        auto const result = negotiate_api_version(vk::ApiVersion13);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result.value(), vk::ApiVersion13);
    }
    TEST(ApiVersion, RejectVulkan12AndOlder)
    {
        auto const result = negotiate_api_version(vk::ApiVersion12);
        ASSERT_FALSE(result.has_value());
        EXPECT_EQ(result.error(), ApiVersionError::UnsupportedVersion);
    }
    TEST(ApiVersion, RejectNewerVulkanVersions)
    {
        auto constexpr future_version = vk::makeApiVersion(0, 1, 5, 0);
        auto const result = negotiate_api_version(future_version);

        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result.value(), vk::ApiVersion14);
    }
    TEST(ApiVersion, IgnorePatchVersion)
    {
        auto constexpr patch_version = vk::makeApiVersion(0, 1, 3, 280);
        auto const result = negotiate_api_version(patch_version);

        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result.value(), vk::ApiVersion13);
    }
    TEST(ApiVersion, RejectsNonzeroApiVariant)
    {

        auto const result = negotiate_api_version(VK_MAKE_API_VERSION(1, 1, 4, 0));

        ASSERT_FALSE(result.has_value());

        EXPECT_EQ(result.error(), ApiVersionError::UnsupportedVariant);
    }
} // namespace cb::vulkan