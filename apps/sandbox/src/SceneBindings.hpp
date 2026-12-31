#ifndef CB_SANDBOX_SCENEBINDINGS_HPP
#define CB_SANDBOX_SCENEBINDINGS_HPP

#include <array>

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

} // namespace cb::sandbox

#endif // CB_SANDBOX_SCENEBINDINGS_HPP