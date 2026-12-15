#ifndef FIXTURES_VALIDATED_VULKAN_INSTANCE_HPP
#define FIXTURES_VALIDATED_VULKAN_INSTANCE_HPP

#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/DiagCollector.hpp"
#include "CylinderBank/vulkan/validation.hpp"

#include <gtest/gtest.h>
#include <memory>
#include <vulkan/vulkan.hpp>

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
            EXPECT_FALSE(
                message.severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eError
                || message.severity == vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning
            ) << message.id << ": " << message.text;
        }

        EXPECT_EQ(_diagnostics->dropped_messages_count(), 0U);
    }
};

} // namespace cb::vulkan

#endif // FIXTURES_VALIDATED_VULKAN_INSTANCE_HPP