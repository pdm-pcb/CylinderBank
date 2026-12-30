#ifndef FIXTURES_VALIDATED_VULKAN_MEMORY_HPP
#define FIXTURES_VALIDATED_VULKAN_MEMORY_HPP

#include "fixtures/ValidatedVulkanDevice.hpp"
#include "CylinderBank/vulkan/memory/MemoryAllocator.hpp"

#include <memory>
#include <vk_mem_alloc.h>

namespace cb::vulkan
{

class ValidatedVulkanMemory : public ValidatedVulkanDevice
{
protected:
    std::unique_ptr<MemoryAllocator> _allocator;

    void SetUp() override
    {
        ValidatedVulkanDevice::SetUp();
        _allocator = std::make_unique<MemoryAllocator>(*_logical_device);
    }

    void TearDown() override
    {
        _allocator.reset();

        ValidatedVulkanDevice::TearDown();
    }

    [[nodiscard]]
    auto allocation_count() const
    {
        ::VmaTotalStatistics stats { };
        ::vmaCalculateStatistics(_allocator->handle(), &stats);

        return stats.total.statistics.allocationCount;
    }

    [[nodiscard]]
    auto allocation_bytes() const
    {
        ::VmaTotalStatistics stats { };
        ::vmaCalculateStatistics(_allocator->handle(), &stats);

        return stats.total.statistics.allocationBytes;
    }
};

} // namespace cb::vulkan

#endif // FIXTURES_VALIDATED_VULKAN_MEMORY_HPP