# 0006 — Resource ownership and lifetimes

- **Status:** Accepted
- **Date:** 2026-12-17
- **Related / supersedes:** None

## Context

Graphics resources have explicit ownership, parent-child
relationships, and destruction ordering requirements.
Inconsistent ownership and move semantics make these
relationships difficult to reason about and increase the
risk of lifetime violations.

## Decision

Use RAII and unique ownership for owning resource wrappers.
Distinguish between two categories:

- Lifetime anchors are non-copyable and non-movable.
  Their dependents may rely on their identity and address
  remaining stable.
- Transferable resource owners are non-copyable and
  nothrow-movable. Moving transfers ownership without
  recreating the underlying native resource.
- Frame slots and swapchain images have independent lifetimes.
- Graphics submission completion governs the reuse of frame-local resources.
- Swapchain generation boundaries govern the recreation of presentation resources.
- Deferred ownership does not implicitly establish GPU completion.
- Application-wide idle waits are not part of normal frame scheduling.

Represent non-owning dependencies explicitly using
references or pointers as appropriate. Prevent borrowing
from temporary parent objects where practical.

Moved-from resource owners must remain safe to destroy
or assign to, but need not represent usable resources.

Callers are responsible for preserving parent lifetimes,
dependent resource validity, and synchronization with
GPU execution. Resource destruction does not implicitly
wait for GPU completion.

Introduce deferred destruction and higher-level lifetime
management when rendering and scheduling requirements
justify them.

## Alternatives

Uniformly movable or immovable resource wrappers, shared
ownership of parent resources, centralized resource
registries, or implicit synchronization during destruction.

## Consequences

Ownership transfer and destruction behavior are predictable.
Stable lifetime anchors simplify dependency management,
while movable resource owners support composition and
storage in containers.

Borrowed lifetimes and GPU synchronization remain explicit
caller responsibilities. Moving a resource owner does not
automatically retarget references to the original wrapper.

Compile-time traits and integration tests verify ownership,
move semantics, and resource release behavior.