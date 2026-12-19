#include "CylinderBank/vulkan/api_version.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan.hpp>
#include <cstdint>

namespace {

class UnsupportedApiVersionTest : public ::testing::TestWithParam<std::uint32_t>
{ };

}

namespace cb::vulkan
{

static_assert(noexcept(negotiate_api_version(vk::ApiVersion14, vk::ApiVersion14)));

TEST(ApiVersion, PreferVulkan14)
{
    auto const result =
        negotiate_api_version(vk::ApiVersion14, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), vk::ApiVersion14);
}

TEST(ApiVersion, AllowVulkan13)
{
    auto const result =
        negotiate_api_version(vk::ApiVersion13, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), vk::ApiVersion13);
}

TEST(ApiVersion, FallbackFromVulkan14)
{
    auto const result =
        negotiate_api_version(vk::ApiVersion14, vk::ApiVersion13);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), vk::ApiVersion13);
}

TEST(ApiVersion, CapNewerVersionsAtVulkan14)
{
    auto constexpr future_version =
        vk::makeApiVersion(0, 1, 5, 0);

    auto const result =
        negotiate_api_version(future_version, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), vk::ApiVersion14);
}

TEST(ApiVersion, IgnorePatchVersion)
{
    auto constexpr patch_version =
        vk::makeApiVersion(0, 1, 3, 280);

    auto const result =
        negotiate_api_version(patch_version, vk::ApiVersion14);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result.value(), vk::ApiVersion13);
}

TEST(ApiVersion, RejectsNonzeroApiVariant)
{
    auto constexpr variant_version =
        vk::makeApiVersion(1, 1, 0, 0);

    auto result =
        negotiate_api_version(variant_version, vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ApiVersionError::UnsupportedVariant);
}

TEST(ApiVersion, TrimsMatchingPatchVersions)
{
    auto constexpr version =
        vk::makeApiVersion(0, 1, 4, 363);

    auto result =
        negotiate_api_version(version, version);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, vk::ApiVersion14);
}

TEST_P(UnsupportedApiVersionTest, RejectUnsupportedChosenVersion)
{
    auto const result =
        negotiate_api_version(GetParam(), vk::ApiVersion14);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(),
              ApiVersionError::UnsupportedVersion);
}

TEST_P(UnsupportedApiVersionTest, RejectUnsupportedAvailableVersion)
{
    auto const result =
        negotiate_api_version(vk::ApiVersion14, GetParam());

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(),
              ApiVersionError::UnsupportedVersion);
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