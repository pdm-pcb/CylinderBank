- [x] Build infrastructure: CMake, Ninja, presets, GoogleTest, CTest and CLion toolchains.
- [x] API version negotiation: First real TDD exercise; Vulkan 1.3 minimum, 1.4 preferred.

    | Status | Milestone | Test |
    | :--- | :--- | :--- |
    | ✅ | Instance extension negotiation	| Unit |
    | ✅ |	Headless instance creation	| Integration |
    | ✅ |	Validation negotiation	| Unit |
    | ✅ |	Debug message collection	| Unit |
    | ✅ |	Validation-enabled instance	| Integration |


- [ ] Physical device selection: Testable capability filtering and ranking.

| Status | Milestone | Test Type |
| :--- | :--- | :--- |
| ✅| Reject devices supporting less than Vulkan 1.3	| Unit |
| ✅| Handle missing and required physical device features| Unit |
| ✅| Reject devices without a graphics-capable queue family	| Unit |
| ✅| Reject devices missing required extensions	| Unit |
| ✅| Accept a device satisfying all requirements	| Unit |
| ✅| Prefer suitable devices according to a defined policy	| Unit |
| ✅| Fail selection when no suitable devices exist	| Unit |
| ✅| Select a real physical device using an existing instance	| Integration |

- [ ] Logical device and queues: Queue selection policy and real device creation.
- [ ] Offscreen clear: Memory allocation, synchronization and pixel readback.
- [ ] Offscreen triangle: Slang compilation, graphics pipeline and dynamic rendering.
- [ ] Window and presentation: GLFW, surface, swapchain, resizing and presentation.
- [ ] Backend-independent contract: Extract proven abstractions and implement a Null Renderer.