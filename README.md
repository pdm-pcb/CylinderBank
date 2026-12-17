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
| MSVC / toolchain | 19.44 (2022) |
| Vulkan SDK (for building) | 1.4 |
| Vulkan runtime | 1.3 |
| Host register / pointer size | 64 bits  |
| CPU architecture| x86-64-v3 | 
| OS | Linux or Windows | 

### Experimental / Planned Development
| Component | Notes |
| -------- | -------- |
| C++| Using C++26 as toolchain maturity evolves is a development and learning goal.|
| Clang / Clang-cl | Currently used in presets, but I don't yet know what the minimum version is. |
| CPU Architecture| ARM64: Raspberry Pi 4/5 specific demos, mobile demos|
| OS| Android, x86 and ARM SteamOS, and maybe MacOS|

### Automated Testing Coverage
| Toolchain         | Target        | Unit tests | Integration tests |
| --------            | --------      | --------   | -------- |
| GCC 14.2      | Linux         | CI         | CI (lavapipe) |
| Modern GCC (16.2)   | Linux         | CI         | Local only |
| Clang               | Linux         | Local only | Local only |
| MSVC 19.44  | Windows       | CI         | Local only |
| Modern MSVC (14.52)| Windows       | CI         | Local only |
| Clang-cl            | Windows       | Local only | Local only |

If you want to run local tests, that's what `test_all.cmake` is for. From the root of the project, you can run `cmake -P scripts/test_all.cmake` and it'll build debug and release with GCC and Clang on Linux or CL and Clang-cl on Windows, running all unit and integration tests in all four configurations.

## Docs

- [Roadmap](docs/ROADMAP.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Research backlog](docs/RESEARCH.md)
- [Architectural decision records](docs/ADR/README.md)

## Building

I'm aiming for self-contained CMake for ease of building. `CMakePresets.json` contains the presets I use during development.