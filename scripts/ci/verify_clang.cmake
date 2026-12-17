cmake_minimum_required(VERSION 3.31)

if(NOT DEFINED BUILD_DIR)
    message(FATAL_ERROR "BUILD_DIR must be specified")
endif()

foreach(language IN ITEMS C CXX)
    set(metadata "${BUILD_DIR}/CMakeFiles/${CMAKE_VERSION}/CMake${language}Compiler.cmake")

    if(NOT EXISTS "${metadata}")
        message(FATAL_ERROR "Missing ${language} compiler metadata: ${metadata}")
    endif()

    include("${metadata}")

    set(compiler "${CMAKE_${language}_COMPILER}")
    set(compiler_id "${CMAKE_${language}_COMPILER_ID}")
    set(compiler_version "${CMAKE_${language}_COMPILER_VERSION}")
    set(frontend "${CMAKE_${language}_COMPILER_FRONTEND_VARIANT}")

    if(NOT compiler_id STREQUAL "Clang")
        message(FATAL_ERROR "Expected Clang; found ${compiler_id}")
    endif()

    if(NOT frontend STREQUAL "GNU")
        message(FATAL_ERROR "Expected GNU frontend; found ${frontend}")
    endif()

    if(compiler_version VERSION_LESS "22" OR NOT compiler_version VERSION_LESS "23")
        message(FATAL_ERROR "Expected Clang 22.x; found ${compiler_version}")
    endif()

    execute_process(
        COMMAND "${compiler}" -dumpmachine
        OUTPUT_VARIABLE target_triple
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )

    if(NOT target_triple MATCHES "^x86_64-.*linux")
        message(FATAL_ERROR
            "Expected 64-bit x86 Linux; "
            "found ${target_triple} with ${pointer_size}-byte pointers."
        )
    endif()

    message(STATUS
        "${language}: ${compiler} "
        "(${compiler_id} ${compiler_version}, ${frontend}, ${target_triple})"
    )
endforeach()

if(NOT CMAKE_C_COMPILER_VERSION VERSION_EQUAL CMAKE_CXX_COMPILER_VERSION)
    message(FATAL_ERROR "C and C++ compiler versions do not match")
endif()