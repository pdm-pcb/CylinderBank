find_package(Vulkan 1.4 REQUIRED)

include(fetch_vma)
fetch_vma()

add_library(CylinderBank_Vulkan STATIC)
add_library(CylinderBank::Vulkan ALIAS CylinderBank_Vulkan)

target_sources(
    CylinderBank_Vulkan
    PRIVATE
        "src/api_version.cpp"
        "src/RequestedExtensions.cpp"
        "src/Instance.cpp"
        "src/DiagCollector.cpp"
        "src/debug_messenger.cpp"
        "src/devices/physical_device_features.cpp"
        "src/devices/physical_device_eval.cpp"
        "src/devices/physical_device_selection.cpp"
        "src/devices/PhysicalDevice.cpp"
        "src/devices/device_feature_chain.cpp"
        "src/devices/LogicalDevice.cpp"
        "src/commands/CommandPool.cpp"
        "src/commands/submit_and_wait.cpp"
        "src/memory/vma.cpp"
        "src/memory/MemoryAllocator.cpp"
        "src/memory/Buffer.cpp"
        "src/images/Image.cpp"
        "src/images/ImageView.cpp"
        "src/images/image_barriers.cpp"
        "src/shaders/spirv.cpp"
        "src/shaders/ShaderModule.cpp"
        "src/pipelines/PipelineLayout.cpp"
        "src/pipelines/GraphicsPipeline.cpp"
        "src/presentation/swapchain_config.cpp"
        "src/presentation/Swapchain.cpp"
        "src/presentation/PresentationFrame.cpp"
        "src/images/depth_format.cpp"
        "src/images/DepthTarget.cpp"
)

target_include_directories(
    CylinderBank_Vulkan
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        "${CylinderBank_BINARY_DIR}/generated/include"
)

target_link_libraries(
    CylinderBank_Vulkan
    PUBLIC
        Vulkan::Headers
        GPUOpen::VulkanMemoryAllocator
    PRIVATE
        Vulkan::Vulkan
        Threads::Threads
        ${CMAKE_DL_LIBS}
)

target_compile_definitions(
    CylinderBank_Vulkan
    PUBLIC
        VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
    PRIVATE
        VMA_STATIC_VULKAN_FUNCTIONS=0
        VMA_DYNAMIC_VULKAN_FUNCTIONS=1
)

target_precompile_headers(
    CylinderBank_Vulkan
    PRIVATE
        "<vulkan/vulkan_raii.hpp>"
        "<vk_mem_alloc.h>"
        "<algorithm>"
        "<vector>"
        "<expected>"
)

set_source_files_properties(
    "src/memory/vma.cpp"
    PROPERTIES SKIP_PRECOMPILE_HEADERS ON
)

cb_configure_target(CylinderBank_Vulkan)
