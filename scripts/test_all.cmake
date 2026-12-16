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
    set(compilers gcc llvm)
    set(platform linux)
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
    set(compilers msvc clangcl)
    set(platform windows)
else()
    message(FATAL_ERROR "Unsupported host platform")
endif()

set(root_dir "${CMAKE_CURRENT_LIST_DIR}/..")

foreach(compiler IN LISTS compilers)
    foreach(config IN ITEMS debug release)
        set(preset "${platform}-${compiler}-${config}")

        message(STATUS "Validating ${preset} ===================================================")

        message(STATUS "Configuring ${preset}...")

        execute_process(
            COMMAND "${CMAKE_COMMAND}" --preset "${preset}"
            WORKING_DIRECTORY "${root_dir}"
            COMMAND_ERROR_IS_FATAL ANY
        )

        message(STATUS "Building ${preset}...")

        execute_process(
            COMMAND "${CMAKE_COMMAND}" --build --preset "${preset}-build"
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
endforeach()

message(STATUS "All configurations validated successfully.")