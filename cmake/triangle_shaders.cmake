find_package(Vulkan 1.4 REQUIRED COMPONENTS glslc)

set(shader_source_dir "${PROJECT_SOURCE_DIR}/assets/shaders")
set(CB_TRIANGLE_SHADER_DIR "${PROJECT_BINARY_DIR}/shaders/triangle")

set(shader_outputs)

foreach(shader IN ITEMS "01triangle.vert" "01triangle.frag")
    set(shader_source "${shader_source_dir}/${shader}")
    set(shader_output "${CB_TRIANGLE_SHADER_DIR}/${shader}.spv")

    add_custom_command(
        OUTPUT "${shader_output}"
        COMMAND
            "${CMAKE_COMMAND}" -E make_directory "${CB_TRIANGLE_SHADER_DIR}"
        COMMAND
            "$<TARGET_FILE:Vulkan::glslc>"
            --target-env=vulkan1.3
            "${shader_source}"
            -o "${shader_output}"
        DEPENDS
            "${shader_source}"
            "$<TARGET_FILE:Vulkan::glslc>"
        COMMENT "Compiling ${shader}"
        VERBATIM
    )

    list(APPEND shader_outputs "${shader_output}")
endforeach()

add_custom_target(
    cylinderbank_triangle_shaders
    DEPENDS
        ${shader_outputs}
)