# Roadmap

Milestones are ordered by dependency, and everything is aspirational.

## Standing objectives

- Idiomatic C++23; adopt C++26 features as toolchain support permits
- Test-driven development, appropriate integration tests, and reproducible builds
- Explicit ownership, maintainable interfaces, and measurable performance
- Consumable CMake libraries with optional subsystems and documented dependencies
- Vulkan first; additional graphics backends for funsies

## Platform targets

| Tier | Platforms | Architecture |
| --- | --- | --- |
| Primary | Windows, Linux | x86_64 |
| Secondary | Raspbian (Pi 4/5) | ARM64 |
| Secondary | Steam Deck | x86_64 |
| Expansion | Android, Steam Frame | ARM64 |

Validate primary platforms continuously and secondary platforms at relevant milestones. Expansion platforms remain design constraints until actively supported. Feature availability depends on hardware, drivers, and runtimes.

## M1 — Vulkan foundation

- [x] Instance, validation, physical device, logical device, and queues
- [x] Command pools, command buffers, submission, and fences
- [ ] VMA, buffer allocation, memory mapping, and transfers
- [ ] Images, image views, layouts, transitions, and pipeline barriers
- [ ] Shader compilation, graphics pipelines, and dynamic rendering
- [ ] Offscreen rendering and readback
- [ ] Window surfaces, swapchains, and presentation
- [ ] Semaphores, frames in flight, and swapchain recreation
- [ ] Hello, Triangle
- [ ] Clean build instructions and basic Windows/Linux CI

**Exit:** Render a triangle in a resizable window on both primary platforms, with passing tests and no unexpected validation errors.

## M2 — Interactive rendering sandbox

- [ ] Depth testing, textures, samplers, and mipmaps
- [ ] Math utilities, transforms, projections, and free-flight camera
- [ ] Keyboard, mouse, gamepad, and action-based input
- [ ] Independent frame/simulation clocks; pause, single-step, time scaling
- [ ] Dear ImGui, RenderDoc capture support, Tracy, and GPU timing
- [ ] Configurable logging, diagnostic console, and user-facing error reporting
- [ ] Installable CMake package, exported targets, and independent consumer tests

**Exit:** Navigate, inspect, pause, and profile a textured scene; build a separate application against CylinderBank.

## M3 — Model and material viewer

- [ ] glTF 2.0 meshes and materials; KTX2 textures
- [ ] Blinn-Phong lighting; directional, point, and spot lights
- [ ] Skyboxes, normal mapping, metallic-roughness PBR, and image-based lighting
- [ ] Basic shadow maps, PCF, and MSAA
- [ ] Linear color workflow, HDR intermediates, and tone mapping
- [ ] Material and lighting inspection UI

**Exit:** Load and inspect Blender-exported models under configurable lighting and environments.

## M4 — Scene renderer

- [ ] World/entity representation, transforms, scene hierarchy, and asset IDs
- [ ] Multiple views, offscreen rendering, and render-pass organization
- [ ] Cascaded shadow maps, ambient occlusion, frustum culling, LODs, and instancing
- [ ] Skeletal animation, morph targets, and animation blending
- [ ] Asynchronous asset loading, caching, GPU uploads, and deferred destruction
- [ ] Job scheduling, parallel command recording, and scene serialization
- [ ] Render graph if warranted by pass complexity

**Exit:** Render and animate a complex scene with measurable visibility optimizations and asynchronous asset loading.

## M5 — Physics laboratory

- [ ] Geometry queries, collision primitives, broad/narrow phase, and raycasts
- [ ] Rigid-body dynamics, gravity, integration, collision response, and constraints
- [ ] Particle systems and debug visualization
- [ ] Headless fixed-step simulation, snapshots, and replay

**Exit:** Interactively manipulate, pause, step, save, and restore a physical simulation; run it without a renderer.

## M6 — Procedural terrain

- [ ] Seeded generation, noise, height maps, and terrain meshes
- [ ] Elevation/slope-based texturing, chunk streaming, LODs, and terrain collision
- [ ] Large-world coordinates and precision management
- [ ] Compute-based generation and hydraulic/thermal erosion experiments

**Exit:** Explore a reproducible, streamed procedural landscape larger than the visible region.

## M7 — Living wilderness

- [ ] Biomes, procedural vegetation, day/night cycle, and atmospheric scattering
- [ ] Weather, wind, volumetric clouds/fog, and volumetric shadows
- [ ] Water rendering, rivers, lakes, hydrology, and terrain evolution
- [ ] Spatial audio and environmental simulation
- [ ] Persist world seeds, modifications, and simulation state

**Exit:** Explore a changing wilderness with independent camera and simulation controls.

## M8 — Advanced rendering and compute

- [ ] GPU-driven rendering, indirect draws, descriptor indexing, and GPU culling
- [ ] Motion vectors, temporal rendering, TAA, and optional upscaling (e.g. FSR)
- [ ] Optional ray queries, ray-tracing pipelines, and global illumination
- [ ] GPU particles, fluid simulation, and asynchronous compute where beneficial
- [ ] HDR display output and hardware-specific optimization

**Exit:** Compare selectable rendering techniques against visual references and performance measurements.

## M9 — Portability and XR

- [ ] Validate ARM64, Raspberry Pi, Steam Deck, and Android deployment
- [ ] Tile-friendly render paths and resource-budget/performance profiles
- [ ] Touch, trackpad, gyro, and haptic input where supported
- [ ] OpenXR lifecycle, stereoscopic views, and Steam Frame spatial controllers
- [ ] Alternative graphics backend proof of concept (OpenGL/ES or Direct3D; TBD)

**Exit:** Run a substantial demo across multiple hardware classes and an XR demo on a supported runtime.

## M10 — Application experiments

- [ ] Procedural city: roads, buildings, traffic, navigation, and NPC/agent simulation
- [ ] Space simulation: orbital mechanics, reference frames, six-degree-of-freedom dynamics, and AI
- [ ] Scientific visualization and graphics research demos
- [ ] Networking experiments: headless server, authoritative state, replication, and interpolation (TBD)
- [ ] Application-facing UI beyond ImGui if needed

**Exit:** Develop substantial applications against the public engine interface rather than modifying engine internals for application-specific behavior.

## Parallel track — Library engineering

| Milestones | Deliverables |
| --- | --- |
| M1 | Target-scoped CMake, namespaced targets, explicit dependencies, build diagnostics, CI |
| M2 | Public headers, install/export rules, relocatable package configuration, `add_subdirectory`/`FetchContent` and `find_package` tests |
| M3–4 | Static/shared builds, symbol visibility, offline builds, subsystem selection, API docs, tagged releases and changelog |
| M5+ | Cross-platform packages, downstream application CI, deprecation policy, package managers, and plugin ABI if justified |

## Definition of done, per-milestone

- [ ] Public behavior, invariants, and ownership are clear
- [ ] Appropriate unit, integration, regression, or visual tests pass
- [ ] No unexpected validation errors; performance-sensitive changes are measurable
- [ ] Relevant platform and downstream build configurations remain functional
- [ ] Public interfaces, build changes, and significant decisions are documented
