function(cb_initialize_sanitizers)
    if(NOT CB_ENABLE_ASAN AND NOT CB_ENABLE_UBSAN)
        return()
    endif()

    add_library(cb_sanitizers INTERFACE)

    if(CMAKE_SYSTEM_NAME STREQUAL "Linux"
        AND CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang)$"
        AND CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")

        set(sanitizers)

        if(CB_ENABLE_ASAN)
            list(APPEND sanitizers address)
        endif()

        if(CB_ENABLE_UBSAN)
            list(APPEND sanitizers undefined)
        endif()

        list(JOIN sanitizers "," sanitizer_flags)

        target_compile_options(
            cb_sanitizers
            INTERFACE
                "-fsanitize=${sanitizer_flags}"
                -fno-omit-frame-pointer
        )

        target_link_options(
            cb_sanitizers
            INTERFACE
                "-fsanitize=${sanitizer_flags}"
        )

        if(CB_ENABLE_UBSAN)
            target_compile_options(
                cb_sanitizers
                INTERFACE
                    -fno-sanitize-recover=undefined
            )
        endif()

        elseif(CMAKE_SYSTEM_NAME STREQUAL "Windows"
            AND CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")

            if(CB_ENABLE_UBSAN)
                message(FATAL_ERROR "Native MSVC does not support UBSan")
            endif()

            if(NOT CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
                message(FATAL_ERROR
                        "CylinderBank's MSVC ASan configuration "
                        "currently requires RelWithDebInfo")
            endif()

            target_compile_options(cb_sanitizers INTERFACE /fsanitize=address)
            target_link_options(cb_sanitizers INTERFACE /INCREMENTAL:NO)
    else()
        message(FATAL_ERROR
            "CylinderBank: Sanitizers are not yet supported for "
            "${CMAKE_SYSTEM_NAME} / "
            "${CMAKE_CXX_COMPILER_ID} / "
            "${CMAKE_CXX_COMPILER_FRONTEND_VARIANT}"
        )
    endif()

    message(STATUS
        "CylinderBank: Sanitizers: "
        "ASan=${CB_ENABLE_ASAN}, "
        "UBSan=${CB_ENABLE_UBSAN}"
    )
endfunction()

function(cb_configure_target_sanitizers target)
    if(TARGET cb_sanitizers)
        target_link_libraries(${target} PRIVATE cb_sanitizers)
    endif()
endfunction()