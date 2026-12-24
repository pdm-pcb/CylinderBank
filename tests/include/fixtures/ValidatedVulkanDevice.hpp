#ifndef FIXTURES_VALIDATED_VULKAN_DEVICE_HPP
#define FIXTURES_VALIDATED_VULKAN_DEVICE_HPP

#include "fixtures/ValidatedVulkanInstance.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/commands/CommandPool.hpp"
#include "submit_and_wait.hpp"

#include <stdexcept>
#include <utility>
#include <memory>
#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class ValidatedVulkanDevice : public ValidatedVulkanInstance
{
protected:
    std::unique_ptr<PhysicalDevice> _physical_device;
    std::unique_ptr<LogicalDevice>  _logical_device;

    void SetUp() override
    {
        ValidatedVulkanInstance::SetUp();

        _physical_device = std::make_unique<PhysicalDevice>(*_instance);
        _logical_device  = std::make_unique<LogicalDevice>(*_physical_device);
    }

    void TearDown() override
    {
        _logical_device.reset();
        _physical_device.reset();

        ValidatedVulkanInstance::TearDown();
    }

    template <typename Recorder>
    void record_and_wait(Recorder &&recorder)
        {
            CommandPool pool {
                *_logical_device,
                _logical_device->graphics_queue_family_index(),
            };

            auto const buffers = pool.allocate_primary_buffers();
            auto const &cmd_buffer = buffers.front();

            cmd_buffer.begin(
                vk::CommandBufferBeginInfo {
                    .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
                }
            );

            std::forward<Recorder>(recorder)(*cmd_buffer);

            cmd_buffer.end();

            auto const result = submit_and_wait(*_logical_device, cmd_buffer);

            if(result != vk::Result::eSuccess)
            {
                throw std::runtime_error {
                    "Command submission failed: " + vk::to_string(result)
                };
            }
        }
};

} // namespace cb::vulkan

#endif // FIXTURES_VALIDATED_VULKAN_DEVICE_HPP