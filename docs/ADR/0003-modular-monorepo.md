# 0003 — Modular monorepo

- **Status:** Accepted
- **Date:** 2026-12-10

## Context

Subsystems need clear boundaries while the overall engine architecture is evolving.

## Decision

Keep engine subsystems in one repository with distinct CMake targets as needed. Use separate repositories for independent consumers or components with independent release/maintenance needs. Avoid internal Git submodules by default.

## Alternatives

Repository per subsystem, Git submodules, or a single undifferentiated library target.

## Consequences

Atomic refactoring and unified testing are easier. Dependency boundaries must be enforced through target structure rather than repository separation.
