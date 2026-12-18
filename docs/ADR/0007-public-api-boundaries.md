# 0007 — Public API and dependency boundaries

- **Status:** Accepted
- **Date:** 2026-12-17
- **Related / supersedes:** 0003, 0004, 0005

## Context

CylinderBank must support independent consumers and
multiple graphics backends without unnecessarily exposing
implementation details or coupling unrelated subsystems
to third-party dependencies.

Public headers and CMake usage requirements establish
dependency boundaries that become increasingly expensive
to change as the project grows.

## Decision

Distinguish between backend-independent interfaces,
backend-specific public interfaces, and private
implementation details.

Backend-independent interfaces must not depend on
backend-specific types or implementation details.
Backend-specific interfaces may expose native API types
and handles where doing so provides useful functionality
or interoperability.

Keep implementation helpers and third-party dependencies
private unless they are required by the public interface.
Avoid introducing opaque handles, Pimpl, or additional
abstraction solely to conceal otherwise useful types.

Public headers must be self-contained and include their
direct dependencies. Prefer lightweight declarations and
headers where practical. Precompiled headers are a build
optimization, not a requirement for correctness.

CMake usage requirements must reflect actual consumer
requirements. Propagate dependencies and compile definitions
only where required by public headers, linking, or
consistent type definitions.

Introduce backend-independent abstractions in response
to demonstrated requirements rather than attempting to
anticipate every graphics API.

## Alternatives

Expose all backend dependencies, conceal all native types
behind opaque interfaces, or establish a comprehensive
backend-independent graphics abstraction immediately.

## Consequences

Backend-specific functionality remains accessible without
unnecessarily coupling higher-level engine subsystems
to its implementation.

Consumers receive only the usage requirements necessary
to compile and link against the selected components.
Public interface changes require consideration of
downstream consumers.

Header self-containment, builds without precompiled
headers, and independent consumer tests help enforce
these boundaries.