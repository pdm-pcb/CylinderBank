include(cb_normalize_architecture)

# Resolve the instruction-set and tuning policy once, after toolchain detection.
function(cb_resolve_cpu_compile_options output)
    set(cpu_flags "")

    if(CB_CPU_TARGET STREQUAL "generic")
        if(NOT CB_CPU_TUNE STREQUAL "generic")
            message(FATAL_ERROR
                "CylinderBank: CPU tuning '${CB_CPU_TUNE}' requires an explicit ISA target."
            )
        endif()

        set(${output} "" PARENT_SCOPE)
        message(STATUS "CylinderBank: Using toolchain-default CPU instruction set and tuning.")
        return()
    endif()

    if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID AND WIN32)
        set(raw_target_arch "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
    else()
        set(raw_target_arch "${CMAKE_SYSTEM_PROCESSOR}")
    endif()

    cb_normalize_architecture("${raw_target_arch}" target_arch)

    if(CB_CPU_TARGET MATCHES "^(x86-64-v3|x86-64-avx2)$")
        set(required_arch "x86-64")
    elseif(CB_CPU_TARGET STREQUAL "armv8-a")
        set(required_arch "arm64")
    else()
        message(FATAL_ERROR
            "CylinderBank: Unsupported CPU instruction set target '${CB_CPU_TARGET}'."
        )
    endif()

    if(NOT target_arch STREQUAL required_arch)
        message(FATAL_ERROR
            "CylinderBank: CPU target '${CB_CPU_TARGET}' requires '${required_arch}', "
            "but the toolchain targets '${raw_target_arch}'."
        )
    endif()

    if(NOT CB_CPU_TUNE STREQUAL "generic")
        if(NOT (CB_CPU_TARGET STREQUAL "armv8-a" AND CB_CPU_TUNE STREQUAL "cortex-a72"))
            message(FATAL_ERROR
                "CylinderBank: CPU tuning '${CB_CPU_TUNE}' is incompatible with target '${CB_CPU_TARGET}'."
            )
        endif()
    endif()

    if(CB_CPU_TARGET STREQUAL "armv8-a")
        if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
           AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
           AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$")
            list(APPEND cpu_flags "-march=armv8-a")

            if(NOT CB_CPU_TUNE STREQUAL "generic")
                list(APPEND cpu_flags "-mtune=${CB_CPU_TUNE}")
            endif()
        endif()

    elseif(CB_CPU_TARGET STREQUAL "x86-64-v3")
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
           AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
            list(APPEND cpu_flags "-march=x86-64-v3")
        elseif(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
               AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
            list(APPEND cpu_flags "/clang:-march=x86-64-v3")
        endif()

    elseif(CB_CPU_TARGET STREQUAL "x86-64-avx2")
        # MSVC's AVX2 policy is not an exact x86-64-v3 ISA contract.
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
           AND CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            list(APPEND cpu_flags "/arch:AVX2")
        endif()
    endif()

    if(NOT cpu_flags)
        message(FATAL_ERROR
            "CylinderBank: CPU target '${CB_CPU_TARGET}' is not supported for "
            "${CMAKE_SYSTEM_NAME} / ${CMAKE_CXX_COMPILER_ID} / "
            "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}."
        )
    endif()

    list(JOIN cpu_flags " " cpu_flags_description)
    message(STATUS
        "CylinderBank: ${target_arch}, ISA=${CB_CPU_TARGET}, tune=${CB_CPU_TUNE}: "
        "${cpu_flags_description}"
    )

    set(${output} "${cpu_flags}" PARENT_SCOPE)
endfunction()

function(cb_configure_target_arch target)
    if(CB_CPU_COMPILE_OPTIONS)
        target_compile_options(${target} PRIVATE ${CB_CPU_COMPILE_OPTIONS})
    endif()
endfunction()
