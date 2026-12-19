#include "CylinderBank/vulkan/images/image_barriers.hpp"

namespace cb::vulkan
{

void record_image_barrier(vk::CommandBuffer const cmd,
                          vk::ImageMemoryBarrier2 const &barrier) noexcept
{
    vk::DependencyInfo const dependency {
        .imageMemoryBarrierCount = 1U,
        .pImageMemoryBarriers = &barrier,
    };

    cmd.pipelineBarrier2(dependency);
}

} // namespace cb::vulkan