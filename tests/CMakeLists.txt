include(fetch_gtest)
fetch_gtest()

include(GoogleTest)

if(CB_ENABLE_VULKAN)
    add_executable(cylinderbank_unit_tests)

    target_sources(
        cylinderbank_unit_tests
        PRIVATE
            unit/api_version_tests.cpp
            unit/instance_extensions_tests.cpp
            unit/validation_tests.cpp
            unit/diag_tests.cpp
            unit/debug_messenger_tests.cpp
    )

    target_link_libraries(
        cylinderbank_unit_tests
        PRIVATE
            CylinderBank::Vulkan
            GTest::gtest_main
            Threads::Threads
    )

    cb_configure_target(cylinderbank_unit_tests)

    gtest_discover_tests(
            cylinderbank_unit_tests
            PROPERTIES LABELS "unit"
    )

    if(CB_ENABLE_GPU_TESTS)
        add_executable(cylinderbank_integration_tests)

        target_sources(
            cylinderbank_integration_tests
            PRIVATE
                integration/instance_tests.cpp
        )

        target_link_libraries(
            cylinderbank_integration_tests
            PRIVATE
                CylinderBank::Vulkan
                GTest::gtest_main
                ${CMAKE_DL_LIBS}
        )

        cb_configure_target(cylinderbank_integration_tests)

        gtest_discover_tests(
            cylinderbank_integration_tests
            PROPERTIES
                LABELS "integration;vulkan"
        )
    endif()
endif()