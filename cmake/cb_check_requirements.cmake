function(cb_check_target_width)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
        message(FATAL_ERROR
            "CylinderBank requires a 64-bit build environment; "
            "current target has ${CMAKE_SIZEOF_VOID_P} byte pointers."
        )
    endif()
endfunction()

function(cb_check_cxx_standard)
    if(NOT CB_CXX_STANDARD MATCHES "^(23|26)$")
        message(FATAL_ERROR
            "CylinderBank supports C++23 and C++26; "
            "requested C++${CB_CXX_STANDARD}."
        )
    endif()

    if(NOT "cxx_std_${CB_CXX_STANDARD}" IN_LIST CMAKE_CXX_COMPILE_FEATURES)
        message(FATAL_ERROR
            "CylinderBank requires C++${CB_CXX_STANDARD} for this build; "
            "${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION} "
            "with CMake ${CMAKE_VERSION} supports language modes "
            "through C++${CMAKE_CXX_STANDARD_LATEST}."
        )
    endif()

    message(STATUS "CylinderBank: Building with C++${CB_CXX_STANDARD}")
endfunction()

function(cb_check_compiler_version)
    set(minimum_version "")

    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(minimum_version "14.2")
        set(compiler_name "GCC")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        set(minimum_version "19.44")
        set(compiler_name "MSVC")
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        set(minimum_version "19")
        if(CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
            set(compiler_name "Clang-cl")
        else()
            set(compiler_name "Clang")
        endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
        set(compiler_name "AppleClang")
    else()
        message(WARNING
            "CylinderBank has not established support for "
            "${CMAKE_CXX_COMPILER_ID}."
        )
        return()
    endif()

    if(NOT minimum_version)
        message(STATUS
            "CylinderBank: Minimum supported ${compiler_name} version not yet established; "
            "found ${CMAKE_CXX_COMPILER_VERSION}."
        )
        return()
    endif()

    if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS minimum_version)
        message(FATAL_ERROR
            "CylinderBank requires ${compiler_name} ${minimum_version} or newer; "
            "found ${CMAKE_CXX_COMPILER_VERSION}."
        )
    endif()

    message(STATUS
        "CylinderBank: ${compiler_name} ${CMAKE_CXX_COMPILER_VERSION} satisfies "
        "minimum version ${minimum_version}."
    )
endfunction()