#ifndef CB_SANDBOX_MESHDATA_HPP
#define CB_SANDBOX_MESHDATA_HPP

#include <array>
#include <vector>
#include <cstdint>
#include <type_traits>

namespace cb::sandbox
{

struct Vertex final
{
    std::array<float, 3U> position;
    std::array<float, 3U> color;
};

struct MeshData final
{
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

static_assert(std::is_standard_layout_v<Vertex>);
static_assert(std::is_trivially_copyable_v<Vertex>);
static_assert(sizeof(float) == 4U);

MeshData make_plane();
MeshData make_cube();
void validate_mesh(MeshData const &mesh);

} // namespace cb::sandbox

#endif // CB_SANDBOX_MESHDATA_HPP