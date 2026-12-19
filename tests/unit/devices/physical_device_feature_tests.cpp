#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

#include <gtest/gtest.h>

namespace cb::vulkan
{

static_assert(noexcept(negotiate_physical_device_features({ }, { })));

PhysicalDeviceFeatureConfig constexpr all_available {
    .fill_mode_nonsolid = true,
    .sampler_anisotropy = true,
    .sync2              = true,
    .dynamic_rendering  = true,
};

TEST(PhysicalDeviceFeatureTests, DoesNotSelectUnrequestedOptionalFeatures)
{
    auto const result = negotiate_physical_device_features(
        all_available,
        { }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->fill_mode_nonsolid, false);
    EXPECT_EQ(result->sampler_anisotropy, false);
    EXPECT_EQ(result->sync2,              true);
    EXPECT_EQ(result->dynamic_rendering,  true);
}

TEST(PhysicalDeviceFeatureTests, SelectsRequiredFeatures)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceRequestedFeatures const requested { };

    auto const result = negotiate_physical_device_features(
        available,
        requested
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->fill_mode_nonsolid, false);
    EXPECT_EQ(result->sampler_anisotropy, false);
    EXPECT_EQ(result->sync2,              true);
    EXPECT_EQ(result->dynamic_rendering,  true);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredSync2)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = false,
        .dynamic_rendering = true,
    };

    auto const result = negotiate_physical_device_features(
        available,
        { }
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeatureError::Sync2);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredDynamicRendering)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = true,
        .dynamic_rendering = false,
    };

    auto const result = negotiate_physical_device_features(
        available,
        { }
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeatureError::DynamicRendering);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredFillModeNonSolid)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceRequestedFeatures const requested {
        .required = {
            .fill_mode_nonsolid = true,
        },
        .optional = { },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requested
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeatureError::FillModeNonSolid);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredSamplerAnisotropy)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceRequestedFeatures const requested {
        .required = {
            .sampler_anisotropy = true,
        },
        .optional = { },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requested
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeatureError::SamplerAnisotropy);
}

TEST(PhysicalDeviceFeatureTests, SelectsSupportedOptionalFeatures)
{
    PhysicalDeviceRequestedFeatures const requested {
        .required = { },
        .optional = {
            .fill_mode_nonsolid = true,
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        all_available,
        requested
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->fill_mode_nonsolid, true);
    EXPECT_EQ(result->sampler_anisotropy, true);
}

TEST(PhysicalDeviceFeatureTests, IgnoreUnsupportedOptionalFeatures)
{
    PhysicalDeviceFeatureConfig const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceRequestedFeatures const requested {
        .required = { },
        .optional = {
            .fill_mode_nonsolid = true,
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requested
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->fill_mode_nonsolid, false);
    EXPECT_EQ(result->sampler_anisotropy, false);
}

TEST(PhysicalDeviceFeatureTests, SelectsCombinedOptionalAndRequired)
{
    PhysicalDeviceRequestedFeatures const requested {
        .required = { .fill_mode_nonsolid = true, },
        .optional = { .sampler_anisotropy = true, },
    };

    auto const result = negotiate_physical_device_features(
        all_available,
        requested
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(result->fill_mode_nonsolid, true);
    EXPECT_EQ(result->sampler_anisotropy, true);
}

TEST(PhysicalDeviceFeatureTests, HandlesRequiredAndOptionalDuplicates)
{
    PhysicalDeviceRequestedFeatures const requested {
        .required = {
            .sampler_anisotropy = true,
        },
        .optional = {
            .fill_mode_nonsolid = true,
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        all_available,
        requested
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, all_available);
}

} // namespace cb::vulkan