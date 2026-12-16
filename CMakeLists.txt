cmake_minimum_required(VERSION 3.31)

project(
    CylinderBank
    VERSION 0.1.0
    LANGUAGES C CXX
)

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "CylinderBank requires a 64-bit build environment.")
endif()

# We don't currently use modules, and LLVM and MSVC seem to want to fight over them, so.
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(CB_ENABLE_VULKAN    "Build CylinderBank Vulkan backend"               ON)
option(CB_ENABLE_SANDBOX   "Build CylinderBank sandbox application"          ON)
option(CB_ENABLE_GPU_TESTS "Enable CylinderBank graphics integration tests" OFF)

set(CB_CXX_STANDARD 23 CACHE STRING "C++ standard")
set_property(
    CACHE CB_CXX_STANDARD
    PROPERTY STRINGS 23 26
)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake/")

include(CTest)
include(cb_configure_target)

find_package(Threads REQUIRED)

if(CB_ENABLE_VULKAN)
    add_subdirectory(src/backends/vulkan/)
endif()

 if(CB_ENABLE_SANDBOX)
     add_subdirectory(apps/sandbox/)
 endif()

if(BUILD_TESTING)
    add_subdirectory(tests/)
endif()
