#include "CylinderBank/vulkan/validation.hpp"

#include <gtest/gtest.h>

namespace cb::vulkan
{

static_assert(noexcept(negotiate_validation(ValidationMode::Required, { })));

TEST(ValidationPolicy, DisabledNeverEnablesValidation)
{
    auto result = negotiate_validation(
        ValidationMode::Disabled,
        {
            .validation_layer = true,
            .debug_utils = true,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);

    result = negotiate_validation(
        ValidationMode::Disabled,
        {
            .validation_layer = false,
            .debug_utils = false,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);

    result = negotiate_validation(
        ValidationMode::Disabled,
        {
            .validation_layer = true,
            .debug_utils = false,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);

    result = negotiate_validation(
        ValidationMode::Disabled,
        {
            .validation_layer = false,
            .debug_utils = true,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);
}

TEST(ValidationPolicy, PreferredEnablesWhenPossible)
{
    auto result = negotiate_validation(
        ValidationMode::Preferred,
        {
            .validation_layer = true,
            .debug_utils = true,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(*result);

    result = negotiate_validation(
        ValidationMode::Preferred,
        {
            .validation_layer = false,
            .debug_utils = true,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);

    result = negotiate_validation(
            ValidationMode::Preferred,
            {
                .validation_layer = true,
                .debug_utils = false,
            }
        );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);

    result = negotiate_validation(
            ValidationMode::Preferred,
            {
                .validation_layer = false,
                .debug_utils = false,
            }
        );

    ASSERT_TRUE(result.has_value());
    EXPECT_FALSE(*result);
}

TEST(ValidationPolicy, RequiredEnablesWhenPossible)
{
    auto result = negotiate_validation(
        ValidationMode::Required,
        {
            .validation_layer = true,
            .debug_utils = true,
        }
    );

    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(*result);

    result = negotiate_validation(
            ValidationMode::Required,
            {
                .validation_layer = true,
                .debug_utils = false,
            }
        );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ValidationError::MissingDebugUtils);

    result = negotiate_validation(
        ValidationMode::Required,
        {
            .validation_layer = false,
            .debug_utils = true,
        }
    );

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), ValidationError::MissingValidationLayer);
}

} // namespace cb::vulkan