cmake_minimum_required(VERSION 3.31)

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
        "\"${CMAKE_COMMAND}\" -DCB_VS_ENV_READY=ON -P \"${CMAKE_CURRENT_LIST_FILE}\"\r\n"
        "exit /b %errorlevel%\r\n"
    )

    execute_process(
        COMMAND "${bootstrap}"
        COMMAND_ERROR_IS_FATAL ANY
    )

    return()
endif()

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
    set(presets
            linux-gcc-debug
            linux-gcc-release
            linux-gcc-sanitized
            linux-llvm-debug
            linux-llvm-release
            linux-llvm-sanitized
    )
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(presets
            windows-msvc-debug
            windows-msvc-release
            windows-msvc-sanitized
            windows-clangcl-debug
            windows-clangcl-release
    )
else()
    message(FATAL_ERROR "Unsupported host platform")
endif()

set(root_dir "${CMAKE_CURRENT_LIST_DIR}/..")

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

    message(STATUS "Configuring ${preset}...")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" --fresh --preset "${preset}"
        WORKING_DIRECTORY "${root_dir}"
        COMMAND_ERROR_IS_FATAL ANY
    )

    message(STATUS "Building ${preset}...")

    execute_process(
        COMMAND "${CMAKE_COMMAND}" --build --preset "${preset}-build" --clean-first
        WORKING_DIRECTORY "${root_dir}"
        COMMAND_ERROR_IS_FATAL ANY
    )

    message(STATUS "Testing ${preset}...")

    execute_process(
        COMMAND "${CMAKE_CTEST_COMMAND}" --parallel --preset "${preset}-test"
        WORKING_DIRECTORY "${root_dir}"
        COMMAND_ERROR_IS_FATAL ANY
    )
endforeach()

message(STATUS "All configurations configured, built, and passed tests.")