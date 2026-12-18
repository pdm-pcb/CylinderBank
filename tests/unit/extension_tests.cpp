#include "CylinderBank/vulkan/RequestedExtensions.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan_raii.hpp>
#include <string>
#include <vector>

namespace cb::vulkan
{

TEST(VulkanInstanceExtensions, NoRequirementsSucceeds)
{
    auto const result = negotiate_extensions({},{});
    ASSERT_TRUE(result.has_value());
    EXPECT_TRUE(result->empty());
}

TEST(InstanceExtensions, RequiredExtensionsSucceeds)
{
    std::vector<std::string> const available { "VK_EXT_A" };
    RequestedExtensions const extensions {
        .required = { "VK_EXT_A" },
        .optional = { },
    };

    auto const result = negotiate_extensions(available, extensions);

    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, extensions.required);
}

TEST(InstanceExtensions, RejectsMissingRequiredExtensions)
{
    std::vector<std::string> const available { "VK_EXT_A" };
    RequestedExtensions const extensions {
        .required = {
            "VK_EXT_A",
            "VK_EXT_B" ,
        },
        .optional = { },
    };

    auto const result = negotiate_extensions(available, extensions);

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error().missing_extension,
              "VK_EXT_B");
}

TEST(InstanceExtensions, EnablesAvailableOptionalExtensions)
{
    std::vector<std::string> const available {
        "VK_EXT_A",
        "VK_EXT_B",
    };

    RequestedExtensions const extensions {
        .required = { "VK_EXT_A" },
        .optional = { "VK_EXT_B" },
    };

    auto const result = negotiate_extensions(available, extensions);
    ASSERT_TRUE(result.has_value());

    std::vector<std::string> const expected {
        "VK_EXT_A",
        "VK_EXT_B",
    };

    EXPECT_EQ(*result, expected);
}

TEST(InstanceExtensions, IgnoresMissingOptionalExtensions)
{
    std::vector<std::string> const available {
        "VK_EXT_A",
    };

    RequestedExtensions const extensions {
        .required = { "VK_EXT_A" },
        .optional = { "VK_EXT_B" },
    };

    auto const result = negotiate_extensions(available, extensions);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, extensions.required);
}

TEST(InstanceExtensions, DeduplicateRequests)
{
    std::vector<std::string> const available {
        "VK_EXT_A",
        "VK_EXT_B",
    };

    RequestedExtensions const extensions {
        .required = {
            "VK_EXT_A",
            "VK_EXT_A",
        },
        .optional = {
            "VK_EXT_A",
            "VK_EXT_B",
            "VK_EXT_B",
        },
    };

    auto const result = negotiate_extensions(available, extensions);
    ASSERT_TRUE(result.has_value());

    std::vector<std::string> const expected {
        "VK_EXT_A",
        "VK_EXT_B",
    };

    EXPECT_EQ(*result, expected);
}

TEST(InstanceExtensions, PreservesExtensionRequestOrder)
{
    std::vector<std::string> const available {
        "VK_EXT_A",
        "VK_EXT_B",
        "VK_EXT_C",
    };

    RequestedExtensions const extensions {
        .required = {
            "VK_EXT_B",
            "VK_EXT_A",
        },
        .optional = {
            "VK_EXT_C",
        },
    };

    auto const result = negotiate_extensions(available, extensions);
    ASSERT_TRUE(result.has_value());

    std::vector<std::string> const expected {
        "VK_EXT_B",
        "VK_EXT_A",
        "VK_EXT_C",
    };

    EXPECT_EQ(*result, expected);
}

} // namespace cb::vulkan