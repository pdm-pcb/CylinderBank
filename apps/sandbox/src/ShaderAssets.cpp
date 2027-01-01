#include "ShaderAssets.hpp"
#include "SceneRenderer.hpp"

#include "CylinderBank/vulkan/shaders/spirv.hpp"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_iostream.h>
#include <SDL3/SDL_stdinc.h>

#include <cstddef>
#include <cstring>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string_view>

namespace cb::sandbox
{

namespace
{
#ifndef __ANDROID__
// ================================================================================================
[[nodiscard]]
std::filesystem::path application_directory()
{
    auto const *base_path = ::SDL_GetBasePath();

    if(!base_path)
    {
        throw std::runtime_error {
            std::string { "Failed to locate application directory: " }
            + ::SDL_GetError()
        };
    }

    std::string_view const path_utf8 { base_path };

    std::filesystem::path const path_str {
        std::u8string(path_utf8.begin(), path_utf8.end())
    };

    return path_str;
}
#endif // __ANDROID__
} // namespace

// ================================================================================================
[[nodiscard]]
std::vector<std::uint32_t> load_shader_asset(std::string const &relative_path)
{
#if defined(__ANDROID__)
    std::size_t size = 0U;

    std::unique_ptr<void, decltype(&::SDL_free)> data {
        ::SDL_LoadFile(relative_path.c_str(), &size),
        &::SDL_free,
    };

    if(!data)
    {
        throw std::runtime_error { "Failed to load " + relative_path + ": " + ::SDL_GetError() };
    }

    if(size < 5U * sizeof(std::uint32_t) || size % sizeof(std::uint32_t) != 0U)
    {
        throw std::invalid_argument { "Invalid SPIR-V asset size: " + relative_path };
    }

    std::vector<std::uint32_t> words(size / sizeof(std::uint32_t));

    std::memcpy(words.data(), data.get(), size);

    cb::vulkan::validate_spirv_header(words);

    return words;
#else
    return cb::vulkan::load_spirv(application_directory() / relative_path);
#endif
}

// ================================================================================================
SceneShaders load_scene_shaders()
{
    return {
        .vertex = load_shader_asset("shaders/04scene.vert.spv"),
        .fragment = load_shader_asset("shaders/04scene.frag.spv"),
    };
}

} // namespace cb::sandbox
