#include "GPUMesh.hpp"
#include "MeshData.hpp"

#include "CylinderBank/vulkan/commands/record_and_wait.hpp"
#include "CylinderBank/vulkan/memory/memory_access.hpp"

#include <array>
#include <cstdint>
#include <span>
#include <utility>
#include <vulkan/vulkan.hpp>

namespace cb::sandbox
{
// ================================================================================================
GPUMesh::GPUMesh(cb::vulkan::Buffer &&vertex_buffer,
                 cb::vulkan::Buffer &&index_buffer,
                 std::uint32_t const index_count) noexcept :
    _vertex_buffer (std::move(vertex_buffer)),
    _index_buffer(std::move(index_buffer)),
    _index_count(index_count)
{
}

// ================================================================================================
GPUMesh::GPUMesh(GPUMesh &&other) noexcept
    : _vertex_buffer { std::move(other._vertex_buffer) },
      _index_buffer { std::move(other._index_buffer) },
      _index_count { std::exchange(other._index_count, 0U) }
{
}

// ================================================================================================
GPUMesh & GPUMesh::operator=(GPUMesh &&other) noexcept
{
    if(this != &other)
    {
        _vertex_buffer = std::move(other._vertex_buffer);
        _index_buffer = std::move(other._index_buffer);
        _index_count = std::exchange(other._index_count, 0U);
    }

    return *this;
}

// ================================================================================================
[[nodiscard]]
GPUMesh upload_mesh(cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::MemoryAllocator const &allocator,
                    MeshData const &mesh)
{
    validate_mesh(mesh);

    auto const vertex_bytes = std::as_bytes(std::span { mesh.vertices });
    auto const index_bytes  = std::as_bytes(std::span { mesh.indices });

    cb::vulkan::Buffer const vertex_staging {
        allocator,
        {
            .size = vertex_bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = cb::vulkan::MemoryAccess::Upload,
        }
    };

    vertex_staging.write_from(vertex_bytes);

    cb::vulkan::Buffer const index_staging {
        allocator,
        {
            .size = index_bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferSrc,
            .access = cb::vulkan::MemoryAccess::Upload,
        }
    };

    index_staging.write_from(index_bytes);

    cb::vulkan::Buffer vertex_buffer {
        allocator,
        {
            .size = vertex_bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst
                     | vk::BufferUsageFlagBits::eVertexBuffer,
            .access = cb::vulkan::MemoryAccess::DevicePreferred,
        }
    };

    cb::vulkan::Buffer index_buffer {
        allocator,
        {
            .size = index_bytes.size(),
            .usage = vk::BufferUsageFlagBits::eTransferDst
                     | vk::BufferUsageFlagBits::eIndexBuffer,
            .access = cb::vulkan::MemoryAccess::DevicePreferred,
        }
    };

    vk::BufferMemoryBarrier2 const vertex_ready {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eVertexAttributeInput,
        .dstAccessMask = vk::AccessFlagBits2::eVertexAttributeRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = vertex_buffer.handle(),
        .offset = 0U,
        .size = vertex_buffer.size(),
    };

    vk::BufferMemoryBarrier2 const index_ready {
        .srcStageMask = vk::PipelineStageFlagBits2::eCopy,
        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,

        .dstStageMask = vk::PipelineStageFlagBits2::eIndexInput,
        .dstAccessMask = vk::AccessFlagBits2::eIndexRead,

        .srcQueueFamilyIndex = vk::QueueFamilyIgnored,
        .dstQueueFamilyIndex = vk::QueueFamilyIgnored,

        .buffer = index_buffer.handle(),
        .offset = 0U,
        .size = index_buffer.size(),
    };

    std::array const upload_barriers { vertex_ready, index_ready };

    vk::DependencyInfo const upload_complete_barriers {
        .dependencyFlags = { },
        .bufferMemoryBarrierCount = static_cast<std::uint32_t>(upload_barriers.size()),
        .pBufferMemoryBarriers = upload_barriers.data(),
    };

    record_and_wait(
        logical_device,
        [&](vk::CommandBuffer const cmd)
        {
            vk::BufferCopy2 const vertex_region {
                .srcOffset = 0U,
                .dstOffset = 0U,
                .size = vertex_bytes.size(),
            };

            cmd.copyBuffer2(vk::CopyBufferInfo2 {
                .srcBuffer = vertex_staging.handle(),
                .dstBuffer = vertex_buffer.handle(),
                .regionCount = 1U,
                .pRegions = &vertex_region,
            });

            vk::BufferCopy2 const index_region {
                .srcOffset = 0U,
                .dstOffset = 0U,
                .size = index_bytes.size(),
            };

            cmd.copyBuffer2(vk::CopyBufferInfo2 {
                .srcBuffer = index_staging.handle(),
                .dstBuffer = index_buffer.handle(),
                .regionCount = 1U,
                .pRegions = &index_region,
            });

            cmd.pipelineBarrier2(upload_complete_barriers);
        }
    );

    return GPUMesh {
        std::move(vertex_buffer),
        std::move(index_buffer),
        static_cast<uint32_t>(mesh.indices.size()),
    };
}

} // cb::sandbox