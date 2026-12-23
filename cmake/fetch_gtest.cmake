include(FetchContent)

function(fetch_gtest)
    if(TARGET GTest::gtest_main)
        return()
    endif()

    set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest" FORCE)

    if(CB_ENABLE_ASAN OR CB_ENABLE_UBSAN)
        set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)

        if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            set(gtest_force_shared_crt ON)
        endif()
    endif()

    # set(FETCHCONTENT_QUIET OFF)
    FetchContent_Declare(
        GTest SYSTEM
        GIT_REPOSITORY https://github.com/google/googletest/
        GIT_TAG 063de7e9578f82b369302001269680b4b1553359 # 2026-08-10
        # GIT_PROGRESS TRUE
        FIND_PACKAGE_ARGS 1.18.0
    )

    message(STATUS "${CMAKE_PROJECT_NAME}: Fetching GTest...")
    FetchContent_MakeAvailable(GTest)

    if(CB_ENABLE_ASAN OR CB_ENABLE_UBSAN)
        foreach(target IN ITEMS
            gtest
            gtest_main
            gmock
            gmock_main
        )
            if(TARGET ${target})
                cb_configure_target_sanitizers(${target})
            endif()
        endforeach()
    endif()

endfunction()