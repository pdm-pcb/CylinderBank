cmake_minimum_required(VERSION 3.31)

if(NOT DEFINED BUILD_DIR)
    message(FATAL_ERROR "BUILD_DIR must be specified")
endif()

if(NOT PROFILE MATCHES "^(minimum|modern)$")
    message(FATAL_ERROR "Invalid MSVC profile: ${PROFILE}")
endif()

foreach(language IN ITEMS C CXX)
    file(
            GLOB compiler_files
            "${BUILD_DIR}/CMakeFiles/*/CMake${language}Compiler.cmake"
    )

    list(LENGTH compiler_files compiler_file_count)

    if(NOT compiler_file_count EQUAL 1)
        message(FATAL_ERROR
                "Expected exactly one ${language} compiler metadata file"
        )
    endif()

    include(${compiler_files})

    set(compiler_id "${CMAKE_${language}_COMPILER_ID}")
    set(compiler_version "${CMAKE_${language}_COMPILER_VERSION}")
    set(compiler_arch "${CMAKE_${language}_COMPILER_ARCHITECTURE_ID}")

    if(NOT compiler_id STREQUAL "MSVC")
        message(FATAL_ERROR
                "Expected native MSVC; found ${compiler_id}"
        )
    endif()

    if(PROFILE STREQUAL "minimum")
        if(NOT compiler_version MATCHES "^19\\.44(\\.|$)")
            message(FATAL_ERROR
                    "Expected MSVC 19.44; found ${compiler_version}"
            )
        endif()
    elseif(PROFILE STREQUAL "modern")
        if(compiler_version VERSION_LESS "19.50")
            message(FATAL_ERROR
                    "Expected modern MSVC; found ${compiler_version}"
            )
        endif()
    endif()

    string(TOLOWER "${compiler_arch}" compiler_arch)

    if(NOT compiler_arch STREQUAL "x64")
        message(FATAL_ERROR
                "Expected x64; found ${compiler_arch}"
        )
    endif()

    message(STATUS
            "${language}: ${compiler_id} "
            "${compiler_version} (${compiler_arch})"
    )
endforeach()