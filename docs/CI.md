# CI and local validation

`ci.yml` describes the runner, compiler, and test coverage. Composite actions in `.github/actions/` implement platform validation and shared SDK provisioning. `scripts/ci/` contains SDK/driver provisioning and independent compiler/test-result verification. The workflow is manually dispatched; SDK downloads are cached and checksum-verified on every use.

## CI matrix

| Job / configure preset | Environment | Build | Unit | Integration | Sanitizers |
| --- | --- | --- | --- | --- | --- |
| `ci-linux-gcc14` | Ubuntu 24.04 / GCC 14.2+ within 14.x | Debug | Yes | lavapipe | — |
| `ci-linux-gcc-modern` | Ubuntu 26.04 / `gcc:latest` (16.2+) | Release | Yes | — | — |
| `ci-linux-gcc14-sanitized` | Ubuntu 24.04 / GCC 14.2+ within 14.x | RelWithDebInfo | Yes | lavapipe | ASan + UBSan |
| `ci-linux-clang-sanitized` | Ubuntu 26.04 / Clang 22.x | RelWithDebInfo | Yes | — | ASan + UBSan |
| `ci-windows-msvc-1944` | Windows Server 2022 / MSVC 19.44.x | Debug | Yes | — | — |
| `ci-windows-msvc-modern` | Windows Server 2025 / MSVC 19.50+ | Release | Yes | — | — |
| `ci-windows-msvc-sanitized` | Windows Server 2025 / MSVC 19.50+ | RelWithDebInfo | Yes | — | ASan |

All CI builds target generic x86-64, C++23, and compile the Vulkan backend and sandbox. The GCC 14 Debug and sanitized jobs build once, then run unit and integration suites separately. Unit tests use four CTest workers; integration tests use four in Debug and one under sanitizers. CI verifies compiler metadata after configuration and rejects missing, skipped, or failed tests through JUnit results. Linux ASan integration tests disable leak detection because external driver/library allocations can be reported at exit; other ASan and UBSan checks remain active.

The compiler floors are GCC 14.2 and MSVC 19.44. Clang 22.x is the selected CI toolchain, not a minimum support promise. CMake 3.31 is the declared minimum; not all runners are pinned to that exact CMake version. Dedicated Clang-cl, libc++, PCH-free, and Windows software Vulkan CI are deferred. Local hardware integration tests complement lavapipe; CI does not validate presentation or multiple physical GPU drivers.

## Local development

Use the existing configure/build/test presets in CLion for incremental development. `cmake -P scripts/test_all.cmake` runs the native platform matrix with fresh configuration and clean compilation; it initializes the x64 Visual Studio environment on Windows. Linux runs GCC and Clang Debug, Release, and ASan + UBSan. Windows runs MSVC Debug, Release, and ASan, plus Clang-cl Debug and Release. All local configurations run unit and Vulkan integration tests. Install the corresponding local compilers, Vulkan SDK, and Vulkan runtime first.

List available workflows with `cmake --workflow --list-presets`. Run one local clean build/test workflow (from the repository root):

```sh
cmake --workflow --preset linux-gcc-sanitized-workflow --fresh
```

On Windows, run the equivalent workflow from an x64 Visual Studio developer environment. The ordinary build presets are still incremental; only the local workflow build presets set `cleanFirst`. The matrix script selects CTest parallelism from the logical processor count (at least two). Use `cmake -DCB_CLEAN=ON -P scripts/test_all.cmake` to delete the selected build directories entirely if a fresh configure and clean build do not resolve stale artifacts.

## Reproduce a CI configuration locally

Install the compiler specified by the CI preset, the Vulkan SDK, CMake 3.31+, and Ninja. Use the appropriate OS, architecture, standard library and runtime; for exact modern GCC userspace use the same `gcc:latest` image. On Windows select the corresponding Visual Studio toolset before configuring. For Linux lavapipe jobs, install Mesa's software Vulkan driver and set `VK_DRIVER_FILES` to its ICD manifest; ensure the SDK validation layer is available. `vulkaninfo --summary` should report `DRIVER_ID_MESA_LLVMPIPE` and a Vulkan 1.3+ device. SDK, loader, and layer environment setup is host-specific; GitHub provisioning scripts expect GitHub Actions environment variables.

For a convenient configure/build/test sequence (with SDK discoverable via FindVulkan):

```sh
cmake --workflow --preset ci-linux-gcc14-workflow --fresh
```

For exact phase-level checks, or to pass explicit SDK paths as CI does:

```sh
cmake --preset ci-linux-gcc14 \
    -DVulkan_INCLUDE_DIR="$VULKAN_SDK/include" \
    -DVulkan_LIBRARY="$VULKAN_LOADER_LIBRARY"
cmake -DBUILD_DIR=build/ci-linux-gcc14 -DTOOLCHAIN=gcc -DPROFILE=minimum \
    -P scripts/ci/verify_compiler.cmake
cmake --build --preset ci-linux-gcc14-build --parallel 2
ctest --preset ci-linux-gcc14-test --parallel 4 \
    --output-junit "$PWD/build/ci-linux-gcc14/test-results.xml"
python3 scripts/ci/verify_test_results.py build/ci-linux-gcc14/test-results.xml
ctest --preset ci-linux-gcc14-integration-test --parallel 4 \
    --output-junit "$PWD/build/ci-linux-gcc14/integration-results.xml"
python3 scripts/ci/verify_test_results.py build/ci-linux-gcc14/integration-results.xml
```

Use `TOOLCHAIN=clang` without a profile for Clang, or `TOOLCHAIN=msvc` with the appropriate minimum/modern profile for MSVC. The CI actions run these same phase presets individually so compiler verification occurs before building and test suites retain separate results. Workflow presets intentionally do not include CI-only provisioning, compiler verification or JUnit verification.
