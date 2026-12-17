cmake_minimum_required(VERSION 3.31)

if(NOT DEFINED BUILD_DIR)
    message(FATAL_ERROR "BUILD_DIR must be specified")
endif()

if(NOT PROFILE MATCHES "^(minimum|latest)$")
    message(FATAL_ERROR "Invalid GCC profile: ${PROFILE}")
endif()

foreach(language IN ITEMS C CXX)
    set(metadata
        "${BUILD_DIR}/CMakeFiles/${CMAKE_VERSION}/CMake${language}Compiler.cmake"
    )

    if(NOT EXISTS "${metadata}")
        message(FATAL_ERROR "Missing ${language} compiler metadata: ${metadata}")
    endif()

    include("${metadata}")

    set(compiler "${CMAKE_${language}_COMPILER}")
    set(compiler_id "${CMAKE_${language}_COMPILER_ID}")
    set(compiler_version "${CMAKE_${language}_COMPILER_VERSION}")
    set(pointer_size "${CMAKE_${language}_SIZEOF_DATA_PTR}")

    if(NOT compiler_id STREQUAL "GNU")
        message(FATAL_ERROR "Expected GCC; found ${compiler_id}")
    endif()

    if(PROFILE STREQUAL "minimum")
        if(compiler_version VERSION_LESS "14.2" OR NOT compiler_version VERSION_LESS "15")
            message(FATAL_ERROR
                "Expected GCC 14.2 or newer within 14.x; found ${compiler_version}"
            )
        endif()
    elseif(compiler_version VERSION_LESS "16.2")
        message(FATAL_ERROR "Expected GCC 16.2 or newer; found ${compiler_version}")
    endif()

    execute_process(
        COMMAND "${compiler}" -dumpmachine
        OUTPUT_VARIABLE target_triple
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )

    if(NOT target_triple MATCHES "^x86_64-.*linux" OR NOT pointer_size STREQUAL "8")
        message(FATAL_ERROR
            "Expected 64-bit x86 Linux; "
            "found ${target_triple} with ${pointer_size}-byte pointers."
        )
    endif()

    message(STATUS
        "${language}: ${compiler} (${compiler_id} ${compiler_version}, ${target_triple})"
    )
endforeach()

if(NOT CMAKE_C_COMPILER_VERSION VERSION_EQUAL CMAKE_CXX_COMPILER_VERSION)
    message(FATAL_ERROR "C and C++ compiler versions do not match")
endif()