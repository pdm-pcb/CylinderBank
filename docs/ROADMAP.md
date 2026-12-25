# Roadmap

Milestones are roughly ordered by dependency, and everything is aspirational.

## Standing objectives

- Idiomatic C++23; adopt C++26 features as toolchain support permits
- Test-driven development, appropriate integration tests, and reproducible builds
- Explicit ownership, maintainable interfaces, and measurable performance
- Consumable CMake libraries with optional subsystems and documented dependencies
- Establish correctness and performance baselines before introducing alternative algorithms.
- Maintain reproducible demo applications and versioned runtime assets.
- Preserve headless simulation and backend-independent algorithm testing.

## Platform targets

| Tier | Platforms | Architecture |
| --- | --- | --- |
| Primary | Windows, Linux | x86_64 |
| Secondary | Raspbian (Pi 4/5) | ARM64 |
| Secondary | Steam Deck | x86_64 |
| Secondary| Android (tablet/phone) | ARM64 |
| Future | MacOS | Apple M-series |
| Future| Steam Frame | ARM64 |

## Current objectives

### M1 — Vulkan foundation
- [x] Instance, validation, physical device, logical device, and queues
- [x] Command pools, command buffers, submission, and fences
- [x] VMA, buffer allocation, memory mapping, and transfers
- [x] CI/local tests; lavapipe, sanitizers, and so on
- [x] Images, image views, layouts, transitions, and pipeline barriers
- [x] Image uploads, copies, and readback
- [x] Shader compilation and SPIR-V integration
- [x] Graphics pipelines and dynamic rendering
- [x] Offscreen rendering and output verification
- [x] Window creation, surfaces, and presentation-aware device selection
- [x] Swapchains, semaphores, and presentation
- [x] `Hello, Triangle`
- [ ] Frames in flight, deferred resource lifetimes, and swapchain recreation
- [ ] Clean build and execution instructions
- [ ] Verify standalone configuration without CMake presets on Windows and Linux
- [ ] Verify the native Visual Studio generator
- [ ] Document required toolchain environment initialization for Ninja builds
  
**Exit:** Render a triangle in a resizable window on both primary platforms, with passing tests and no validation issues.

### M1.5 — Initial portability work
- [ ] Preserve and report detailed physical-device rejection reasons
- [ ] Establish ARM64 build presets
- [ ] Build and run CylinderBank on Raspberry Pi 4
- [ ] Verify offscreen rendering on its hardware Vulkan driver
- [ ] Establish SteamOS devkit client for Steam Deck
- [ ] Deploy native Linux `Hello, Triangle` to Steam Deck
- [ ] Deploy Windows `Hello, Triangle` through Proton on Steam Deck
- [ ] Establish an Android NDK/Gradle build
- [ ] Run `Hello, Triangle` on Android 17 tablet
- [ ] Run `Hello, Triangle` on Android 17 phone
- [ ] Verify Android pause, resume, surface recreation and exit
- [ ] Platform-appropriate startup diagnostics reporting the selected physical device, negotiated Vulkan API version, and enabled validation state
- [ ] Document platform requirements and reproducible deployment procedures
- [ ] Automated engine version management and build identification
- [ ] CMake installation rules and CPack application packaging
- [ ] GitHub Actions release workflow and artifact publication
- [ ] Package checksums and automatically generated release notes

**Exit:** The same renderer produces the same triangle across all targeted hardware classes, with no unnecessary platform-specific changes to its core.

### M2 — Interactive rendering sandbox
- [ ] Depth testing and depth attachments
- [ ] Vertex/index buffers, mesh representation, and procedural geometry
- [ ] Uniform buffers, descriptor sets, push constants, and shader resource binding
- [ ] Textures, samplers, filtering, and mipmap generation
- [ ] Consolidate device feature discovery, negotiation, and enablement
- [ ] Linear color workflow, sRGB texture sampling, and display encoding
- [ ] Asset location, shader compilation, and runtime asset distribution conventions
- [ ] Math utilities, coordinate system conventions, transforms, projections, and quaternions
- [ ] Keyboard, mouse, gamepad, touch, and action-based input
- [ ] Free-flight camera and interactive 3D scene
- [ ] Independent rendering and fixed-step simulation timing; pause, single-step, and time scaling
- [ ] Headless simulation and rendering-independent simulation tests
- [ ] Configurable logging and user-facing error reporting
- [ ] Dear ImGui integration, diagnostic console, and runtime inspection tools
- [ ] Debug geometry, coordinate axes, grids, and wireframe visualization
- [ ] RenderDoc capture support, Tracy, and GPU timing
- [ ] Installable CMake package, exported targets, and independent consumer tests
- [ ] Reproducible release deployment and smoke testing on targeted platforms

**Exit:** Navigate, inspect, pause, and profile a textured 3D scene; advance its simulation independently of rendering; distribute the sandbox and build a separate application against CylinderBank.

### M2.5 — Second graphics backend proof of concept
- [ ] Direct3D 12 device and resource fundamentals
- [ ] Command recording, synchronization, swapchain, and presentation
- [ ] Shader toolchain investigation
- [ ] Reproduce a small, representative M2 demo
- [ ] Identify genuinely shared rendering policies and backend-specific mechanisms
- [ ] Compare native Vulkan, native D3D12, and appropriate Proton configurations

### M3 — Model and material viewer
- [ ] Asset identifiers, resource ownership, asset manifests, and basic asset caching
- [ ] glTF 2.0 / GLB import; meshes, primitives, accessors, and static node hierarchies
- [ ] Import validation, fallback resources, and unsupported feature reporting
- [ ] HDR render targets, exposure, and tone mapping
- [ ] Surface normals, normal transformations, and directional, point, and spotlights
- [ ] Blinn-Phong lighting as a reference implementation
- [ ] Material representation, texture bindings, and material instances
- [ ] Tangent-space mathematics and normal mapping
- [ ] Metallic-roughness PBR; emissive, occlusion, and other material maps
- [ ] Cubemaps, skyboxes, and HDR environment maps
- [ ] Image-based lighting, irradiance, and prefiltered specular environments
- [ ] Directional light shadow maps, depth bias, and PCF
- [ ] Alpha masking, transparency, and draw ordering
- [ ] MSAA and attachment resolve operations
- [ ] KTX2 textures, compression, transcoding, and device-format selection
- [ ] Material, lighting, and environment inspection UI
- [ ] Reference assets and reusable rendering regression tests
- [ ] Forward rendering performance and image-quality baselines across hardware classes

**Exit:** Load and inspect Blender-exported models with accurate materials under configurable lighting and environments; verify rendering against reference assets and establish a measured reference rendering path.

### M4 — Scene renderer
#### M4.1 — Functional scene renderer
- [ ] World/entity representation, stable identifiers, and component ownership
- [ ] Transform hierarchies, world-space transforms, and spatial bounds
- [ ] Scene construction, editing, and versioned serialization
- [ ] Renderable extraction, draw lists, and material-based sorting
- [ ] Multiple cameras, views, viewports, and reusable render targets
- [ ] Animation clips, interpolation, and animation playback
- [ ] Skeletal animation, skinning, morph targets, and animation blending
- [ ] Frustum culling and visibility testing
- [ ] Render-pass organization, resource dependencies, and transient attachments
- [ ] Cascaded shadow maps and improved shadow filtering
- [ ] Screen-space ambient occlusion and basic post-processing

**Exit:** Load, save, edit, render, and animate a complex scene through multiple independent views.

#### M4.2 — Scene scalability
- [ ] Reproducible scene scalability benchmarks and memory budgets
- [ ] Data-oriented component storage and traversal experiments
- [ ] Spatial acceleration structures where justified by visibility workloads
- [ ] Mesh LODs, instancing, and draw batching
- [ ] Asset loading states, asynchronous loading, and resource caching
- [ ] Asynchronous GPU uploads, staging resource management, and deferred destruction
- [ ] Render graph, if warranted by pass complexity
- [ ] Job scheduling and parallel command recording, where measurements justify them
- [ ] Desktop, handheld, and mobile performance characterization
- [ ] Comparative performance and resource utilization validation

**Exit:** Demonstrate measurable improvements in scene scalability, frame times, loading behavior, and memory utilization relative to M4.1.

## Future ideas

### Physics laboratory
- [ ] Geometry queries, collision primitives, broad/narrow phase, and raycasts
- [ ] Rigid-body dynamics, gravity, integration, collision response, and constraints
- [ ] Particle systems and debug visualization
- [ ] Headless fixed-step simulation, snapshots, and replay

**Exit:** Interactively manipulate, pause, step, save, and restore a physical simulation; run it without a renderer.

### Procedural terrain
- [ ] Seeded generation, noise, height maps, and terrain meshes
- [ ] Elevation/slope-based texturing, chunk streaming, LODs, and terrain collision
- [ ] Large-world coordinates and precision management
- [ ] Compute-based generation and hydraulic/thermal erosion experiments

**Exit:** Explore a reproducible, streamed procedural landscape larger than the visible region.

### Living wilderness
- [ ] Biomes, procedural vegetation, day/night cycle, and atmospheric scattering
- [ ] Weather, wind, volumetric clouds/fog, and volumetric shadows
- [ ] Water rendering, rivers, lakes, hydrology, and terrain evolution
- [ ] Spatial audio and environmental simulation
- [ ] Persist world seeds, modifications, and simulation state

**Exit:** Explore a changing wilderness with independent camera and simulation controls.

### Advanced rendering and compute
- [ ] GPU-driven rendering, indirect draws, descriptor indexing, and GPU culling
- [ ] Motion vectors, temporal rendering, TAA, and optional upscaling (e.g. FSR)
- [ ] Optional ray queries, ray-tracing pipelines, and global illumination
- [ ] GPU particles, fluid simulation, and asynchronous compute where beneficial
- [ ] HDR display output and hardware-specific optimization

**Exit:** Compare selectable rendering techniques against visual references and performance measurements.

### Portability and XR
- [ ] Tile-friendly render paths and resource-budget/performance profiles
- [ ] Touch, trackpad, gyro, and haptic input where supported
- [ ] OpenXR lifecycle, stereoscopic views, and Steam Frame spatial controllers
- [ ] Alternative graphics backend proof of concept (OpenGL/ES, Direct3D, Metal; TBD)

**Exit:** Run a substantial demo across multiple hardware classes and an XR demo on a supported runtime.

### Application experiments
- [ ] Procedural city: roads, buildings, traffic, navigation, and NPC/agent simulation
- [ ] Space simulation: orbital mechanics, reference frames, six-degree-of-freedom dynamics, and AI
- [ ] Scientific visualization and graphics research demos
- [ ] Networking experiments: headless server, authoritative state, replication, and interpolation (TBD)
- [ ] Application-facing UI beyond ImGui if needed

**Exit:** Develop substantial applications against the public engine interface rather than modifying engine internals for application-specific behavior.

## Definition of done, per-milestone

- [ ] Public behavior, invariants, and ownership are clear
- [ ] Appropriate unit, integration, regression, or visual tests pass
- [ ] No unexpected validation errors; performance-sensitive changes are measurable
- [ ] Relevant platform and downstream build configurations remain functional
- [ ] Public interfaces, build changes, and significant decisions are documented
- [ ] Representative release builds have been smoke-tested on the relevant target platforms.
- [ ] New asset dependencies are reproducible and distributable.
- [ ] Performance comparisons identify hardware, configuration, workload, and baseline.