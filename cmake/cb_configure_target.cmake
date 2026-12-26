include(cb_configure_target_arch)
include(cb_configure_target_sanitizers)

function(cb_configure_target target)
    set_target_properties(
        ${target}
        PROPERTIES
            CXX_STANDARD ${CB_CXX_STANDARD}
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS OFF
    )

    target_compile_features(
        ${target}
        PUBLIC
            cxx_std_${CB_CXX_STANDARD}
    )

    if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "GNU")
        target_compile_options(
            ${target} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )

#        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
#            target_compile_options(
#                ${target} PRIVATE
#                    -Wno-missing-field-initializers
#            )
#        elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(Apple)?Clang$")
#            target_compile_options(
#                ${target} PRIVATE
#                    -Wno-missing-designated-field-initializers
#            )
#        endif()

    elseif(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
        if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
            target_compile_options(
                ${target} PRIVATE
                    /W4
                    /permissive-
                    /external:W0

                    /w45267  # Deprecated implicit copy operations
                    /w45263  # Move inhibits copy elision
                    /we5262  # Implicit switch fallthrough
                    /w44545  # Expression before comma has no effect
                    /w44555  # Expression has no side effects
            )

            if(CMAKE_GENERATOR MATCHES "^Visual Studio")
                target_compile_options(${target} PRIVATE /MP)
            endif()
        elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
            target_compile_options(
                ${target} PRIVATE
                    /W4
                    /clang:-Wpedantic
            )
        endif()
    endif()

    cb_configure_target_arch(${target})
    cb_configure_target_sanitizers(${target})
endfunction()
