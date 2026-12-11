# Research backlog

Exploratory topics. Promote a topic to the [roadmap](ROADMAP.md) when it earns it.

## Reference material

| Reference | Focus |
| --- | --- |
| [Khronos Vulkan Tutorial](https://docs.vulkan.org/tutorial/latest/) | Initial rendering foundation |
| [Vulkan Guide](https://docs.vulkan.org/guide/latest/) | API usage and portability |
| [Vulkan Samples](https://docs.vulkan.org/samples/latest/) | Techniques and GPU performance |
| Real-Time Rendering, 4th ed. | Rendering theory and terminology |
| Physically Based Rendering, 4th ed. | Light transport, materials, sampling |
| [GPU Gems series](https://developer.nvidia.com/gpugems/gpugems/contributors) | Practical graphics experiments; modernize historical implementations |
| Game Engine Architecture — Jason Gregory | Engine subsystem design |
| Real-Time Collision Detection — Christer Ericson | Collision and geometry |
| Foundations of Game Engine Development — Eric Lengyel | Mathematics and engine algorithms |

## Rendering

- Tile-local rendering, transient attachments, bandwidth measurement
- Forward/forward+, deferred rendering, clustered lighting, render graphs
- Shadow filtering, ambient occlusion, PBR, image-based lighting, global illumination
- Atmospheric scattering, volumetric clouds, water, vegetation
- Temporal sampling, TAA, motion vectors, FSR and other upscalers; hardware/API support TBD
- GPU-driven rendering, bindless resources, ray tracing, HDR output
- Compare desktop GPUs, Steam Deck, and constrained/tile-based hardware

## Simulation and procedural generation

- Numerical integrators, determinism, collision algorithms, constraint solvers
- Height maps, noise, erosion, hydrology, biomes, and weather
- Particle, fluid, and N-body simulation on CPU/GPU
- Large-world precision, reference frames, and orbital mechanics
- Road networks, pathfinding, boids, crowds, and agent behavior
- State snapshots, replay, networking, and simulation LOD

## Engine engineering

- Shader toolchains and reflection; asset formats and compression
- ECS alternatives, job systems, profiling, and visual regression tests
- C++ API/ABI design, CMake packaging, cross-compilation, and reproducible builds
- OpenXR multiview, spatial input, and alternate rendering backends
- Spatial audio, acoustics, and application UI

## Demonstration ideas

- Procedural wilderness with atmosphere, weather, rivers, and erosion
- Procedural city with traffic and agent simulation
- Physically motivated space combat simulation
- Standalone GPU Gems and modern graphics paper reproductions
- Interactive scientific visualization and Sebastian Lague-inspired experiments

## Experiment record template

- **Question:** TBD
- **References:** TBD
- **Prerequisites:** TBD
- **Method / baseline:** TBD
- **Success metric:** TBD
- **Results / decision:** TBD
