include(FetchContent)

function(fetch_sdl3)
    if(TARGET SDL3::SDL3)
        return()
    endif()

    set(SDL_TESTS OFF CACHE BOOL "Build SDL tests")
    set(SDL_EXAMPLES OFF CACHE BOOL "Build SDL examples")
    set(SDL_INSTALL OFF CACHE BOOL "SDL install targets")
    set(SDL_UNINSTALL OFF CACHE BOOL "SDL uninstall targets")
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "SDL test library")

    FetchContent_Declare(
            SDL3 SYSTEM
            GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
            GIT_TAG 4efb4a0d95e8187a77f2574d197e6843e483c5bf # 2026-11-30
            FIND_PACKAGE_ARGS 3.2 CONFIG
    )

    FetchContent_MakeAvailable(SDL3)
endfunction()