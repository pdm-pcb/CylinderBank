cmake_minimum_required(VERSION 3.31)

include("${CMAKE_CURRENT_LIST_DIR}/../cmake/cb_normalize_architecture.cmake")

cmake_host_system_information(
    RESULT raw_host_arch
    QUERY OS_PLATFORM
)
cb_normalize_architecture("${raw_host_arch}" host_arch)

# Device profiles are explicit; host architecture alone cannot identify a Pi.
if(NOT DEFINED CB_DEVICE_PROFILE)
    set(CB_DEVICE_PROFILE "generic")
endif()

if(NOT CB_DEVICE_PROFILE MATCHES "^(generic|pi4)$")
    message(FATAL_ERROR "Unknown device profile: '${CB_DEVICE_PROFILE}' (expected generic or pi4).")
endif()

if(CB_DEVICE_PROFILE STREQUAL "pi4")
    if(NOT CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" OR NOT host_arch STREQUAL "arm64")
        message(FATAL_ERROR "The pi4 device profile requires an ARM64 Linux host.")
    endif()
endif()

# Normalize CB_CLEAN for consumption by bootstrap below
if(CB_CLEAN)
    set(CB_CLEAN ON)
else()
    set(CB_CLEAN OFF)
endif()

# The Windows validation matrix currently uses the native x64 toolchain.
if(CMAKE_HOST_WIN32 AND NOT host_arch STREQUAL "x86-64")
    message(FATAL_ERROR "Unsupported Windows host architecture: ${raw_host_arch}")
endif()

if(CMAKE_HOST_WIN32 AND NOT CB_VS_ENV_READY)
    find_program(
        VSWHERE
        NAMES vswhere.exe
        HINTS "$ENV{ProgramFiles\(x86\)}/Microsoft Visual Studio/Installer"
        REQUIRED
    )

    execute_process(
        COMMAND "${VSWHERE}"
            -latest
            -products "*"
            -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64
            -property installationPath
        OUTPUT_VARIABLE vs_path
        OUTPUT_STRIP_TRAILING_WHITESPACE
        COMMAND_ERROR_IS_FATAL ANY
    )

    set(vcvars "${vs_path}/VC/Auxiliary/Build/vcvars64.bat")

    if(NOT EXISTS "${vcvars}")
        message(FATAL_ERROR "Visual Studio x64 toolchain not found.")
    endif()

    message(STATUS "Initializing Visual Studio x64 environment")

    set(bootstrap "${CMAKE_CURRENT_LIST_DIR}/../build/bootstrap.cmd")

    file(MAKE_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/../build")

    file(WRITE "${bootstrap}"
        "@echo off\r\n"
        "call \"${vcvars}\" || exit /b 1\r\n"
        "\"${CMAKE_COMMAND}\" -DCB_VS_ENV_READY=ON -DCB_CLEAN=${CB_CLEAN} -DCB_DEVICE_PROFILE=${CB_DEVICE_PROFILE} -P \"${CMAKE_CURRENT_LIST_FILE}\"\r\n"
        "exit /b %errorlevel%\r\n"
    )

    execute_process(
        COMMAND "${bootstrap}"
        COMMAND_ERROR_IS_FATAL ANY
    )

    return()
endif()

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    if(host_arch STREQUAL "x86-64")
        set(presets
                linux-x86-64-gcc-debug
                linux-x86-64-gcc-release
                linux-x86-64-gcc-sanitized
                linux-x86-64-clang-debug
                linux-x86-64-clang-release
                linux-x86-64-clang-sanitized
        )
    elseif(host_arch STREQUAL "arm64")
        if(CB_DEVICE_PROFILE STREQUAL "pi4")
            set(presets
                linux-arm64-gcc-pi4-debug
                linux-arm64-gcc-pi4-release
            )
        else()
            set(presets
                linux-arm64-gcc-debug
                linux-arm64-gcc-release
            )
        endif()
    else()
        message(FATAL_ERROR
            "Unsupported Linux host architecture: ${raw_host_arch}"
        )
    endif()
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(presets
            windows-x86-64-msvc-debug
            windows-x86-64-msvc-release
            windows-x86-64-msvc-sanitized
            windows-x86-64-clangcl-debug
            windows-x86-64-clangcl-release
    )
else()
    message(FATAL_ERROR "Unsupported host platform")
endif()

message(STATUS "CylinderBank: Validating ${CMAKE_HOST_SYSTEM_NAME} / ${host_arch} / ${CB_DEVICE_PROFILE}")

set(root_dir "${CMAKE_CURRENT_LIST_DIR}/..")

# Equivalent to CTest's normal automatic parallelism on a standalone run.
include(ProcessorCount)
ProcessorCount(test_jobs)
if(CB_DEVICE_PROFILE STREQUAL "pi4")
    set(test_jobs 1)
elseif(test_jobs LESS 2)
    set(test_jobs 2)
endif()

foreach(preset IN LISTS presets)
    message(STATUS "Validating ${preset} ===================================================")

    if(CB_CLEAN)
        set(build_dir "${root_dir}/build/${preset}")
        message(STATUS "Removing ${build_dir}...")
        file(REMOVE_RECURSE "${build_dir}")
        if(EXISTS "${build_dir}")
            message(FATAL_ERROR "Failed to remove ${build_dir}")
        endif()
    endif()

    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env "CTEST_PARALLEL_LEVEL=${test_jobs}"
            "${CMAKE_COMMAND}" --workflow --preset "${preset}-workflow" --fresh
        WORKING_DIRECTORY "${root_dir}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endforeach()

message(STATUS "All configurations configured, built, and passed tests.")
