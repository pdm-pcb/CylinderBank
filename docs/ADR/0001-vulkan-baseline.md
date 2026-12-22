# 0001 — Vulkan baseline

- **Status:** Accepted
- **Date:** recorded retrospectively

## Context

Target modern Vulkan while retaining compatibility with capable desktop and embedded GPUs.

## Decision

Require Vulkan 1.3 runtime; prefer 1.4. Require Vulkan 1.4 SDK for building. Use sync2 and dynamic rendering. Negotiate instance/device API versions and required features explicitly.

## Alternatives

Require 1.4 everywhere, or support older versions via extension and legacy paths.

## Consequences

Simpler modern implementation with a broader device range than a 1.4-only baseline. Optional features require capability checks; older Vulkan devices are unsupported.
