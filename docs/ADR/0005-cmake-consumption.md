# 0005 — CMake consumption and dependencies

- **Status:** Accepted
- **Date:** 2026-12-10

## Context

Should be readily usable from independent CMake projects, including offline and cross-compiled builds.

## Decision

Provide consistent `CylinderBank::` targets for source-tree and installed consumption. Use target-scoped usage requirements and relocatable package configuration. Prefer compatible supplied dependencies; fetch pinned versions only when permitted. Keep optional subsystems and developer tooling opt-in as appropriate.

## Alternatives

Preset-only builds, mandatory vendoring, unconditional downloads, or package-manager-only distribution.

## Consequences

Consumers retain toolchain and dependency control. Exported dependencies, installation layout, and downstream configure/build/run behavior require explicit tests.
