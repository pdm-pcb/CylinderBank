#ifndef TESTS_INCLUDE_FIXTURES_VALIDATED_VULKAN_INSTANCE_UTILS_INSTANCES
#define TESTS_INCLUDE_FIXTURES_VALIDATED_VULKAN_INSTANCE_UTILS_INSTANCES

#include "CylinderBank/vulkan/Instance.hpp"

#include <gtest/gtest.h>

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

} // namespace cb::vulkan::tests

#endif // TESTS_INCLUDE_FIXTURES_VALIDATED_VULKAN_INSTANCE_UTILS_INSTANCES