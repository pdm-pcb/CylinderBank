include(fetch_sdl3)
fetch_sdl3()

add_executable(
    cylinderbank_sandbox
    "src/main.cpp"
    "src/SDLVideo.cpp"
)

target_link_libraries(
    cylinderbank_sandbox
    PRIVATE
        SDL3::SDL3
        CylinderBank::Vulkan
)

cb_configure_target(cylinderbank_sandbox)