# CI and local validation

## CI matrix

| Configure preset | Environment | Build | Integration | Sanitizers |
| --- | --- | --- | --- | --- |
| `ci-linux-gcc14` | Ubuntu 24.04 / GCC 14.2+ (14.x) | Debug | lavapipe | — |
| `ci-linux-gcc-modern` | Ubuntu 26.04 / GCC 16.2+ | Release | — | — |
| `ci-linux-gcc14-sanitized` | Ubuntu 24.04 / GCC 14.2+ (14.x) | RelWithDebInfo | lavapipe | ASan + UBSan |
| `ci-linux-clang-sanitized` | Ubuntu 26.04 / Clang 22 | RelWithDebInfo | — | ASan + UBSan |
| `ci-windows-msvc-1944` | Windows Server 2022 / MSVC 19.44 | Debug | — | — |
| `ci-windows-msvc-modern` | Windows Server 2025 / MSVC 19.50+ | Release | — | — |
| `ci-windows-msvc-sanitized` | Windows Server 2025 / MSVC 19.50+ | RelWithDebInfo | — | ASan |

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
cmake --workflow --preset linux-gcc-debug-workflow --fresh

# Validate the native platform matrix
cmake -P scripts/test_all.cmake

# Delete build directories before validating
cmake -DCB_CLEAN=ON -P scripts/test_all.cmake
```

The local matrix covers GCC and Clang on Linux, and MSVC and Clang-cl
on Windows, including sanitized configurations.

## Reproducing CI

```sh
cmake --workflow --preset ci-linux-gcc14-workflow --fresh
```

Use the corresponding compiler, SDK, and runtime. For lavapipe, set
`VK_DRIVER_FILES` to its ICD manifest. Individual Windows workflows
require an initialized x64 developer environment.

Workflow presets omit CI-specific provisioning and result verification.

## Coverage limitations

Local hardware testing complements software Vulkan CI. Presentation,
multiple physical GPU drivers, and non-x86-64 platforms are not yet
covered by CI.