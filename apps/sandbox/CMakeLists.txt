include(fetch_sdl3)
fetch_sdl3()

add_executable(
    cylinderbank_sandbox
    "src/main.cpp"
    "src/SDLVideo.cpp"
)

target_link_libraries(
    cylinderbank_sandbox
    PRIVATE
        SDL3::SDL3
        CylinderBank::Vulkan
)

cb_configure_target(cylinderbank_sandbox)

if(BUILD_TESTING AND CB_ENABLE_VULKAN_WSI_TESTS)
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

    add_dependencies(
        cylinderbank_sandbox
        cylinderbank_triangle_shaders
    )

    target_compile_definitions(
        cylinderbank_sandbox
        PRIVATE
            "CB_TRIANGLE_SHADER_DIR=\"${CB_TRIANGLE_SHADER_DIR}\""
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
