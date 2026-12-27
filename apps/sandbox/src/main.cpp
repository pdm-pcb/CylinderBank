#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/pipelines/GraphicsPipeline.hpp"
#include "CylinderBank/vulkan/pipelines/PipelineLayout.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"
#include "CylinderBank/vulkan/presentation/present_frame.hpp"
#include "CylinderBank/vulkan/shaders/ShaderModule.hpp"
#include "CylinderBank/vulkan/shaders/spirv.hpp"
#include "SDLVideo.hpp"

#include <SDL3/SDL_main.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_log.h>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <array>
#include <optional>

namespace
{
constexpr std::size_t frames_in_flight = 2U;
using FrameSlots = std::array<cb::vulkan::PresentationFrame, frames_in_flight>;

#ifndef __ANDROID__
// ================================================================================================
[[nodiscard]]
std::filesystem::path triangle_shader_directory()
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

    return path_str / "shaders" / "triangle";
}
#endif // __ANDROID__

// ================================================================================================
[[nodiscard]]
std::vector<std::uint32_t> load_triangle_shader(
    std::string const &filename)
{
#if defined(__ANDROID__)
    auto const asset = std::string { "shaders/triangle/" } + filename;

    std::size_t size = 0U;

    std::unique_ptr<void, decltype(&::SDL_free)> data {
        ::SDL_LoadFile(asset.c_str(), &size),
        &::SDL_free
    };

    if(!data)
    {
        throw std::runtime_error {
            "Failed to load " + asset + ": " + ::SDL_GetError()
        };
    }

    if(size < 5U * sizeof(std::uint32_t)
       || size % sizeof(std::uint32_t) != 0U)
    {
        throw std::invalid_argument {
            "Invalid SPIR-V asset size: " + asset
        };
    }

    std::vector<std::uint32_t> words(size / sizeof(std::uint32_t));

    std::memcpy(words.data(), data.get(), size);

    cb::vulkan::validate_spirv_header(words);

    return words;
#else
    return cb::vulkan::load_spirv(
        triangle_shader_directory() / filename
    );
#endif
}

// ================================================================================================
void finish_presentable_generation(cb::vulkan::LogicalDevice const &logical_device,
                                   FrameSlots &frames)
{
    logical_device.native().waitIdle();
    for(auto &frame : frames)
    {
        cb::vulkan::recycle_frame(logical_device, frame);
    }
}

// ================================================================================================
void record_triangle(vk::CommandBuffer const cmd,
                     vk::ImageView const view,
                     vk::Extent2D const extent,
                     vk::Pipeline const pipeline)
{
    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = view,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
            vk::ClearColorValue { std::array { 0.0f, 0.0f, 0.0f, 1.0f } },
        },
    };

    vk::RenderingInfo const rendering_info {
        .renderArea = {
            .offset = { .x = 0, .y = 0 },
            .extent = extent,
        },
        .layerCount = 1U,
        .colorAttachmentCount = 1U,
        .pColorAttachments = &color_attachment,
    };

    vk::Viewport const viewport {
        .x = 0.0f,
        .y = static_cast<float>(extent.height),
        .width = static_cast<float>(extent.width),
        .height = -static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };

    vk::Rect2D const scissor {
        .offset = { .x = 0, .y = 0 },
        .extent = extent,
    };

    cmd.beginRendering(rendering_info);
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline);
    cmd.setViewport(0U, viewport);
    cmd.setScissor(0U, scissor);
    cmd.draw(3U,1U,0U,0U);
    cmd.endRendering();
}

// ================================================================================================
[[nodiscard]]
bool poll_quit_requested(::SDL_Window &window)
{
    auto const window_id = ::SDL_GetWindowID(&window);

    ::SDL_Event event { };

    while(::SDL_PollEvent(&event))
    {
        if(event.type == ::SDL_EVENT_QUIT
           || (event.type == ::SDL_EVENT_WINDOW_CLOSE_REQUESTED
               && event.window.windowID == window_id))
        {
            return true;
        }
    }

    return false;
}

// ================================================================================================
template <typename Recorder>
void run_smoke_test(::SDL_Window *window,
                    cb::vulkan::RequestedExtensions const &required_extensions,
                    cb::vulkan::Instance const &instance,
                    vk::raii::SurfaceKHR const &surface,
                    cb::vulkan::PhysicalDevice const &physical_device,
                    cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::Swapchain const &swapchain,
                    FrameSlots &frames,
                    Recorder const &recorder_fn)
{
    auto const require = [](bool const condition, std::string_view const message)
    {
        if(!condition)
        {
            throw std::runtime_error { "Smoke test failed: " + std::string { message } };
        }
    };

    // Window and surface validity
    require(window != nullptr, "Invalid SDL window");
    require(::SDL_GetWindowID(window) != 0U, "Invalid SDL window ID");

    require(static_cast<bool>(*instance.native()), "Invalid Vulkan instance");
    require(static_cast<bool>(*surface), "Invalid Vulkan surface");

    // Instance extensions
    for(auto const &extension : required_extensions.required)
    {
        require(std::ranges::contains(instance.enabled_extensions(), extension),
                "Missing required instance extension: " + extension);
    }

    // Physical device and plan
    require(static_cast<bool>(*physical_device.native()), "Invalid physical device");

    auto const &plan = physical_device.plan();

    require(plan.present_queue_family_index.has_value(), "Missing presentation queue family");

    auto const graphics_index = plan.graphics_queue_family_index;
    auto const present_index = *plan.present_queue_family_index;

    // Independently query the selected device's queue capabilities
    auto const families = physical_device.native().getQueueFamilyProperties();

    require(graphics_index < families.size(), "Invalid graphics queue family index");
    require(present_index < families.size(), "Invalid presentation queue family index");

    require(families[graphics_index].queueCount > 0U, "Graphics queue family contains no queues");

    require(families[present_index].queueCount > 0U,
            "Presentation queue family contains no queues");

    require(static_cast<bool>(families[graphics_index].queueFlags & vk::QueueFlagBits::eGraphics),
            "Selected graphics queue family does not support graphics");

    require(physical_device.native().getSurfaceSupportKHR(present_index, *surface) == vk::True,
            "Selected presentation queue family does not support the surface");

    // Device extensions
    require(std::ranges::contains(plan.extensions, VK_KHR_SWAPCHAIN_EXTENSION_NAME),
            "Missing swapchain device extension");

    // Logical device and queues
    require(static_cast<bool>(*logical_device.native()), "Invalid logical device");

    require(logical_device.graphics_queue_family_index() == graphics_index,
            "Logical device graphics queue family does not match plan");

    require(logical_device.present_queue_family_index() == plan.present_queue_family_index,
            "Logical device presentation queue family does not match plan");

    require(static_cast<bool>(*logical_device.graphics_queue()), "Invalid graphics queue");

    auto const &present_queue = logical_device.present_queue();

    require(present_queue.has_value(), "Missing presentation queue");

    require(static_cast<bool>(**present_queue), "Invalid presentation queue");

    // Both roles should refer to the same native queue when sharing a family.
    if(graphics_index == present_index)
    {
        require(*logical_device.graphics_queue() == **present_queue,
                "Combined queue family roles refer to different queues");
    }

    // Surface compatibility
    require(!physical_device.native().getSurfaceFormatsKHR(*surface).empty(),
            "No supported surface formats");

    require(!physical_device.native().getSurfacePresentModesKHR(*surface).empty(),
            "No supported presentation modes");

    // Swapchain suitability
    require(swapchain.native() != nullptr, "Invalid swapchain");

    require(swapchain.config().extent.width > 0U && swapchain.config().extent.height > 0U,
            "Swapchain extent must be nonzero");

    require(swapchain.config().min_image_count <= swapchain.image_count(),
            "Swapchain must support minimum image count");

    for(auto i = 0U; i < swapchain.image_count(); ++i)
    {
        require(swapchain.image(i).image != nullptr, "Invalid swapchain image");
        require(swapchain.image(i).view != nullptr, "Invalid swapchain image view");
        require(swapchain.image(i).render_finished != nullptr,
                "Invalid swapchain image semaphore");
    }

    require(swapchain.image_count() > 0U, "Swapchain contains no images");

    require(swapchain.config().surface_format.format != vk::Format::eUndefined,
            "Invalid swapchain format");

    std::array<std::size_t, frames_in_flight> presented_per_slot { };

    auto constexpr frame_count = 32U;
    auto presented_count = 0U;

    try
    {
        auto constexpr max_attempts = 128U;
        std::size_t frame_index = 0U;

        for(auto i = 0U; i < max_attempts && presented_count < frame_count; ++i)
        {
            auto const result = present_frame(logical_device,
                                              swapchain,
                                              frames[frame_index],
                                              recorder_fn);

            require(!::poll_quit_requested(*window),
                    "Window closed before smoke test completed");
            if(result == cb::vulkan::FrameResult::Presented)
            {
                ++presented_count;
                ++presented_per_slot[frame_index];
                frame_index = (frame_index + 1U) % frames.size();
            }
            else if(result != cb::vulkan::FrameResult::TryAgain)
            {
                break;
            }
        }
    }
    catch(...)
    {
        try
        {
            logical_device.native().waitIdle();
        }
        catch(std::exception const &ex)
        {
            std::cerr << "Device wait idle failed: " << ex.what() << std::endl;
        }

        throw;
    }

    ::finish_presentable_generation(logical_device, frames);

    require(presented_count == frame_count, "Failed to present all smoke test frames");
    require(presented_per_slot[0] == frame_count/2, "Failed to utilize frame slot zero");
    require(presented_per_slot[1] == frame_count/2, "Failed to utilize frame slot one");
}

// ================================================================================================
[[nodiscard]]
std::optional<vk::Extent2D> wait_drawable_extent(::SDL_Window &window)
{
    while(!poll_quit_requested(window))
    {
        auto const extent = cb::sandbox::get_window_pixel_extent(window);

        bool const minimized = (::SDL_GetWindowFlags(&window) & SDL_WINDOW_MINIMIZED) != 0U;

        if(!minimized && extent.width > 0U && extent.height > 0U)
        {
            return extent;
        }

        ::SDL_WaitEventTimeout(nullptr, 50);
    }

    return std::nullopt;
}

// ================================================================================================
enum class EventLoopResult : std::uint8_t
{
    Quit,
    RecreateSwapchain,
};

template <typename Recorder>
[[nodiscard]]
EventLoopResult run_event_loop(::SDL_Window &window,
                               cb::vulkan::LogicalDevice const &logical_device,
                               cb::vulkan::Swapchain const &swapchain,
                               vk::Extent2D const &requested_extent,
                               FrameSlots &frames,
                               Recorder const &recorder_fn)
{
    auto loop_result = EventLoopResult::Quit;

    try
    {
        std::size_t frame_index = 0U;

        while(true)
        {
            if(::poll_quit_requested(window))
            {
                break;
            }

            auto const current_extent = cb::sandbox::get_window_pixel_extent(window);
            if(current_extent != requested_extent
                || current_extent.width == 0U
                || current_extent.height == 0U
                || (::SDL_GetWindowFlags(&window) & SDL_WINDOW_MINIMIZED))
            {
                loop_result = EventLoopResult::RecreateSwapchain;
                break;
            }

            auto const present_result = present_frame(logical_device,
                                                      swapchain,
                                                      frames[frame_index],
                                                      recorder_fn);

            if(present_result == cb::vulkan::FrameResult::OutOfDate)
            {
                loop_result = EventLoopResult::RecreateSwapchain;
                break;
            }

            if(present_result == cb::vulkan::FrameResult::Presented
               || present_result == cb::vulkan::FrameResult::PresentedSuboptimal)
            {
                frame_index = (frame_index + 1U) % frames.size();
            }
        }
    }
    catch(...)
    {
        try
        {
            logical_device.native().waitIdle();
        }
        catch(std::exception const &ex)
        {
            std::cerr << "Device wait idle failed: " << ex.what() << std::endl;
        }

        throw;
    }

    ::finish_presentable_generation(logical_device, frames);

    return loop_result;
}

// ================================================================================================
[[nodiscard]]
cb::vulkan::GraphicsPipeline
make_triangle_pipeline(cb::vulkan::LogicalDevice const &logical_device,
                       cb::vulkan::PipelineLayout const &layout,
                       vk::Format const color_format)
{
    using namespace cb::vulkan;

    auto const vertex_code   = load_triangle_shader( "01triangle.vert.spv");
    auto const fragment_code = load_triangle_shader("01triangle.frag.spv");

    ShaderModule const vertex   { logical_device, vertex_code };
    ShaderModule const fragment { logical_device, fragment_code };

    return GraphicsPipeline {
        logical_device,
        {
            .layout          = layout.handle(),
            .vertex_shader   = vertex.handle(),
            .fragment_shader = fragment.handle(),
            .color_format    = color_format,
        },
    };
}

} // namespace

// ================================================================================================
int main(int argc, char *argv[])
{
    bool const smoke_test = (argc == 2) && (std::string_view { argv[1] } == "--smoke-test");

    if(argc > 1 && !smoke_test)
    {
        std::cerr << "Usage: " << argv[0] << " [--smoke-test]\n";
        return EXIT_FAILURE;
    }

    auto exit_code = EXIT_SUCCESS;
    auto const diagnostics = std::make_shared<cb::vulkan::DiagCollector>();

    try
    {
        cb::sandbox::SDLVideo const video;

        auto const window  = cb::sandbox::create_window();
        auto const required_extensions = cb::sandbox::get_window_instance_extensions();

#if defined(CB_ANDROID_REQUIRE_VALIDATION)
        constexpr bool require_packaged_validation = true;
#else
        constexpr bool require_packaged_validation = false;
#endif

        auto const require_validation = smoke_test || require_packaged_validation;

        cb::vulkan::Instance const instance {
            {
                .extensions = required_extensions,
                .validation = require_validation
                    ? cb::vulkan::ValidationMode::Required
                    : cb::vulkan::ValidationMode::Preferred,
                .synchronization_validation = require_packaged_validation,
                .diagnostics = diagnostics,
            },
        };

        ::SDL_Log("Vulkan validation: %s",
                  instance.validation_enabled() ? "enabled" : "disabled");

        for(auto const &message : diagnostics->snapshot())
        {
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

        auto const surface = cb::sandbox::create_surface(instance, *window);

        cb::vulkan::PhysicalDevice const physical_device { instance, { }, &surface };

        if(!physical_device.rejections().empty())
        {
            std::cout << "Rejected physical devices:\n";
            for(auto const &reject : physical_device.rejections())
            {
                std::cout << "    " << reject.name << "\n";
            }
        }

        std::cout << "Selected " << physical_device.name() << "\n";

        cb::vulkan::LogicalDevice  const logical_device  { physical_device };
        cb::vulkan::PipelineLayout const pipeline_layout { logical_device };
        std::optional<cb::vulkan::GraphicsPipeline> pipeline;
        vk::SurfaceFormatKHR pipeline_format;

        FrameSlots frames {
            cb::vulkan::PresentationFrame { logical_device },
            cb::vulkan::PresentationFrame { logical_device },
        };

        std::uint32_t completed_generations = 0U;
        std::uint32_t constexpr required_generations = 2U;

        ::SDL_ShowWindow(&(*window));

        while(auto const requested_extent = ::wait_drawable_extent(*window))
        {
            std::optional<cb::vulkan::Swapchain> swapchain;
            try
            {
                swapchain.emplace(logical_device, surface, *requested_extent);
            }
            catch(cb::vulkan::SwapchainExtentUnavailable const &)
            {
                ::SDL_WaitEventTimeout(nullptr, 50);
                continue;
            }

            auto const surface_format = swapchain->config().surface_format;
            if(!pipeline || pipeline_format != surface_format)
            {
                pipeline_format = surface_format;
                pipeline = ::make_triangle_pipeline(logical_device,
                                                    pipeline_layout,
                                                    pipeline_format.format);
            }

            auto const recorder_fn = [&pipeline](vk::CommandBuffer const cmd,
                                                 vk::ImageView const view,
                                                 vk::Extent2D const extent)
            {
                ::record_triangle(cmd, view, extent, pipeline->handle());
            };

            if(smoke_test)
            {
                ::run_smoke_test(window.get(),
                                 required_extensions,
                                 instance,
                                 surface,
                                 physical_device,
                                 logical_device,
                                 *swapchain,
                                 frames,
                                 recorder_fn);

                ++completed_generations;
                if(completed_generations == required_generations)
                {
                    break;
                }
            }
            else
            {
                auto const loop_result = ::run_event_loop(*window,
                                                          logical_device,
                                                          *swapchain,
                                                          *requested_extent,
                                                          frames,
                                                          recorder_fn);

                if(loop_result == ::EventLoopResult::Quit)
                {
                    break;
                }
            }
        }

        if(smoke_test && completed_generations != required_generations)
        {
            throw std::runtime_error {
                "Smoke test failed to complete all swapchain generations."
            };
        }
    }
    catch(std::exception const &ex)
    {
        std::cerr << ex.what() << '\n';
        exit_code = EXIT_FAILURE;
    }

    for(auto const &message : diagnostics->snapshot())
    {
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

    auto const dropped_count = diagnostics->dropped_messages_count();
    if(dropped_count != 0U)
    {
        ::SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                       "Diagnostics dropped %zu messages.",
                       dropped_count);
    }

    if(smoke_test && (diagnostics->has_errors()
                      || diagnostics->has_warnings()
                      || dropped_count != 0U))
    {
        exit_code = EXIT_FAILURE;
    }

    return exit_code;
}