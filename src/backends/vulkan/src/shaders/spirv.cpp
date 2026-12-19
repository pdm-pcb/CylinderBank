#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include <fstream>
#include <stdexcept>
#include <utility>

namespace cb::vulkan
{

// =================================================================================================
[[nodiscard]]
std::vector<std::uint32_t> load_spirv(std::filesystem::path const &path)
{
    std::ifstream file { path, std::ios::binary | std::ios::ate };

    if(!file)
    {
        throw std::runtime_error { "Failed to open SPIR-V file: " + path.string() };
    }

    auto const byte_count = static_cast<std::streamoff>(file.tellg());

    if(byte_count < 0
        || !std::in_range<std::size_t>(byte_count)
        || !std::in_range<std::streamsize>(byte_count))
    {
        throw std::runtime_error { "Failed to determine SPIR-V file size: " + path.string() };
    }

    auto const size = static_cast<std::size_t>(byte_count);

    if(size < 5U * sizeof(std::uint32_t) || size % sizeof(std::uint32_t) != 0U)
    {
        throw std::invalid_argument { "Invalid SPIR-V file size: " + path.string() };
    }

    std::vector<std::uint32_t> words(size / sizeof(std::uint32_t));

    file.seekg(0, std::ios::beg);

    if(!file.read(reinterpret_cast<char *>(words.data()), static_cast<std::streamsize>(size)))
    {
        throw std::runtime_error { "Failed to read SPIR-V file: " + path.string() };
    }

    validate_spirv_header(words);

    return words;
}

} // namespace cb::vulkan