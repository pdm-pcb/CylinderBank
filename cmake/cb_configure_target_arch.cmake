function(cb_configure_target_arch target)
    if(CB_CPU_TARGET STREQUAL "generic")
        return()
    endif()

    if(CB_CPU_TARGET STREQUAL "arm64")
        if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux"
           OR NOT CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
           OR NOT CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
            message(FATAL_ERROR
                "Explicit ARM64 targeting is not implemented for this platform and compiler."
            )
        endif()

        set(cpu_flags "-march=armv8-a")

        if(NOT CB_CPU_TUNE STREQUAL "generic")
            list(APPEND cpu_flags "-mtune=${CB_CPU_TUNE}")
        endif()

        target_compile_options(
            ${target}
            PRIVATE
                ${cpu_flags}
        )

        message(STATUS "CylinderBank: ${target}: Targeting ARM64 with ${cpu_flags}")

        return()
    endif()

    set(cpu_arch_flag "")

    if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID AND WIN32)
        string(TOLOWER "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" cpu_target)
    else()
        string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" cpu_target)
    endif()

    if(NOT cpu_target MATCHES "^(x86_64|amd64|x64)$")
        message(FATAL_ERROR
            "CylinderBank: CPU target ${CB_CPU_TARGET}  is incompatible with ${cpu_target}."
        )
    endif()

    if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
        if(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
            set(cpu_arch_flag "-march=x86-64-v3")
        endif()

    elseif(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
            set(cpu_arch_flag "/clang:-march=x86-64-v3")
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            set(cpu_arch_flag "/arch:AVX2")
        endif()
    endif()

    if(cpu_arch_flag)
        message(STATUS "CylinderBank: ${target}: " "Targeting ${CB_CPU_TARGET} with ${cpu_arch_flag}")
        target_compile_options(${target} PRIVATE "${cpu_arch_flag}")
    else()
        message(FATAL_ERROR
            "CylinderBank: CPU targeting is not implemented for ${CMAKE_CXX_COMPILER_ID}."
        )
    endif()
endfunction()