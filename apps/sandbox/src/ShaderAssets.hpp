#ifndef CB_SANDBOX_SHADERASSETS_HPP
#define CB_SANDBOX_SHADERASSETS_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace cb::sandbox
{

[[nodiscard]]
std::vector<std::uint32_t> load_shader_asset(std::string const &relative_path);

} // namespace cb::sandbox

#endif // CB_SANDBOX_SHADERASSETS_HPP
