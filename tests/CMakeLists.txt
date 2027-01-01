include(fetch_gtest)
fetch_gtest()

include(GoogleTest)

if(CB_ENABLE_VULKAN)
    add_executable(cylinderbank_unit_tests)

    target_sources(
        cylinderbank_unit_tests
        PRIVATE
            "unit/api_version_tests.cpp"
            "unit/extension_tests.cpp"
            "unit/validation_tests.cpp"
            "unit/diag_tests.cpp"
            "unit/debug_messenger_tests.cpp"
            "unit/devices/physical_device_feature_tests.cpp"
            "unit/devices/device_queue_tests.cpp"
            "unit/devices/physical_device_eval_tests.cpp"
            "unit/devices/physical_device_selection_tests.cpp"
            "unit/devices/device_feature_chain_tests.cpp"
            "unit/memory/memory_access_tests.cpp"
            "unit/memory/validate_range_tests.cpp"
            "unit/images/image_helpers_tests.cpp"
            "unit/images/image_subresource_tests.cpp"
            "unit/images/image_barriers_tests.cpp"
            "unit/shaders/spirv_tests.cpp"
            "unit/presentation/swapchain_config_tests.cpp"
            "unit/presentation/swapchain_ownership_tests.cpp"
            "unit/commands/deferred_resources_tests.cpp"
            "unit/platform/surface_gate_tests.cpp"
            "unit/platform/activity_state_tests.cpp"
            "unit/images/depth_format_tests.cpp"
            "unit/geometry/mesh_data_tests.cpp"

            # Will eventually move into an engine subsystem
            "${PROJECT_SOURCE_DIR}/apps/sandbox/src/MeshData.cpp"
    )

    set(spirv_fixture_dir "${CMAKE_CURRENT_BINARY_DIR}/spirv-fixtures")
    file(MAKE_DIRECTORY "${spirv_fixture_dir}")
    file(WRITE "${spirv_fixture_dir}/empty.spv"            "")
    file(WRITE "${spirv_fixture_dir}/unaligned.spv"        "012345678901234567890")
    file(WRITE "${spirv_fixture_dir}/bad_magic_number.spv" "01234567890123456789")

    target_compile_definitions(
        cylinderbank_unit_tests
        PRIVATE
            "CB_SPIRV_FIXTURE_DIR=\"${spirv_fixture_dir}\""
    )

    target_link_libraries(
        cylinderbank_unit_tests
        PRIVATE
            CylinderBank::Vulkan
            GTest::gtest_main
            Threads::Threads
    )

    target_include_directories(
        cylinderbank_unit_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/include"
            "${PROJECT_SOURCE_DIR}/apps/sandbox/src"
    )

    target_precompile_headers(
        cylinderbank_unit_tests
        PRIVATE
            "<vulkan/vulkan.hpp>"
            "<gtest/gtest.h>"
            "<algorithm>"
            "<vector>"
            "<expected>"
    )

    cb_configure_target(cylinderbank_unit_tests)

    gtest_discover_tests(
        cylinderbank_unit_tests
        PROPERTIES
            LABELS "unit"
            LABELS "vulkan"
            TIMEOUT 300
    )

    if(CB_ENABLE_VULKAN_INTEGRATION_TESTS)
        add_executable(cylinderbank_integration_tests)

        target_sources(
            cylinderbank_integration_tests
            PRIVATE
                "integration/instance_tests.cpp"
                "integration/devices/physical_device_tests.cpp"
                "integration/devices/logical_device_tests.cpp"
                "integration/commands/command_pool_tests.cpp"
                "integration/commands/command_buffer_tests.cpp"
                "integration/memory/memory_allocator_tests.cpp"
                "integration/memory/buffer_tests.cpp"
                "integration/memory/buffer_transfer_tests.cpp"
                "integration/images/image_tests.cpp"
                "integration/images/image_view_tests.cpp"
                "integration/images/image_barriers_tests.cpp"
                "integration/images/image_transfer_tests.cpp"
                "integration/shaders/spirv_load_tests.cpp"
                "integration/shaders/shader_module_tests.cpp"
                "integration/pipelines/pipeline_layout_tests.cpp"
                "integration/pipelines/graphics_pipeline_tests.cpp"
                "integration/pipelines/dynamic_rendering_tests.cpp"
                "integration/commands/semaphore_tests.cpp"
                "integration/presentation/presentation_frame_tests.cpp"
                "integration/images/depth_rendering_tests.cpp"
                "integration/pipelines/indexed_rendering_tests.cpp"
                "integration/pipelines/scene_binding_tests.cpp"

                # Will eventually move into an engine subsystem
                "${PROJECT_SOURCE_DIR}/apps/sandbox/src/MeshData.cpp"
                "${PROJECT_SOURCE_DIR}/apps/sandbox/src/GPUMesh.cpp"
                "${PROJECT_SOURCE_DIR}/apps/sandbox/src/SceneBindings.cpp"
                "${PROJECT_SOURCE_DIR}/apps/sandbox/src/SceneRenderer.cpp"
        )

        target_link_libraries(
            cylinderbank_integration_tests
            PRIVATE
                CylinderBank::Vulkan
                GTest::gtest_main
                GTest::gmock
                ${CMAKE_DL_LIBS}
        )

        target_include_directories(
            cylinderbank_integration_tests
            PRIVATE
                "${CMAKE_CURRENT_SOURCE_DIR}/include"
                "${PROJECT_SOURCE_DIR}/apps/sandbox/src"
        )

        target_precompile_headers(
            cylinderbank_integration_tests
            PRIVATE
                "<vulkan/vulkan_raii.hpp>"
                "<vk_mem_alloc.h>"
                "<gtest/gtest.h>"
                "<gmock/gmock.h>"
                "<algorithm>"
                "<vector>"
                "<expected>"
        )

        cb_configure_target(cylinderbank_integration_tests)

        set(integration_test_environment
            "VK_VALIDATION_VALIDATE_SYNC=1"
            "DISABLE_RTSS_LAYER=1"
        )

        # Linux Vulkan drivers are so, so leaky. ASan is still good for
        # everything but leaks, though.
        if(CB_ENABLE_ASAN AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
            list(APPEND integration_test_environment
                "ASAN_OPTIONS=detect_leaks=0:halt_on_error=1"
            )
        endif()

        set_property(
            TARGET cylinderbank_integration_tests
            PROPERTY TEST_LAUNCHER
                "${CMAKE_COMMAND}" -E env
                ${integration_test_environment}
        )

        target_compile_definitions(
            cylinderbank_integration_tests
            PRIVATE
                "CB_COMPILED_SHADER_DIR=\"${CB_COMPILED_SHADER_DIR}\""
        )

        add_dependencies(
            cylinderbank_integration_tests
            cylinderbank_shaders
        )

        gtest_discover_tests(
            cylinderbank_integration_tests
            PROPERTIES
                LABELS "integration"
                LABELS "vulkan"
                TIMEOUT 300
        )
    endif()
endif()