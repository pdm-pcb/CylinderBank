- [x] Build infrastructure: CMake, Ninja, presets, GoogleTest, CTest and CLion toolchains.
- [x] API version negotiation: First real TDD exercise; Vulkan 1.3 minimum, 1.4 preferred.
- [ ] Instance extension negotiation: Required/optional extensions and useful error reporting.
    | Status | Milestone Subject | Test type |
    | :--- | :--- | :--- |
    | ✅ |Instance extension negotiation	| Unit |
    | ❌ |	Headless instance creation	| Integration |
    | ❌ |	Validation negotiation	| Unit |
    | ❌ |	Debug message collection	| Unit |
    | ❌ |	Validation-enabled instance	| Integration |
- [ ] Headless Vulkan instance: First real Vulkan integration test and RAII ownership.
- [ ] Validation infrastructure: Runtime validation policy and automated diagnostic collection.
- [ ] Physical device selection: Testable capability filtering and ranking.
- [ ] Logical device and queues: Queue selection policy and real device creation.
- [ ] Offscreen clear: Memory allocation, synchronization and pixel readback.
- [ ] Offscreen triangle: Slang compilation, graphics pipeline and dynamic rendering.
- [ ] Window and presentation: GLFW, surface, swapchain, resizing and presentation.
- [ ] Backend-independent contract: Extract proven abstractions and implement a Null Renderer.