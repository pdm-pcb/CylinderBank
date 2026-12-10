#include <gtest/gtest.h>

#include "CylinderBank/vulkan/devices/physical_device_features.hpp"

namespace cb::vulkan
{

TEST(PhysicalDeviceFeatureTests, DoesNotSelectUnrequestedFeatures)
{
    PhysicalDeviceFeatures const available {
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
        .sync2              = true,
        .dynamic_rendering  = true,
    };

    auto const result = negotiate_physical_device_features(
        available,
        { }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, PhysicalDeviceFeatures{ });
}

TEST(PhysicalDeviceFeatureTests, SelectsRequiredFeatures)
{
    PhysicalDeviceFeatures const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .sync2 = true,
            .dynamic_rendering = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requirements
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, requirements.required);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredSync2)
{
    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .sync2 = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        {},
        requirements
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeature::Sync2);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredDynamicRendering)
{
    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .dynamic_rendering = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        {},
        requirements
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeature::DynamicRendering);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredFillModeNonSolid)
{
    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .fill_mode_nonsolid = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        {},
        requirements
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeature::FillModeNonSolid);
}

TEST(PhysicalDeviceFeatureTests, RejectMissingRequiredSamplerAnisotropy)
{
    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        {},
        requirements
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), PhysicalDeviceFeature::SamplerAnisotropy);
}

TEST(PhysicalDeviceFeatureTests, SelectsSupportedOptionalFeatures)
{
    PhysicalDeviceFeatures const available {
        .fill_mode_nonsolid = true,
        .sampler_anisotropy = true,
    };

    PhysicalDeviceFeatureRequirements const requirements {
        .optional = {
            .fill_mode_nonsolid = true,
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requirements
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, requirements.optional);
}

TEST(PhysicalDeviceFeatureTests, IgnoreUnsupportedOptionalFeatures)
{
    PhysicalDeviceFeatures const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceFeatureRequirements const requirements {
        .required = {
            .sync2 = true,
            .dynamic_rendering = true,
        },
        .optional = {
            .fill_mode_nonsolid = true,
            .sampler_anisotropy = true,
        },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requirements
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, requirements.required);
}

TEST(PhysicalDeviceFeatureTests, SelectsCombinedOptionalAndRequired)
{
    PhysicalDeviceFeatures const available {
        .sync2 = true,
        .dynamic_rendering = true,
    };

    PhysicalDeviceFeatureRequirements const requirements {
        .required = { .sync2 = true, },
        .optional = { .dynamic_rendering = true, },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requirements
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, available);
}

TEST(PhysicalDeviceFeatureTests, HandlesRequiredAndOptionalDuplicates)
{
    PhysicalDeviceFeatures const available {
        .sampler_anisotropy = true,
    };

    PhysicalDeviceFeatureRequirements const requirements {
        .required = { .sampler_anisotropy = true, },
        .optional = { .sampler_anisotropy = true, },
    };

    auto const result = negotiate_physical_device_features(
        available,
        requirements
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, available);
}

} // namespace cb::vulkan