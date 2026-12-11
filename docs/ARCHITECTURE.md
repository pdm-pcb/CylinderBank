# Architecture

This document describes intended boundaries and standing design principles, not a fixed class hierarchy or a claim that every subsystem already exists. See [ADRs](docs/ADR/README.md) for decisions and rationale.

## Principles

- Prefer values over unnecessary stateful objects and pure functions where practical
- Use RAII and classes to enforce invariants and manage lifetimes
- Make dependencies, ownership, mutation, and synchronization explicit
- Prefer composition; use inheritance and data-oriented techniques where justified
- Keep algorithms independent of external APIs where practical
- Introduce abstractions in response to actual requirements; avoid speculative frameworks
- Favor correctness and clarity; optimize measured bottlenecks
- Use TDD, including integration, visual, performance, and downstream consumption tests as appropriate
- Keep engine functionality usable without an IDE or a particular application

## Intended subsystem boundaries

| Subsystem | Responsibility |
| --- | --- |
| Core | Diagnostics, errors, timing, jobs, common utilities |
| Math | Geometry, transforms, numerical methods, procedural mathematics; GLM for basic linear algebra |
| Platform | Application lifecycle, windows, OS integration |
| Input | Device-independent actions, axes, poses, haptics |
| Assets | Asset IDs, formats, loading, caching, streaming |
| World | Entities, components, transforms, scene state |
| Simulation | Fixed ticks, state updates, replay, headless execution |
| Physics | Collision, dynamics, constraints, particles |
| Render | Views, materials, lighting, visibility, render scheduling |
| Vulkan | Vulkan-specific devices, resources, commands, synchronization, presentation |
| UI | Debug tools and application UI as needed |
| Audio | Playback, mixing, spatial and environmental audio |
| Persistence | Versioned serialization and save/load |
| Network | State replication and transport (future) |

AI, navigation, procedural generation, XR, and additional graphics backends are introduced when needed. Namespaces and CMake targets should reflect demonstrated responsibilities, not the literal contents of this table.

## Dependency direction

- Applications coordinate engine subsystems; engine subsystems do not depend on applications
- Simulation and world state do not require a renderer, window, or graphics device
- Rendering consumes world/scene data; persistent world state uses asset IDs, not GPU handles
- Shared rendering algorithms remain API-independent when practical; Vulkan-specific objects stay within the Vulkan backend
- Low-level utilities do not depend on higher-level subsystems. Avoid cyclic target dependencies.

## Rendering

- Vulkan 1.3 minimum; prefer 1.4 when supported. Negotiate features and limits explicitly.
- Use synchronization2, dynamic rendering, validation, and explicit GPU resource ownership
- Separate device capability discovery, configuration decisions, and resource creation
- Support multiple views and offscreen targets; avoid assuming one window or swapchain
- Design for tile-friendly attachment usage and bandwidth efficiency; specialize only where useful
- Treat advanced rasterization, ray tracing, HDR output, XR, and upscaling as optional capabilities rather than universal requirements
- Introduce a common backend interface when concrete shared needs emerge

## Simulation and concurrency

- Separate monotonic/frame time from simulation time and fixed simulation ticks
- Pausing simulation must not prevent camera movement, input, or UI interaction
- Support headless execution and seeded reproducibility where practical; define determinism guarantees explicitly
- Begin single-threaded. Introduce jobs when workloads justify them
- Make thread ownership and GPU completion dependencies explicit; avoid unsynchronized shared mutation
- Use versioned persistent state distinct from transient runtime and GPU resources

## Library and build engineering

- Modular monorepo; extract repositories only for independent ownership, consumers, or release requirements
- Separate logical subsystems into CMake targets as needed; use `cb::` namespaces and `CylinderBank::` consumer targets
- Types use CamelCase; functions and variables use snake_case
- C++23 baseline; C++26 features conditional on supported toolchains
- Target-scoped CMake usage requirements; do not impose developer warnings or presets on consumers
- Support source-tree consumption (`add_subdirectory`, `FetchContent`) and installed CMake packages (`find_package`)
- Prefer static linkage initially; design for optional shared builds
- Separate public headers from private implementation; export only intended shared-library symbols
- Find compatible supplied dependencies first; fetch pinned revisions only when permitted. Support offline builds.
- Optional subsystems should not acquire unrelated dependencies. A headless simulation must not require Vulkan.
- Test clean configure/build/test/install/consume workflows, including relocatable packages and supported linkage modes

## Open decisions

- Windowing/input library and platform abstraction (SDL3, GLFW, who knows)
- Shader language, compilation, reflection, and asset packaging strategy
- World representation, physics library versus custom implementation, and UI framework
- Public API/versioning policy, packaging formats, and future plugin ABI
