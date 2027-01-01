#ifndef CB_SANDBOX_SCENEBINDINGS_HPP
#define CB_SANDBOX_SCENEBINDINGS_HPP

#include "CylinderBank/vulkan/memory/Buffer.hpp"

#include <vulkan/vulkan_raii.hpp>

#include <array>
#include <type_traits>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace cb::vulkan
{

class LogicalDevice;
class MemoryAllocator;

} // namespace cb::vulkan

namespace cb::sandbox
{

struct alignas(16U) FrameUniforms final
{
    std::array<float, 4U> tint;
};

struct alignas(16U) DrawConstants final
{
    std::array<float, 4U> offset;
    std::array<float, 4U> tint;
};

static_assert(sizeof(FrameUniforms) == 16U);
static_assert(offsetof(FrameUniforms, tint) == 0U);

static_assert(sizeof(DrawConstants) == 32U);
static_assert(offsetof(DrawConstants, offset) == 0U);
static_assert(offsetof(DrawConstants, tint) == 16U);

static_assert(std::is_trivially_copyable_v<FrameUniforms>);
static_assert(std::is_trivially_copyable_v<DrawConstants>);

class SceneBindings final
{
public:
    SceneBindings(cb::vulkan::LogicalDevice const &logical_device,
                  cb::vulkan::MemoryAllocator const &allocator,
                  std::uint32_t frames_in_flight);

    SceneBindings(cb::vulkan::LogicalDevice const &&,
                  cb::vulkan::MemoryAllocator const &,
                  std::uint32_t) = delete;

    SceneBindings(cb::vulkan::LogicalDevice const &,
                  cb::vulkan::MemoryAllocator const &&,
                  std::uint32_t) = delete;

    SceneBindings(SceneBindings const &) = delete;
    SceneBindings(SceneBindings &&) = delete;
    SceneBindings &operator=(SceneBindings const &) = delete;
    SceneBindings &operator=(SceneBindings &&) = delete;

    // Caller must ensure no conflicting GPU access to the written range is
    // pending
    void update_frame(std::uint32_t slot, FrameUniforms const &uniforms) const;

    [[nodiscard]]
    vk::DescriptorSetLayout set_layout() const noexcept
    {
        return *_set_layout;
    }

    [[nodiscard]]
    vk::DescriptorSet descriptor_set(std::uint32_t const slot) const
    {
        return *_descriptor_sets.at(slot);
    }

    [[nodiscard]]
    vk::Buffer uniform_buffer_handle(std::uint32_t const slot) const
    {
        return _uniform_buffers.at(slot).handle();
    }

private:
    std::vector<cb::vulkan::Buffer> _uniform_buffers;
    vk::raii::DescriptorSetLayout _set_layout { nullptr };
    vk::raii::DescriptorPool _descriptor_pool { nullptr };
    vk::raii::DescriptorSets _descriptor_sets { nullptr };
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_SCENEBINDINGS_HPP