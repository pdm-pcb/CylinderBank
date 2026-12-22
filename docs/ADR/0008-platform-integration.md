# 0008 - Platform integration

- **Status:** Accepted
- **Date:** 2026-12-22
 
## Context

CylinderBank must support windowed rendering, headless rendering, multiple desktop and mobile platforms, and potentially multiple graphics backends.

## Decision

- Use SDL3 for windowing, application lifecycle, and platform input integration
- Keep SDL-specific functionality outside the core Vulkan backend
- Enable surface and presentation capabilities explicitly when required by an application
- Preserve headless device selection and rendering
- Keep Vulkan synchronization, swapchain management, and presentation under the control of the Vulkan backend
- Avoid a universal windowing abstraction until consumer or backend requirements justify one

## Alternatives

- GLFW
- Direct integration with individual operating systems
- Coupling windowing directly to the Vulkan backend
- A comprehensive backend-independent platform abstraction

## Consequences

SDL3 becomes a dependency of windowed applications, while headless consumers remain independent of it. Window and surface lifetimes require coordination across subsystem boundaries.