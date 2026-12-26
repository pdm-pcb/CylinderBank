# CI and local validation

## CI matrix

| Configure preset | Environment | Build | Integration | Sanitizers |
| --- | --- | --- | --- | --- |
| `ci-linux-x86-64-gcc14` | Ubuntu 24.04 / GCC 14.2+ (14.x) | Debug | lavapipe | — |
| `ci-linux-x86-64-gcc-modern` | Ubuntu 26.04 / GCC 16.2+ | Release | — | — |
| `ci-linux-x86-64-gcc14-sanitized` | Ubuntu 24.04 / GCC 14.2+ (14.x) | RelWithDebInfo | lavapipe | ASan + UBSan |
| `ci-linux-x86-64-clang-sanitized` | Ubuntu 26.04 / Clang 22 | RelWithDebInfo | — | ASan + UBSan |
| `ci-windows-x86-64-msvc-1944` | Windows Server 2022 / MSVC 19.44 | Debug | — | — |
| `ci-windows-x86-64-msvc-modern` | Windows Server 2025 / MSVC 19.50+ | Release | — | — |
| `ci-windows-x86-64-msvc-sanitized` | Windows Server 2025 / MSVC 19.50+ | RelWithDebInfo | — | ASan |

All configurations build the Vulkan backend and run unit tests using C++23
and generic x86-64. Compiler versions and test results are independently verified.

CI is manually dispatched. See [ci.yml](../.github/workflows/ci.yml),
[composite actions](../.github/actions/), and [CI scripts](../scripts/ci/)
for implementation details.

## Testing policy

- Unit tests verify CPU-side algorithms, policies, and invariants.
- Integration tests verify Vulkan resource lifetimes, synchronization,
  and execution.
- Unexpected validation warnings, errors, and dropped diagnostic messages
  fail integration tests.
- Offscreen rendering tests verify actual pixel contents, using exact
  comparisons where deterministic and tolerances where appropriate.
- Generated images support visual inspection rather than automated
  pass/fail decisions.
- Linux ASan integration tests disable leak detection due to external
  driver allocations.

Integration tests are enabled with `CB_ENABLE_VULKAN_INTEGRATION_TESTS`
and require a Vulkan 1.3+ device, validation layers, and `glslc`.

The CTest integration test launcher sets:

```text
VK_VALIDATION_VALIDATE_SYNC=1
DISABLE_RTSS_LAYER=1
```

Replicate this environment when running integration tests directly.

## Local development

Use the configure, build, and test presets for incremental development.
Run workflows for clean validation.

```sh
# List available workflows
cmake --workflow --list-presets

# Validate one configuration
cmake --workflow --preset linux-x86-64-gcc-debug-workflow --fresh

# Validate the native platform matrix
cmake -P scripts/test_all.cmake

# Delete build directories before validating
cmake -DCB_CLEAN=ON -P scripts/test_all.cmake
```

The local matrix covers GCC and Clang on x86-64 Linux, and MSVC and
Clang-cl on x86-64 Windows, including sanitized configurations.
ARM64 Linux runs GCC Debug and Release with WSI tests disabled for now,
two build jobs, and one test job.

### CPU policies

Native development presets use platform-architecture-compiler-configuration
names. Hidden ISA and tuning presets are independent of toolchain selection:

- `generic`: use toolchain defaults (CI and preset-free builds).
- `x86-64-v3`: GCC, Clang, and clang-cl use the x86-64-v3 ISA level.
- `x86-64-avx2`: native MSVC uses `/arch:AVX2`, not an exact v3 contract.
- `armv8-a`: GCC/Clang on ARM64 Linux use `-march=armv8-a`.
  Optional Cortex-A72 tuning adds `-mtune=cortex-a72`.

`CB_CPU_TARGET` and `CB_CPU_TUNE` select code-generation policy, not the
target architecture or ABI. The compiler/toolchain selects those.
For example, explicitly tune a Pi 4 build without raising the ISA baseline:

```sh
cmake --preset linux-arm64-gcc-release -DCB_CPU_TUNE=cortex-a72
cmake --build --preset linux-arm64-gcc-release-build
```

Alternatively, a local user preset can inherit `tune-cortex-a72` before
`linux-arm64-gcc-release` (earlier parents win conflicts).
Renamed x86-64 presets use new build directories; old ones are no longer
part of the local validation matrix.

## Reproducing CI

```sh
cmake --workflow --preset ci-linux-x86-64-gcc14-workflow --fresh
```

Use the corresponding compiler, SDK, and runtime. For lavapipe, set
`VK_DRIVER_FILES` to its ICD manifest. Individual Windows workflows
require an initialized x64 developer environment.

Workflow presets omit CI-specific provisioning and result verification.

## Coverage limitations

Local hardware testing complements software Vulkan CI. Presentation,
multiple physical GPU drivers, and non-x86-64 platforms are not yet
covered by CI.