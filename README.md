# CylinderBank

An experimental C++ engine for real-time rendering and interactive simulation. Eventually.

## Status

Slowly building up the foundations.

## Compatibility
CylinderBank is for learning, but I also want to be able to share it. From that, these are current requirements, as well as areas of ongoing work.

### Minimum Requirements
| Component | Version |
| -------- | -------- |
| CMake | 3.31 |
| C++ | C++23 |
| GCC | 14.2 |
| MSVC / toolchain | 19.44 (2022) / 14.44 |
| Vulkan SDK (for building) | 1.4 |
| Vulkan runtime | 1.3 |
| Host register / pointer size | 64 bits |
| CPU architecture| x86-64-v3| 
| OS | Linux or Windows| 

### Experimental / Planned Development
| Component | Notes |
| -------- | -------- |
| C++| Using C++26 as toolchain maturity evolves is a development and learning goal.|
| Clang / Clang-cl | Currently used in presets, but I don't yet know what the minimum version is. |
| CPU Architecture| ARM64: Raspberry Pi 4/5 specific demos, mobile demos|
| OS| Android, x86 and ARM SteamOS, and maybe MacOS|

Minimum requirements are part of automated testing.

## Docs

- [Roadmap](docs/ROADMAP.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Research backlog](docs/RESEARCH.md)
- [Architectural decision records](docs/ADR/README.md)

## Building

I'm aiming for self-contained CMake for ease of building. `CMakePresets.json` contains the presets I use during development.