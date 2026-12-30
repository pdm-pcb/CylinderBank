#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "fixtures/ValidatedVulkanDevice.hpp"

#include <gtest/gtest.h>
#include <vulkan/vulkan_raii.hpp>

#include <chrono>
#include <cstdint>

namespace cb::vulkan
{

TEST_F(ValidatedVulkanDevice, SynchronizesSubmissionsWithBinarySemaphore)
{
    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    vk::raii::Semaphore const semaphore {
        device,
        vk::SemaphoreCreateInfo { },
    };

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { },
    };

    vk::SemaphoreSubmitInfo const semaphore_info {
        .semaphore = *semaphore,
        .value = 0U,
        .stageMask = vk::PipelineStageFlagBits2::eAllCommands,
        .deviceIndex = 0U,
    };

    vk::SubmitInfo2 const producer {
        .signalSemaphoreInfoCount = 1U,
        .pSignalSemaphoreInfos = &semaphore_info,
    };

    vk::SubmitInfo2 const consumer {
        .waitSemaphoreInfoCount = 1U,
        .pWaitSemaphoreInfos = &semaphore_info,
    };

    queue.submit2(producer, { });
    queue.submit2(consumer, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<uint64_t>(std::chrono::nanoseconds{ 5s }.count());

    auto const result = device.waitForFences(
        *fence,
        vk::True,
        timeout
    );

    if(result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    EXPECT_EQ(result, vk::Result::eSuccess);
}

TEST_F(ValidatedVulkanDevice, ReusesBinarySemaphoreAfterWait)
{
    auto const &device = _logical_device->native();
    auto const &queue = _logical_device->graphics_queue();

    vk::raii::Semaphore const semaphore {
        device,
        vk::SemaphoreCreateInfo { },
    };

    vk::raii::Fence const fence {
        device,
        vk::FenceCreateInfo { },
    };

    vk::SemaphoreSubmitInfo const semaphore_info {
        .semaphore = *semaphore,
        .value = 0U,
        .stageMask = vk::PipelineStageFlagBits2::eAllCommands,
        .deviceIndex = 0U,
    };

    vk::SubmitInfo2 const producer {
        .signalSemaphoreInfoCount = 1U,
        .pSignalSemaphoreInfos = &semaphore_info,
    };

    vk::SubmitInfo2 const consumer {
        .waitSemaphoreInfoCount = 1U,
        .pWaitSemaphoreInfos = &semaphore_info,
    };

    queue.submit2(producer, { });
    queue.submit2(consumer, *fence);

    using namespace std::chrono_literals;
    auto constexpr timeout = static_cast<uint64_t>(std::chrono::nanoseconds{ 5s }.count());

    auto result = device.waitForFences(*fence,
                                       vk::True,
                                       timeout);

    if(result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    EXPECT_EQ(result, vk::Result::eSuccess);

    result = device.waitForFences(*fence,
                                  vk::True,
                                  timeout);

    if(result == vk::Result::eTimeout)
    {
        queue.waitIdle();
    }

    EXPECT_EQ(result, vk::Result::eSuccess);
}

} // namespace cb::vulkan