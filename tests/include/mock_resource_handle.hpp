#ifndef CYLINDERBANK_MOCK_RESOURCE_HANDLE_HPP
#define CYLINDERBANK_MOCK_RESOURCE_HANDLE_HPP

#include <cstdint>
#include <type_traits>

namespace cb::vulkan
{

template <typename Handle>
[[nodiscard]]
Handle mock_resource_handle(std::uintptr_t value = 0xDEADBEEF) noexcept
{
    using Native = typename Handle::CType;

    if constexpr(std::is_pointer_v<Native>)
    {
        return Handle { reinterpret_cast<Native>(value) };
    }
    else
    {
        return Handle { static_cast<Native>(value) };
    }
}

} // namespace cb::vulkan

#endif // CYLINDERBANK_MOCK_RESOURCE_HANDLE_HPP