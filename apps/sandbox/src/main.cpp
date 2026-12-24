#include "CylinderBank/vulkan/devices/LogicalDevice.hpp"
#include "CylinderBank/vulkan/devices/PhysicalDevice.hpp"
#include "CylinderBank/vulkan/presentation/Swapchain.hpp"
#include "CylinderBank/vulkan/presentation/present_frame.hpp"
#include "SDLVideo.hpp"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{

// ================================================================================================
void record_clear(vk::CommandBuffer const cmd, vk::ImageView const view, vk::Extent2D const extent)
{
    vk::RenderingAttachmentInfo const color_attachment {
        .imageView = view,
        .imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
        .loadOp = vk::AttachmentLoadOp::eClear,
        .storeOp = vk::AttachmentStoreOp::eStore,
        .clearValue =
            vk::ClearValue {
            vk::ClearColorValue { std::array { 0.1f, 0.75f, 0.1f, 1.0f } },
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

    cmd.beginRendering(rendering_info);
    cmd.endRendering();
}

// ================================================================================================
void run_smoke_test(::SDL_Window *window,
                    cb::vulkan::RequestedExtensions const &required_extensions,
                    cb::vulkan::Instance const &instance,
                    vk::raii::SurfaceKHR const &surface,
                    cb::vulkan::PhysicalDevice const &physical_device,
                    cb::vulkan::LogicalDevice const &logical_device,
                    cb::vulkan::Swapchain const &swapchain)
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

    cb::vulkan::PresentationFrame frame { logical_device };

    auto constexpr frame_count = 16U;
    auto presented_count = 0U;

    for(auto i = 0U; i < frame_count; ++i)
    {
        auto const result = present_frame(logical_device, swapchain, frame, record_clear);

        if(result != cb::vulkan::FrameResult::Presented)
        {
            break;
        }

        ++presented_count;
    }

    logical_device.native().waitIdle();

    require(presented_count == frame_count, "Failed to present all smoke test frames");
}

// ================================================================================================
enum class EventLoopResult : std::uint8_t
{
    Quit,
    RecreateSwapchain,
};

[[nodiscard]]
EventLoopResult run_event_loop(::SDL_Window &window,
                               cb::vulkan::LogicalDevice const &logical_device,
                               cb::vulkan::Swapchain const &swapchain,
                               vk::Extent2D const &requested_extent)
{
    auto loop_result = EventLoopResult::Quit;
    auto const window_id = ::SDL_GetWindowID(&window);

    cb::vulkan::PresentationFrame frame { logical_device };

    while(true)
    {
        bool quit_requested = false;
        ::SDL_Event event { };

        while(::SDL_PollEvent(&event))
        {
            if(event.type == ::SDL_EVENT_QUIT
               || (event.type == ::SDL_EVENT_WINDOW_CLOSE_REQUESTED
                   && event.window.windowID == window_id))
            {
                quit_requested = true;
                break;
            }
        }

        if(quit_requested)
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

        auto const present_result = present_frame(logical_device, swapchain, frame, record_clear);

        if(present_result == cb::vulkan::FrameResult::PresentedSuboptimal
           || present_result == cb::vulkan::FrameResult::OutOfDate)
        {
            loop_result = EventLoopResult::RecreateSwapchain;
            break;
        }
    }

    logical_device.native().waitIdle();

    return loop_result;
}

} // namespace

// ================================================================================================
int main(int argc, char *argv[])
{
    bool const smoke_test = argc == 2 && std::string_view { argv[1] } == "--smoke-test";

    if(argc > 1 && !smoke_test)
    {
        std::cerr << "Usage: " << argv[0] << " [--smoke-test]\n";
        return EXIT_FAILURE;
    }

    auto const diagnostics = std::make_shared<cb::vulkan::DiagCollector>();
    auto exit_code = EXIT_SUCCESS;

    try
    {
        cb::sandbox::SDLVideo const video;
        auto const window = cb::sandbox::create_window();

        auto const required_extensions = cb::sandbox::get_window_instance_extensions();

        cb::vulkan::Instance const instance {
            {
                .extensions = required_extensions,
                .validation = cb::vulkan::ValidationMode::Required,
                .diagnostics = diagnostics,
            },
        };

        auto const requested_extent = cb::sandbox::get_window_pixel_extent(*window);
        auto const surface = cb::sandbox::create_surface(instance, *window);

        cb::vulkan::PhysicalDevice const physical_device { instance, { }, &surface };
        cb::vulkan::LogicalDevice const logical_device { physical_device };

        cb::vulkan::Swapchain const swapchain {
            logical_device,
            surface,
            requested_extent,
        };

        if(smoke_test)
        {
            ::run_smoke_test(window.get(),
                             required_extensions,
                             instance,
                             surface,
                             physical_device,
                             logical_device,
                             swapchain);
        }
        else
        {
            auto const loop_result =
                ::run_event_loop(*window, logical_device, swapchain, requested_extent);
            if(loop_result == ::EventLoopResult::RecreateSwapchain)
            {
                std::cout << "Swapchain recreation required.\n";
            }
        }
    }
    catch(std::exception const &ex)
    {
        std::cerr << ex.what() << '\n';
        exit_code = EXIT_FAILURE;
    }

    using Severity = vk::DebugUtilsMessageSeverityFlagBitsEXT;

    for(auto const &message : diagnostics->snapshot())
    {
        if(message.severity == Severity::eError)
        {
            std::cerr << "[Error] " << message.id << ": " << message.text << '\n';
        }
        else if(message.severity == Severity::eWarning)
        {
            std::cerr << "[Warning] " << message.id << ": " << message.text << '\n';
        }
    }

    auto const dropped_count = diagnostics->dropped_messages_count();

    if(dropped_count != 0U)
    {
        std::cerr << "Diagnostics dropped " << dropped_count << " messages.\n";
    }

    if(smoke_test && (diagnostics->has_errors() || dropped_count != 0U))
    {
        exit_code = EXIT_FAILURE;
    }

    return exit_code;
}