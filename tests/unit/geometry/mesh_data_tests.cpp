#include "MeshData.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>

namespace cb::sandbox
{

// Establishes deterministic generator output
TEST(MeshDataTests, QuadHasExpectedVertexAndIndexCounts)
{
    auto const plane = make_plane();

    EXPECT_EQ(plane.vertices.size(), 4U);
    EXPECT_EQ(plane.indices.size(), 6U);
}

// Verifies geometry conventions independently of backend
TEST(MeshData, BoxHasExpectedBounds)
{
    auto const cube = make_cube();

    ASSERT_FALSE(cube.vertices.empty());

    for(std::size_t axis = 0U; axis < 3U; ++axis)
    {
        auto const [min_it,
                    max_it] =
            std::ranges::minmax_element(
                cube.vertices,
                {},
                [axis](Vertex const &vertex)
                {
                    return vertex.position[axis];
                }
            );

        EXPECT_EQ(min_it->position[axis], -0.5f);
        EXPECT_EQ(max_it->position[axis],  0.5f);
    }
}

// Check before enabling backface culling
TEST(MeshDataTests, BoxFacesWindOutward)
{
    auto const cube = make_cube();

    std::array<std::array<float, 3U>, 6U> const expected_normals =
    {{
        {{ +1.0f,  0.0f,  0.0f }},
        {{ -1.0f,  0.0f,  0.0f }},
        {{  0.0f, +1.0f,  0.0f }},
        {{  0.0f, -1.0f,  0.0f }},
        {{  0.0f,  0.0f, +1.0f }},
        {{  0.0f,  0.0f, -1.0f }},
    }};

    ASSERT_EQ(cube.indices.size(), expected_normals.size() * 6U);

    for(std::size_t i = 0U; i < cube.indices.size(); i += 3U)
    {
        ASSERT_LT(cube.indices[i], cube.vertices.size());
        ASSERT_LT(cube.indices[i + 1U], cube.vertices.size());
        ASSERT_LT(cube.indices[i + 2U], cube.vertices.size());

        auto const &point_a = cube.vertices[cube.indices[i]].position;
        auto const &point_b = cube.vertices[cube.indices[i + 1U]].position;
        auto const &point_c = cube.vertices[cube.indices[i + 2U]].position;

        std::array<float, 3U> const vec_u = { {
            point_b[0] - point_a[0],
            point_b[1] - point_a[1],
            point_b[2] - point_a[2],
        } };
        std::array<float, 3U> const vec_v = { {
            point_c[0] - point_a[0],
            point_c[1] - point_a[1],
            point_c[2] - point_a[2],
        } };

        std::array<float, 3U> cross = {
            (vec_u[1] * vec_v[2]) - (vec_u[2] * vec_v[1]),
            (vec_u[2] * vec_v[0]) - (vec_u[0] * vec_v[2]),
            (vec_u[0] * vec_v[1]) - (vec_u[1] * vec_v[0])
        };

        float const magnitude = std::sqrt((cross[0] * cross[0])
                                          + (cross[1] * cross[1])
                                          + (cross[2] * cross[2]));

        ASSERT_GT(magnitude, std::numeric_limits<float>::epsilon());

        cross[0] /= magnitude;
        cross[1] /= magnitude;
        cross[2] /= magnitude;

        auto const &expected_normal = expected_normals[i / 6U];

        ASSERT_EQ(cross, expected_normal);
    }
}

// Avoids zero-size GPU allocations
TEST(MeshDataTests, RejectsEmptyMesh)
{
    auto plane_a = make_plane();
    auto plane_b = make_plane();

    plane_a.vertices.clear();
    plane_b.indices.clear();

    EXPECT_THROW(validate_mesh(plane_a), std::invalid_argument);
    EXPECT_THROW(validate_mesh(plane_b), std::invalid_argument);
}

// Prevents invalid vertex access
TEST(MeshDataTests, RejectsOutOfRangeIndex)
{
    auto plane = make_plane();
    plane.indices[2U] = static_cast<uint32_t>(plane.vertices.size());
    EXPECT_THROW(validate_mesh(plane), std::invalid_argument);
}

// Enforces the chosen topology
TEST(MeshDataTests, RejectsIncompleteTriangleList)
{
    auto cube = make_cube();
    cube.indices.pop_back();
    EXPECT_THROW(validate_mesh(cube), std::invalid_argument);

    cube.indices.pop_back();
    EXPECT_THROW(validate_mesh(cube), std::invalid_argument);
}

// Prevents nonsensical generated geometry
TEST(MeshDataTests, RejectsNonFiniteVertexComponents)
{
    auto plane = make_plane();
    plane.vertices[1U].position[0U] = std::numeric_limits<float>::infinity();
    EXPECT_THROW(validate_mesh(plane), std::invalid_argument);

    plane = make_plane();
    plane.vertices[0U].color[2U] = -std::numeric_limits<float>::infinity();
    EXPECT_THROW(validate_mesh(plane), std::invalid_argument);

    plane = make_plane();
    plane.vertices[2U].position[1U] = std::numeric_limits<float>::quiet_NaN();
    EXPECT_THROW(validate_mesh(plane), std::invalid_argument);
}

TEST(MeshDataTests, AcceptsValidProceduralMeshes)
{
    EXPECT_NO_THROW(validate_mesh(make_plane()));
    EXPECT_NO_THROW(validate_mesh(make_cube()));
}

} // namespace cb::sandbox