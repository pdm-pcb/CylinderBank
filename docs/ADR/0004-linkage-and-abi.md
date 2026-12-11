# 0004 — Linkage and ABI policy

- **Status:** Accepted
- **Date:** 2026-12-10

## Context

Consumers may prioritize deployment simplicity, optimization, shared libraries, or runtime extensibility.

## Decision

Default to static linkage. Support shared builds when practical, with explicit symbol exports and corresponding tests. Do not guarantee binary ABI stability during early development. Introduce a plugin ABI only when justified.

## Alternatives

Shared-only builds, static-only builds, or immediate stable C-compatible interfaces.

## Consequences

Initial deployment is simpler; LTO is available where supported. Shared builds require visibility, runtime loading, and toolchain compatibility work. Consumers may need to rebuild on upgrades. Performance differences need to be measured.
