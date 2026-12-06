include(FetchContent)

function(fetch_gtest)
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
endfunction()