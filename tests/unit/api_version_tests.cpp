#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>

#include <CylinderBank/vulkan/api_version.hpp>

namespace {

class UnsupportedApiVersionTest
    : public ::testing::TestWithParam<std::uint32_t>
{
};

}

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
TEST(ApiVersion, CapNewerVersionsAtVulkan14)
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
    auto result = negotiate_api_version(VK_MAKE_API_VERSION(1, 1, 0, 0));
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ApiVersionError::UnsupportedVariant);

    result = negotiate_api_version(VK_MAKE_API_VERSION(1, 1, 4, 0));
    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ApiVersionError::UnsupportedVariant);
}

TEST_P(UnsupportedApiVersionTest, RejectUnsupportedVersion)
{
    auto const result = negotiate_api_version(GetParam());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(
        result.error(),
        ApiVersionError::UnsupportedVersion
    );
}

INSTANTIATE_TEST_SUITE_P(
    OlderVersions,
    UnsupportedApiVersionTest,
    ::testing::Values(
        0U,
        vk::ApiVersion10,
        vk::ApiVersion11,
        vk::ApiVersion12,
        vk::makeApiVersion(0U, 1U, 2U, 4095U)
    )
);

} // namespace cb::vulkan