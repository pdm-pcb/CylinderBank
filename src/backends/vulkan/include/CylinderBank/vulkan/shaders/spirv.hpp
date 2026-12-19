#ifndef CYLINDERBANK_VULKAN_SHADERS_SPIRV_HPP
#define CYLINDERBANK_VULKAN_SHADERS_SPIRV_HPP

#include <cstdint>
#include <filesystem>
#include <span>
#include <vector>

namespace cb::vulkan
{

constexpr void validate_spirv_header(std::span<std::uint32_t const> const header)
{
    if(header.empty())
    {
        throw std::invalid_argument("Cannot validate empty SPIR-V header.");
    }

    if(header.front() != 0x07230203U)
    {
        throw std::invalid_argument("Invalid SPIR-V header magic number.");
    }

    if(header.size() < 5U)
    {
        throw std::invalid_argument("Cannot validate truncated SPIR-V header.");
    }
}

[[nodiscard]]
std::vector<std::uint32_t> load_spirv(std::filesystem::path const &path);

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_SHADERS_SPIRV_HPP