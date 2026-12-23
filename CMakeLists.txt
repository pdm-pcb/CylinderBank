cmake_minimum_required(VERSION 3.31)

project(
    CylinderBank
    VERSION 0.1.0
    LANGUAGES C CXX
)

find_package(Threads REQUIRED)

set(CB_CXX_STANDARD 23 CACHE STRING "C++ standard")
set_property(
    CACHE CB_CXX_STANDARD
    PROPERTY STRINGS 23 26
)

set(CB_CPU_TARGET "generic" CACHE STRING "CPU instruction set target")
set_property(
    CACHE CB_CPU_TARGET
    PROPERTY STRINGS generic x86-64-v3
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake/")

include(cb_check_requirements)
cb_check_target_width()
cb_check_cxx_standard()
cb_check_compiler_version()

# We don't currently use modules, and LLVM and MSVC seem to want to fight over them, so.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(CB_ENABLE_VULKAN "Build CylinderBank Vulkan backend" ON)
option(CB_ENABLE_SANDBOX "Build CylinderBank sandbox application" OFF)
option(CB_ENABLE_VULKAN_INTEGRATION_TESTS "Enable CylinderBank Vulkan integration tests" OFF)
option(CB_ENABLE_ASAN  "Enable AddressSanitizer"          OFF)
option(CB_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)

include(CTest)

include(cb_configure_target)
cb_initialize_sanitizers()

if(CB_ENABLE_VULKAN)
    add_subdirectory(src/backends/vulkan/)
endif()

 if(CB_ENABLE_SANDBOX)
     add_subdirectory(apps/sandbox/)
 endif()

if(BUILD_TESTING)
    add_subdirectory(tests/)
endif()
