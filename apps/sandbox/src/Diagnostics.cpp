#include "Diagnostics.hpp"

#include <SDL3/SDL_log.h>

#include <cstdlib>

namespace cb::sandbox
{

void log_api_version(char const *label, std::uint32_t const version)
{
    ::SDL_Log("%s Vulkan %u.%u.%u",
              label,
              vk::apiVersionMajor(version),
              vk::apiVersionMinor(version),
              vk::apiVersionPatch(version));
}

void Diagnostics::flush()
{
    auto const messages = _collector->snapshot();

    for(; _reported_count < messages.size(); ++_reported_count)
    {
        auto const &message = messages[_reported_count];

        switch(message.severity)
        {
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eInfo:
            ::SDL_Log("[Info] %s: %s", message.id.c_str(), message.text.c_str());
            break;
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eWarning:
            ::SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION,
                          "%s: %s",
                          message.id.c_str(),
                          message.text.c_str());
            break;
        case vk::DebugUtilsMessageSeverityFlagBitsEXT::eError:
            ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                           "%s: %s",
                           message.id.c_str(),
                           message.text.c_str());
            break;
        default:
            break;
        }
    }
}

int Diagnostics::finish(int exit_code, bool const require_validation)
{
    // Call after all Vulkan objects have been destroyed.
    flush();

    auto const dropped_count = _collector->dropped_messages_count();
    auto const has_errors = _collector->has_errors();
    auto const has_warnings = _collector->has_warnings();

    if(dropped_count != 0U)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                       "Diagnostics dropped %zu messages.",
                       dropped_count);
    }

    if(require_validation && (has_errors || has_warnings || dropped_count != 0U))
    {
        exit_code = EXIT_FAILURE;
    }

    ::SDL_Log("CylinderBank Sandbox exiting (code=%d, warnings=%s, errors=%s, dropped=%zu)",
              exit_code,
              has_warnings ? "yes" : "no",
              has_errors ? "yes" : "no",
              dropped_count);

    return exit_code;
}

} // namespace cb::sandbox
