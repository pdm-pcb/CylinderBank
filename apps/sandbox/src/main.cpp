#include "CylinderBank/vulkan/Instance.hpp"
#include "CylinderBank/vulkan/validation.hpp"
#include "Diagnostics.hpp"
#include "Presentation.hpp"
#include "SDLVideo.hpp"
#include "SceneRenderer.hpp"
#include "WindowLifecycle.hpp"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_main.h>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string_view>

int main(int argc, char *argv[])
{
    using namespace cb::sandbox;

    bool const smoke_test = (argc == 2) && (std::string_view { argv[1] } == "--smoke-test");
    if(argc > 1 && !smoke_test)
    {
        std::cerr << "Usage: " << argv[0] << " [--smoke-test]\n";
        return EXIT_FAILURE;
    }

    if(smoke_test && !smoke_test_supported())
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION, "Smoke test requested but not supported.");
        return EXIT_FAILURE;
    }

#if defined(CB_ANDROID_REQUIRE_VALIDATION)
    constexpr bool require_packaged_validation = true;
#else
    constexpr bool require_packaged_validation = false;
#endif

    bool const require_validation = smoke_test || require_packaged_validation;
    auto exit_code = EXIT_SUCCESS;
    Diagnostics diagnostics;

    try
    {
        configure_platform();
        SDLVideo const video;
        auto const window = create_window();
        WindowLifecycle lifecycle { *window };
        auto const required_extensions = get_window_instance_extensions();

        cb::vulkan::Instance const instance {
            {
                .extensions = required_extensions,
                .validation = require_validation ? cb::vulkan::ValidationMode::Required
                                                 : cb::vulkan::ValidationMode::Preferred,
                .synchronization_validation = require_packaged_validation,
                .diagnostics = diagnostics.collector(),
            },
        };

        ::SDL_Log("CylinderBank Sandbox started");
        log_api_version("Instance", instance.api_version());
        ::SDL_Log("Vulkan validation: %s", instance.validation_enabled() ? "enabled" : "disabled");
        diagnostics.flush();

        // Application-lifetime assets, outside both surface and device scopes.
        auto const shaders = load_scene_shaders();
        run_presentation(lifecycle,
                         required_extensions,
                         instance,
                         shaders,
                         diagnostics,
                         smoke_test);
    }
    catch(std::exception const &ex)
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION, "%s", ex.what());
        exit_code = EXIT_FAILURE;
    }
    catch(...)
    {
        ::SDL_LogError(::SDL_LOG_CATEGORY_APPLICATION, "Unknown fatal exception");
        exit_code = EXIT_FAILURE;
    }

    return diagnostics.finish(exit_code, require_validation);
}
