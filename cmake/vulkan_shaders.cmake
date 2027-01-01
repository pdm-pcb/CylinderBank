if(ANDROID)
    if(NOT EXISTS "${CB_HOST_GLSLC}")
        message(FATAL_ERROR "Set CB_HOST_GLSLC to host glslc.")
    endif()

    set(shader_compiler "${CB_HOST_GLSLC}")
else()
    find_package(Vulkan 1.4 REQUIRED COMPONENTS glslc)

    set(shader_compiler "$<TARGET_FILE:Vulkan::glslc>")
endif()

set(shader_source_dir "${PROJECT_SOURCE_DIR}/assets/shaders")
set(CB_COMPILED_SHADER_DIR "${PROJECT_BINARY_DIR}/shaders/")

set(shader_outputs)

set(CB_SANDBOX_SHADER_SOURCES
    "04scene.vert"
    "04scene.frag"
)

set(shader_sources
    "01triangle.vert"
    "01triangle.frag"
    ${CB_SANDBOX_SHADER_SOURCES}
)

if(BUILD_TESTING AND CB_ENABLE_VULKAN_INTEGRATION_TESTS)
    list(APPEND shader_sources
        "02depth_test.vert"
        "02depth_test.frag"
        "03procedural_mesh.vert"
        "03procedural_mesh.frag"
    )
endif()

foreach(shader IN LISTS shader_sources)
    set(shader_source "${shader_source_dir}/${shader}")
    set(shader_output "${CB_COMPILED_SHADER_DIR}/${shader}.spv")

    add_custom_command(
        OUTPUT "${shader_output}"
        COMMAND
            "${CMAKE_COMMAND}" -E make_directory "${CB_COMPILED_SHADER_DIR}"
        COMMAND
            "${shader_compiler}"
            --target-env=vulkan1.3
            "${shader_source}"
            -o "${shader_output}"
        DEPENDS
            "${shader_source}"
            "${shader_compiler}"
        COMMENT "Compiling ${shader}"
        VERBATIM
    )

    list(APPEND shader_outputs "${shader_output}")
endforeach()

add_custom_target(
    cylinderbank_shaders
    DEPENDS
        ${shader_outputs}
)