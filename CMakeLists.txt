cmake_minimum_required(VERSION 3.31)

set_property(
    DIRECTORY APPEND PROPERTY
    CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/.version"
)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/.version" CYLINDERBANK_VERSION)
string(STRIP "${CYLINDERBANK_VERSION}" CYLINDERBANK_VERSION)

project(
    CylinderBank
        VERSION "${CYLINDERBANK_VERSION}"
        LANGUAGES C CXX
)

configure_file(
    "cmake/templates/version.hpp.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/include/CylinderBank/version.hpp"
    @ONLY
)

set(CB_CXX_STANDARD 23 CACHE STRING "C++ standard")
set_property(
    CACHE CB_CXX_STANDARD
    PROPERTY STRINGS 23 26
)

set(CB_CPU_TARGET "generic" CACHE STRING "CPU instruction set target")
set_property(
    CACHE CB_CPU_TARGET
    PROPERTY STRINGS generic x86-64-v3 x86-64-avx2 armv8-a
)

set(CB_CPU_TUNE "generic" CACHE STRING "CPU microarchitecture tuning")

set_property(
    CACHE CB_CPU_TUNE
    PROPERTY STRINGS generic cortex-a72
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake/")

include(cb_check_requirements)
cb_check_target_width()
cb_check_cxx_standard()
cb_check_compiler_version()

include(cb_configure_target)
cb_resolve_cpu_compile_options(CB_CPU_COMPILE_OPTIONS)

find_package(Threads REQUIRED)

# We don't currently use modules, and LLVM and MSVC seem to want to fight over them, so.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(CB_ENABLE_VULKAN "Build CylinderBank Vulkan backend" ON)
option(CB_ENABLE_SANDBOX "Build CylinderBank sandbox application" OFF)
option(CB_ENABLE_VULKAN_INTEGRATION_TESTS "Enable CylinderBank Vulkan integration tests" OFF)
option(CB_ENABLE_ASAN  "Enable AddressSanitizer"          OFF)
option(CB_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
option(CB_ENABLE_VULKAN_WSI_TESTS "Enable Vulkan window system integration tests" OFF)

include(CTest)

cb_initialize_sanitizers()

if(CB_ENABLE_VULKAN AND
   (CB_ENABLE_SANDBOX OR
    (BUILD_TESTING AND CB_ENABLE_VULKAN_INTEGRATION_TESTS)))

    include(triangle_shaders)
endif()

if(CB_ENABLE_VULKAN)
    add_subdirectory(src/backends/vulkan/)
endif()

 if(CB_ENABLE_SANDBOX)
     add_subdirectory(apps/sandbox/)
 endif()

if(BUILD_TESTING)
    add_subdirectory(tests/)
endif()
