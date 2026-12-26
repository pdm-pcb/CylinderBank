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
| MSVC| 19.44 (2022) |
| Vulkan SDK (for building) | 1.4 |
| Vulkan runtime | 1.3 |
| Target register / pointer size | 64 bits  |
| CPU architecture | x86-64 (x86-64-v3 and up) |
| OS | Linux or Windows | 

### Experimental / Planned Development
| Component | Notes |
| -------- | -------- |
| C++26| Modernizing my own C++ knowledge as I go|
| Clang / Clang-cl | Clang 22 sanitizer CI; Clang and Clang-cl local validation; no declared minimum |
| CPU Architecture| ARM64: Raspberry Pi 4/5 specific demos, mobile demos|
| OS| Android, x86 and ARM SteamOS, and maybe MacOS|

## Building
I'm aiming for self-contained CMake for ease of building. `CMakePresets.json` contains the presets I use during development. If you've got RTSS/Afterburner running, there's a good chance you'll get validation warnings messages.

## Automated testing
Run `cmake -P scripts/test_all.cmake` from the repository root for local validation of all supported development presets. Individual configurations can also be run with CMake workflow presets. This assumes you've got Ninja for builds, GCC and LLVM on x86-64 Linux, GCC on experimental ARM64 Linux, and MSVC and Clang-CL on x86-64 Windows. If you are on Windows, `test_all.cmake` will bootstrap a developer terminal's environment for you.

## Docs
- [Roadmap](docs/ROADMAP.md)
- [CI and local validation](docs/CI.md)
- [Architecture](docs/ARCHITECTURE.md)
- [Research backlog](docs/RESEARCH.md)
- [Architectural decision records](docs/ADR/README.md)

