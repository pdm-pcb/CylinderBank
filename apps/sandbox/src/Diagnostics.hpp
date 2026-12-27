#ifndef CB_SANDBOX_DIAGNOSTICS_HPP
#define CB_SANDBOX_DIAGNOSTICS_HPP

#include "CylinderBank/vulkan/DiagCollector.hpp"

#include <cstddef>
#include <cstdint>
#include <memory>

namespace cb::sandbox
{

class Diagnostics final
{
public:
    Diagnostics() = default;
    Diagnostics(Diagnostics const &) = delete;
    Diagnostics &operator=(Diagnostics const &) = delete;

    [[nodiscard]] auto const &collector() const noexcept
    {
        return _collector;
    }

    void flush();
    [[nodiscard]] int finish(int exit_code, bool require_validation);

private:
    std::shared_ptr<cb::vulkan::DiagCollector> _collector {
        std::make_shared<cb::vulkan::DiagCollector>()
    };
    std::size_t _reported_count { 0U };
};

void log_api_version(char const *label, std::uint32_t version);

} // namespace cb::sandbox

#endif // CB_SANDBOX_DIAGNOSTICS_HPP
