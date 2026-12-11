# 0002 — Renderer and simulation boundaries

- **Status:** Accepted
- **Date:** 2026-12-10

## Context

Support paused and headless simulation, multiple views, and potentially multiple graphics APIs.

## Decision

Keep simulation state independent of GPU resources. Separate frame time and fixed simulation ticks. Separate API-independent rendering policies from backend-specific execution, without prematurely defining a universal graphics API.

## Alternatives

Couple simulation and rendering in a single loop and shared representation; abstract graphics backend straight away.

## Consequences

Headless tests, persistence, and future backends become easier. State extraction, resource mapping, and synchronization need explicit design.
