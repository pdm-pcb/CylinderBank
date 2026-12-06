#ifndef CYLINDERBANK_VULKAN_INSTANCE_HPP
#define CYLINDERBANK_VULKAN_INSTANCE_HPP

#include <vulkan/vulkan_raii.hpp>

namespace cb::vulkan
{

class Instance final
{
public:
    Instance();
    ~Instance() = default;

    Instance(Instance const &) = delete;
    Instance(Instance &&)      = delete;

    Instance & operator=(Instance const &) = delete;
    Instance & operator=(Instance &&)      = delete;

    struct Config final
    {
        std::string app_name;
        std::uint32_t app_version { vk::makeVersion(1, 0, 0)};
        std::uint32_t api_version { vk::ApiVersion14 };
    };

    [[nodiscard]] auto const & native() const noexcept
    {
        return _instance;
    }

    [[nodiscard]] auto api_version() const noexcept
    {
        return _api_version;
    }

private:
    vk::raii::Context _context;
    vk::raii::Instance _instance { nullptr };

    std::uint32_t _api_version { 0U };
};

} // namespace cb::vulkan

#endif // CYLINDERBANK_VULKAN_INSTANCE_HPP