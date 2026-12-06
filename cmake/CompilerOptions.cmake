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

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(
                ${target} PRIVATE
                -Wall
                -Wextra
                -Wpedantic
        )
    elseif(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC"
       OR CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_compile_options(
            ${target} PRIVATE
            /W4
            /permissive-
        )
    endif()
endfunction()
