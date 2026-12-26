cmake_minimum_required(VERSION 3.31)

if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    message(FATAL_ERROR "BUILD_DIR must be specified")
endif()

if(TOOLCHAIN STREQUAL "gcc")
    set(expected_id GNU)
    if(PROFILE STREQUAL "minimum")
        set(minimum_version 14.2)
        set(exclusive_upper_version 15)
    elseif(PROFILE STREQUAL "modern")
        set(minimum_version 16.2)
    else()
        message(FATAL_ERROR "Invalid GCC profile: ${PROFILE}")
    endif()
elseif(TOOLCHAIN STREQUAL "clang")
    set(expected_id Clang)
    if(PROFILE STREQUAL "minimum")
        set(minimum_version 19)
        set(exclusive_upper_version 20)
    elseif(PROFILE STREQUAL "modern")
        set(minimum_version 22)
        set(exclusive_upper_version 23)
    else()
        message(FATAL_ERROR "Invalid Clang profile: ${PROFILE}")
    endif()
elseif(TOOLCHAIN STREQUAL "msvc")
    set(expected_id MSVC)
    if(PROFILE STREQUAL "minimum")
        set(minimum_version 19.44)
        set(exclusive_upper_version 19.45)
    elseif(PROFILE STREQUAL "modern")
        set(minimum_version 19.50)
    else()
        message(FATAL_ERROR "Invalid MSVC profile: ${PROFILE}")
    endif()
else()
    message(FATAL_ERROR "Invalid toolchain: ${TOOLCHAIN}")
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

    if(NOT compiler_id STREQUAL expected_id)
        message(FATAL_ERROR "Expected ${expected_id}; found ${compiler_id}")
    endif()

    if(compiler_version VERSION_LESS minimum_version)
        message(FATAL_ERROR "Expected ${expected_id} ${minimum_version}+; found ${compiler_version}")
    endif()

    if(DEFINED exclusive_upper_version AND NOT compiler_version VERSION_LESS exclusive_upper_version)
        message(FATAL_ERROR
            "Expected ${expected_id} before ${exclusive_upper_version}; found ${compiler_version}"
        )
    endif()

    if(TOOLCHAIN STREQUAL "msvc")
        string(TOLOWER "${CMAKE_${language}_COMPILER_ARCHITECTURE_ID}" architecture)
        if(NOT architecture STREQUAL "x64")
            message(FATAL_ERROR "Expected x64; found ${architecture}")
        endif()
    else()
        set(frontend "${CMAKE_${language}_COMPILER_FRONTEND_VARIANT}")
        if(NOT frontend STREQUAL "GNU")
            message(FATAL_ERROR "Expected GNU frontend; found ${frontend}")
        endif()

        execute_process(
            COMMAND "${compiler}" -dumpmachine
            OUTPUT_VARIABLE architecture
            OUTPUT_STRIP_TRAILING_WHITESPACE
            COMMAND_ERROR_IS_FATAL ANY
        )

        if(NOT architecture MATCHES "^x86_64-.*linux")
            message(FATAL_ERROR "Expected x86-64 Linux; found ${architecture}")
        endif()
    endif()

    message(STATUS "${language}: ${compiler} (${compiler_id} ${compiler_version}, ${architecture})")
endforeach()

if(NOT CMAKE_C_COMPILER_VERSION VERSION_EQUAL CMAKE_CXX_COMPILER_VERSION)
    message(FATAL_ERROR "C and C++ compiler versions do not match")
endif()
