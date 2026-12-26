include(cb_normalize_architecture)
include(CheckCXXCompilerFlag)
include(CMakePushCheckState)

# Resolve the instruction-set and tuning policy once, after toolchain detection.
function(cb_resolve_cpu_compile_options output)
    set(cpu_flags "")

    if(CB_CPU_TARGET STREQUAL "generic" AND CB_CPU_TUNE STREQUAL "generic")
        set(${output} "" PARENT_SCOPE)
        message(STATUS "CylinderBank: Using toolchain-default CPU instruction set and tuning.")
        return()
    endif()

    # Each cache value is a single policy name, not a list of compiler options.
    foreach(policy IN ITEMS CB_CPU_TARGET CB_CPU_TUNE)
        if(NOT "${${policy}}" MATCHES "^[A-Za-z0-9_.+-]+$")
            message(FATAL_ERROR "CylinderBank: Invalid ${policy} '${${policy}}'.")
        endif()

        if(CMAKE_CROSSCOMPILING AND "${${policy}}" MATCHES "^native($|[+])")
            message(FATAL_ERROR "CylinderBank: ${policy}=native is not a cross-compilation policy.")
        endif()
    endforeach()

    if(CMAKE_CXX_COMPILER_ARCHITECTURE_ID AND WIN32)
        set(raw_target_arch "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
    else()
        set(raw_target_arch "${CMAKE_SYSTEM_PROCESSOR}")
    endif()

    cb_normalize_architecture("${raw_target_arch}" target_arch)

    # Preserve the semantics of our named baselines. Additional compiler-specific
    # ISA and tuning values are validated by the selected compiler below.
    if(CB_CPU_TARGET MATCHES "^(x86-64-v3|x86-64-avx2)$")
        set(required_arch "x86-64")
    elseif(CB_CPU_TARGET STREQUAL "armv8-a")
        set(required_arch "arm64")
    else()
        set(required_arch "")
    endif()

    if(required_arch AND NOT target_arch STREQUAL required_arch)
        message(FATAL_ERROR
            "CylinderBank: CPU target '${CB_CPU_TARGET}' requires '${required_arch}', "
            "but the toolchain targets '${raw_target_arch}'."
        )
    endif()

    if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        if(NOT CB_CPU_TUNE STREQUAL "generic")
            message(FATAL_ERROR
                "CylinderBank: Native MSVC does not implement CB_CPU_TUNE='${CB_CPU_TUNE}'."
            )
        endif()

        if(CB_CPU_TARGET STREQUAL "x86-64-avx2")
            # MSVC's AVX2 policy is not an exact x86-64-v3 ISA contract.
            list(APPEND cpu_flags "/arch:AVX2")
        else()
            message(FATAL_ERROR
                "CylinderBank: Native MSVC does not implement CB_CPU_TARGET='${CB_CPU_TARGET}'."
            )
        endif()

    elseif((CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU"
            AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
           OR (CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
               AND CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
        if(CB_CPU_TARGET STREQUAL "x86-64-avx2")
            message(FATAL_ERROR "CylinderBank: x86-64-avx2 is the native MSVC ISA policy.")
        endif()

        set(flag_prefix "")
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            set(flag_prefix "/clang:")
        endif()

        if(NOT CB_CPU_TARGET STREQUAL "generic")
            list(APPEND cpu_flags "${flag_prefix}-march=${CB_CPU_TARGET}")
        endif()

        if(NOT CB_CPU_TUNE STREQUAL "generic")
            list(APPEND cpu_flags "${flag_prefix}-mtune=${CB_CPU_TUNE}")
        endif()

    else()
        message(FATAL_ERROR
            "CylinderBank: Explicit CPU policies are not supported for "
            "${CMAKE_SYSTEM_NAME} / ${CMAKE_CXX_COMPILER_ID} / "
            "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}."
        )
    endif()

    # Probe the complete combination. This verifies compiler acceptance, not
    # runtime CPU compatibility. Cache by compiler, target and option set.
    string(JOIN "|" probe_context
        "${CMAKE_CXX_COMPILER}" "${CMAKE_CXX_COMPILER_ID}" "${CMAKE_CXX_COMPILER_VERSION}"
        "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}" "${CMAKE_CXX_COMPILER_TARGET}"
        "${CMAKE_SYSTEM_NAME}" "${raw_target_arch}" "${CMAKE_SYSROOT}"
        "${CMAKE_BUILD_TYPE}" "${CMAKE_TRY_COMPILE_CONFIGURATION}"
        "${CMAKE_CXX_FLAGS}" "${CMAKE_CXX_FLAGS_DEBUG}" "${CMAKE_CXX_FLAGS_RELEASE}"
        "${CMAKE_CXX_FLAGS_RELWITHDEBINFO}" "${CMAKE_CXX_FLAGS_MINSIZEREL}"
        "${cpu_flags}"
    )
    string(SHA256 probe_key "${probe_context}")
    set(probe_result "CB_CPU_FLAGS_SUPPORTED_${probe_key}")

    list(JOIN cpu_flags " " cpu_flags_description)

    cmake_push_check_state(RESET)
    set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
    check_cxx_compiler_flag("${cpu_flags}" ${probe_result})
    cmake_pop_check_state()

    if(NOT ${probe_result})
        message(FATAL_ERROR
            "CylinderBank: ${CMAKE_CXX_COMPILER_ID} rejected CPU options "
            "'${cpu_flags_description}' for '${raw_target_arch}'."
        )
    endif()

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
