#ifndef CYLINDERBANK_VULKAN_INSTANCE_HPP
#define CYLINDERBANK_VULKAN_INSTANCE_HPP

#include "CylinderBank/vulkan/DiagCollector.hpp"
#include "CylinderBank/vulkan/RequestedExtensions.hpp"
#include "CylinderBank/vulkan/validation.hpp"

#include <vulkan/vulkan_raii.hpp>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace cb::vulkan
{

class Instance final
{
public:
    struct Config final
    {
        std::string app_name { "CylinderBank Application" };
        std::uint32_t app_version { vk::makeApiVersion(0U, 0U, 0U, 0U) };
        std::uint32_t api_version { vk::ApiVersion14 };
        RequestedExtensions extensions { };

        ValidationMode validation { ValidationMode::Disabled };
        bool synchronization_validation { false };

        std::shared_ptr<DiagCollector> diagnostics { nullptr };
    };

    explicit Instance(Config const &config);
    Instance();

    ~Instance() noexcept = default;

    Instance(Instance const &) = delete;
    Instance(Instance &&)      = delete;

    Instance & operator=(Instance const &) = delete;
    Instance & operator=(Instance &&)      = delete;

    [[nodiscard]] auto const & native() const noexcept
    {
        return _instance;
    }

    [[nodiscard]] auto api_version() const noexcept
    {
        return _api_version;
    }

    [[nodiscard]] auto & enabled_extensions() const noexcept
    {
        return _enabled_extensions;
    }

    [[nodiscard]] auto validation_enabled() const noexcept
    {
        return _validation_enabled;
    }

private:
    vk::raii::Context                _context         { };
    std::shared_ptr<DiagCollector>   _diagnostics     { nullptr };
    vk::raii::Instance               _instance        { nullptr };
    vk::raii::DebugUtilsMessengerEXT _debug_messenger { nullptr };

    std::uint32_t _api_version { 0U };
    bool _validation_enabled { false };
    std::vector<std::string> _enabled_extensions { };

    void _negotiate_api_version(std::uint32_t requested_version);
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_INSTANCE_HPP