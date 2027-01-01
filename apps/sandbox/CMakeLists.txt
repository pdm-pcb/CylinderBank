include(fetch_sdl3)
fetch_sdl3()

set(sandbox_sources
    "src/main.cpp"
    "src/Diagnostics.cpp"
    "src/Presentation.cpp"
    "src/SceneRenderer.cpp"
    "src/SDLVideo.cpp"
    "src/ShaderAssets.cpp"
    "src/SmokeTest.cpp"
    "src/WindowLifecycle.cpp"
    "src/MeshData.cpp"
    "src/GPUMesh.cpp"
    "src/SceneBindings.cpp"
)

if(ANDROID)
    add_library(
        cylinderbank_sandbox
        SHARED
            ${sandbox_sources}
            "src/AndroidSurface.cpp"
    )

    set_target_properties(
        cylinderbank_sandbox
        PROPERTIES OUTPUT_NAME main
    )
else()
    add_executable(cylinderbank_sandbox ${sandbox_sources})
endif()

target_link_libraries(
    cylinderbank_sandbox
    PRIVATE
        SDL3::SDL3
        CylinderBank::Vulkan
)

cb_configure_target(cylinderbank_sandbox)

add_dependencies(
    cylinderbank_sandbox
    cylinderbank_shaders
)

if(ANDROID)
    include(cb_android_apk)
else()
    set(sandbox_shader_dir "$<TARGET_FILE_DIR:cylinderbank_sandbox>/shaders")

    set(sandbox_shader_files)

    foreach(shader IN LISTS CB_SANDBOX_SHADER_SOURCES)
        list(APPEND sandbox_shader_files
            "${CB_COMPILED_SHADER_DIR}/${shader}.spv"
        )
    endforeach()

    add_custom_target(
        cylinderbank_sandbox_assets
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${sandbox_shader_dir}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            ${sandbox_shader_files}
            "${sandbox_shader_dir}"
        VERBATIM
    )

    add_dependencies(cylinderbank_sandbox_assets cylinderbank_shaders)
    add_dependencies(cylinderbank_sandbox cylinderbank_sandbox_assets)
endif()

if(BUILD_TESTING AND CB_ENABLE_VULKAN_WSI_TESTS AND NOT ANDROID)
    add_test(
        NAME CylinderBank.WsiSmokeTest
        COMMAND cylinderbank_sandbox --smoke-test
    )

    set_tests_properties(
        CylinderBank.WsiSmokeTest
        PROPERTIES
            LABELS "wsi"
            TIMEOUT 30
            ENVIRONMENT "VK_VALIDATION_VALIDATE_SYNC=1;DISABLE_RTSS_LAYER=1"
    )

    # Linux Vulkan drivers are so, so leaky. ASan is still good for
    # everything but leaks, though.
    if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CB_ENABLE_ASAN)
        set_property(
            TEST CylinderBank.WsiSmokeTest
            APPEND PROPERTY ENVIRONMENT
            "ASAN_OPTIONS=detect_leaks=0:halt_on_error=1"
        )
    endif()
endif()