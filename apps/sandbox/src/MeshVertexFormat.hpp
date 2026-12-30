#ifndef CB_SANDBOX_MESHVERTEXFORMAT_HPP
#define CB_SANDBOX_MESHVERTEXFORMAT_HPP

#include "MeshData.hpp"

#include <array>
#include <cstddef>
#include <cstdint>

#include <vulkan/vulkan.hpp>

namespace cb::sandbox
{

std::array constexpr vertex_bindings {
    vk::VertexInputBindingDescription {
        .binding = 0U,
        .stride = static_cast<std::uint32_t>(sizeof(Vertex)),
        .inputRate = vk::VertexInputRate::eVertex,
    },
};

std::array constexpr vertex_attributes {
    vk::VertexInputAttributeDescription {
        .location = 0U,
        .binding = 0U,
        .format = vk::Format::eR32G32B32Sfloat,
        .offset = static_cast<std::uint32_t>(
            offsetof(Vertex, position)
        ),
    },
    vk::VertexInputAttributeDescription {
        .location = 1U,
        .binding = 0U,
        .format = vk::Format::eR32G32B32Sfloat,
        .offset = static_cast<std::uint32_t>(
            offsetof(Vertex, color)
        ),
    },
};

} // namespace cb::sandbox

#endif // CB_SANDBOX_MESHVERTEXFORMAT_HPP