#ifndef CB_SANDBOX_GPUMESH_HPP
#define CB_SANDBOX_GPUMESH_HPP

#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include <cstdint>
#include <vulkan/vulkan.hpp>

namespace cb::vulkan
{
class LogicalDevice;
class MemoryAllocator;
} // cb::vulkan

namespace cb::sandbox
{

struct MeshData;

class GPUMesh final
{
public:
    GPUMesh() = delete;
    ~GPUMesh() noexcept = default;

    GPUMesh(GPUMesh const &) = delete;
    GPUMesh(GPUMesh &&) noexcept;

    GPUMesh & operator=(GPUMesh const &) = delete;
    GPUMesh & operator=(GPUMesh &&) noexcept;

    [[nodiscard]]
    cb::vulkan::Buffer const & vertex_buffer() const noexcept
    {
        return _vertex_buffer;
    }

    [[nodiscard]]
    cb::vulkan::Buffer const & index_buffer() const noexcept
    {
        return _index_buffer;
    }

    [[nodiscard]]
    std::uint32_t index_count() const noexcept
    {
        return _index_count;
    }

    [[nodiscard]]
    static constexpr vk::IndexType index_type() noexcept
    {
        return vk::IndexType::eUint32;
    }

private:
    GPUMesh(cb::vulkan::Buffer &&vertex_buffer,
            cb::vulkan::Buffer &&index_buffer,
            std::uint32_t index_count) noexcept;

    cb::vulkan::Buffer _vertex_buffer;
    cb::vulkan::Buffer _index_buffer;
    std::uint32_t _index_count { 0U };

    friend GPUMesh upload_mesh(cb::vulkan::LogicalDevice const &logical_device,
                               cb::vulkan::MemoryAllocator const &allocator,
                               MeshData const &mesh);
};

[[nodiscard]]
GPUMesh upload_mesh(cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::MemoryAllocator const &allocator,
                    MeshData const &mesh);

} // namespace cb::sandbox

#endif // CB_SANDBOX_GPUMESH_HPP