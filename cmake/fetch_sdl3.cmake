include(FetchContent)

function(fetch_sdl3)
    if(TARGET SDL3::SDL3)
        return()
    endif()

    if(ANDROID)
        set(SDL_SHARED ON CACHE BOOL "Build SDL as a shared library")
        set(SDL_STATIC OFF CACHE BOOL "Build SDL as a static library")
        set(SDL_ANDROID_JAR OFF CACHE BOOL "Compile Java in CylinderBank")
        set(FETCHCONTENT_TRY_FIND_PACKAGE_MODE NEVER)
    else()
        set(SDL_SHARED OFF CACHE BOOL "Build SDL as a shared library")
        set(SDL_STATIC ON CACHE BOOL "Build SDL as a static library")
    endif()

    # Good defaults
    set(SDL_TESTS        OFF CACHE BOOL "Build SDL tests")
    set(SDL_EXAMPLES     OFF CACHE BOOL "Build SDL examples")
    set(SDL_INSTALL      OFF CACHE BOOL "SDL install targets")
    set(SDL_UNINSTALL    OFF CACHE BOOL "SDL uninstall targets")
    set(SDL_TEST_LIBRARY OFF CACHE BOOL "SDL test library")

    # Required subsystems
    set(SDL_VIDEO  ON CACHE BOOL "SDL video subsystem")
    set(SDL_VULKAN ON CACHE BOOL "SDL Vulkan support")

    # Unused subsystems
    set(SDL_AUDIO    OFF CACHE BOOL "SDL audio subsystem")
    set(SDL_GPU      OFF CACHE BOOL "SDL GPU subsystem")
    set(SDL_RENDER   OFF CACHE BOOL "SDL rendering subsystem")
    set(SDL_CAMERA   OFF CACHE BOOL "SDL camera subsystem")
    set(SDL_JOYSTICK OFF CACHE BOOL "SDL joystick subsystem")
    set(SDL_HAPTIC   OFF CACHE BOOL "SDL haptic subsystem")
    set(SDL_HIDAPI   OFF CACHE BOOL "SDL HIDAPI subsystem")
    set(SDL_POWER    OFF CACHE BOOL "SDL power subsystem")
    set(SDL_SENSOR   OFF CACHE BOOL "SDL sensor subsystem")
    set(SDL_DIALOG   OFF CACHE BOOL "SDL dialog subsystem")
    set(SDL_TRAY     OFF CACHE BOOL "SDL tray subsystem")

    # Unused graphics integrations
    set(SDL_OPENGL    OFF CACHE BOOL "SDL OpenGL support")
    set(SDL_OPENGLES  OFF CACHE BOOL "SDL OpenGL ES support")
    set(SDL_OFFSCREEN OFF CACHE BOOL "SDL offscreen video driver")

    # Optional X11 integrations
    set(SDL_X11_XSCRNSAVER OFF CACHE BOOL "SDL X11 screensaver support")
    set(SDL_X11_XTEST      OFF CACHE BOOL "SDL X11 XTEST support")

    FetchContent_Declare(
        SDL3 SYSTEM
        GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
        GIT_TAG 4efb4a0d95e8187a77f2574d197e6843e483c5bf # 2026-11-30
        FIND_PACKAGE_ARGS 3.2 CONFIG
    )

    FetchContent_MakeAvailable(SDL3)

if(ANDROID)
    if(NOT TARGET SDL3::SDL3-shared OR TARGET SDL3::SDL3-static)
        message(FATAL_ERROR "Android requires the pinned shared SDL build.")
    endif()

    FetchContent_GetProperties(SDL3 SOURCE_DIR sdl_source_dir)

    set(CB_SDL_ANDROID_JAVA_DIR
        "${sdl_source_dir}/android-project/app/src/main/java" PARENT_SCOPE)
endif()
endfunction()