# 0009 — Android deployment
- **Status:** Accepted
- **Date:** 2026-12-27
- **Related / supersedes:** 0004, 0005, 0008 (complements)

## Context

CylinderBank is primarily a native C++ project using CMake. Android introduces additional requirements for application lifecycle integration, native library distribution, resources, and application packaging.

## Decision

Retain SDL3 for platform integration. Use the Android NDK and CMake for native compilation and orchestrate APK assembly, alignment, signing, and verification directly through Android SDK command-line tools.

Build Android Sandbox and SDL as shared libraries, with SDL's native and Java components sourced from the same pinned revision. Keep Android-specific integration outside the core Vulkan backend.

Do not require Android Studio, Gradle, or the Android Gradle Plugin.

## Alternatives

Conventional Gradle-based Android application builds; direct native Android integration without SDL.

## Consequences

Native development retains a consistent CMake workflow across platforms. Android packaging, dependency compatibility, signing, and SDK changes become explicit project maintenance responsibilities.

Reconsider this approach if application distribution or Java dependency management warrants conventional Android tooling.