# Architecture

## Principles

- Prefer values over unnecessary stateful objects and pure functions where practical
- Use RAII and classes to enforce invariants and manage lifetimes
- Make dependencies, ownership, mutation, and synchronization explicit
- Prefer composition; use inheritance where justified and data-oriented techniques in hot paths
- Keep algorithms independent of external APIs where practical
- Introduce abstractions in response to actual requirements; avoid speculative frameworks
- Favor correctness and clarity; optimize measured bottlenecks
- Use TDD, including integration, visual, performance, and downstream consumption tests as appropriate
- Keep engine functionality usable without an IDE or a particular application
- Error handling uses `std::expected` for negotiation and evaluation, and exceptions for failed resource construction and violated API contracts

## Potential Subsystem Boundaries

| Subsystem | Responsibility |
| --- | --- |
| Core | Diagnostics, errors, timing, jobs, common utilities |
| Math | Geometry, transforms, numerical methods, procedural mathematics |
| Platform | Application lifecycle, windowing, OS integration |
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
| Network | State replication and transport |
