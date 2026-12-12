include(FetchContent)

function(fetch_vma)
    if(TARGET GPUOpen::VulkanMemoryAllocator)
        return()
    endif()

    FetchContent_Declare(
        VulkanMemoryAllocator SYSTEM
        GIT_REPOSITORY
        https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator.git
        GIT_TAG 0f1a757da579831283413295cc7f3b47eb521c77 # 2026-10-25
        FIND_PACKAGE_ARGS 3.5 CONFIG
    )

    message(STATUS "${CMAKE_PROJECT_NAME}: Fetching VMA...")
    FetchContent_MakeAvailable(VulkanMemoryAllocator)
endfunction()