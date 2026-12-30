#include "MeshData.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace cb::sandbox
{

// ================================================================================================
MeshData make_plane()
{
    constexpr float h = 0.5f;

    return {
        .vertices = {
            { .position =  { -h, -h, h }, .color = { 0.75f, 0.00f, 0.00f }},
            { .position =  {  h, -h, h }, .color = { 0.00f, 0.75f, 0.00f }},
            { .position =  {  h,  h, h }, .color = { 0.00f, 0.00f, 0.75f }},
            { .position =  { -h,  h, h }, .color = { 0.25f, 0.25f, 0.25f }},
        },

        // counter-clockwise
        .indices = {
            0U, 1U, 2U,
            2U, 3U, 0U,
        },
    };
}

// ================================================================================================
[[nodiscard]]
MeshData make_cube()
{
    constexpr float h = 0.5f;
    return {
        .vertices = {
                // +X (red)
                { .position = {  h, -h, -h }, .color = { 1.0f, 0.0f, 0.0f } },
                { .position = {  h, -h,  h }, .color = { 1.0f, 0.0f, 0.0f } },
                { .position = {  h,  h,  h }, .color = { 1.0f, 0.0f, 0.0f } },
                { .position = {  h,  h, -h }, .color = { 1.0f, 0.0f, 0.0f } },

                // -X (cyan)
                { .position = { -h, -h,  h }, .color = { 0.0f, 1.0f, 1.0f } },
                { .position = { -h, -h, -h }, .color = { 0.0f, 1.0f, 1.0f } },
                { .position = { -h,  h, -h }, .color = { 0.0f, 1.0f, 1.0f } },
                { .position = { -h,  h,  h }, .color = { 0.0f, 1.0f, 1.0f } },

                // +Y (green)
                { .position = { -h,  h, -h }, .color = { 0.0f, 1.0f, 0.0f } },
                { .position = {  h,  h, -h }, .color = { 0.0f, 1.0f, 0.0f } },
                { .position = {  h,  h,  h }, .color = { 0.0f, 1.0f, 0.0f } },
                { .position = { -h,  h,  h }, .color = { 0.0f, 1.0f, 0.0f } },

                // -Y (magenta)
                { .position = { -h, -h,  h }, .color = { 1.0f, 0.0f, 1.0f } },
                { .position = {  h, -h,  h }, .color = { 1.0f, 0.0f, 1.0f } },
                { .position = {  h, -h, -h }, .color = { 1.0f, 0.0f, 1.0f } },
                { .position = { -h, -h, -h }, .color = { 1.0f, 0.0f, 1.0f } },

                // +Z (blue)
                { .position = {  h, -h,  h }, .color = { 0.0f, 0.0f, 1.0f } },
                { .position = { -h, -h,  h }, .color = { 0.0f, 0.0f, 1.0f } },
                { .position = { -h,  h,  h }, .color = { 0.0f, 0.0f, 1.0f } },
                { .position = {  h,  h,  h }, .color = { 0.0f, 0.0f, 1.0f } },

                // -Z (yellow)
                { .position = { -h, -h, -h }, .color = { 1.0f, 1.0f, 0.0f } },
                { .position = {  h, -h, -h }, .color = { 1.0f, 1.0f, 0.0f } },
                { .position = {  h,  h, -h }, .color = { 1.0f, 1.0f, 0.0f } },
                { .position = { -h,  h, -h }, .color = { 1.0f, 1.0f, 0.0f } },
            },

            .indices = {
                0U,  2U,  1U,    2U,  0U,  3U, // +X
                4U,  6U,  5U,    6U,  4U,  7U, // -X
                8U, 10U,  9U,   10U,  8U, 11U, // +Y
               12U, 14U, 13U,   14U, 12U, 15U, // -Y
               16U, 18U, 17U,   18U, 16U, 19U, // +Z
               20U, 22U, 21U,   22U, 20U, 23U, // -Z
           },
       };
}

// ================================================================================================
void validate_mesh(MeshData const &mesh)
{
    if(mesh.vertices.empty() || mesh.indices.empty())
    {
        throw std::invalid_argument("Mesh cannot be empty.");
    }

    if(std::ranges::max(mesh.indices) >= mesh.vertices.size())
    {
        throw std::invalid_argument("Max index exceeds range of vertices.");
    }

    if(mesh.indices.size() % 3U)
    {
        throw std::invalid_argument("Mesh has incomplete triangle list.");
    }

    auto const is_finite = [](float const component)
    {
        return std::isfinite(component);
    };

    auto const is_valid_vertex = [&](Vertex const &vertex)
    {
        return std::ranges::all_of(vertex.position, is_finite)
            && std::ranges::all_of(vertex.color, is_finite);
    };

    if(!std::ranges::all_of(mesh.vertices, is_valid_vertex))
    {
        throw std::invalid_argument { "All vertex components must be finite." };
    }
}

} // namespace sandbox