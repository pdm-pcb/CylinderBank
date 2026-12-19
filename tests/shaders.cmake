find_package(Vulkan 1.4 REQUIRED COMPONENTS glslc)

set(shader_source_dir "${CMAKE_CURRENT_SOURCE_DIR}/shaders")
set(shader_output_dir "${CMAKE_CURRENT_BINARY_DIR}/shaders")

set(shader_outputs)

foreach(shader IN ITEMS "01triangle.vert" "01triangle.frag")
    set(shader_source "${shader_source_dir}/${shader}")
    set(shader_output "${shader_output_dir}/${shader}.spv")

    add_custom_command(
        OUTPUT  "${shader_output}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${shader_output_dir}"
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
    cylinderbank_test_shaders
    DEPENDS
        ${shader_outputs}
)

add_dependencies(
    cylinderbank_integration_tests
    cylinderbank_test_shaders
)

target_compile_definitions(
    cylinderbank_integration_tests
    PRIVATE
        "CB_TEST_SHADER_DIR=\"${shader_output_dir}\""
)
