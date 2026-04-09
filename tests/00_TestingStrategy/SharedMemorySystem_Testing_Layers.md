# SharedMemorySystem Testing Layers

Goal: cover the whole system systematically, in layers, starting with Happy Path, then tightening.

Key rule: external callers (FFIs) never own internal handles. They hold ids only; the in-process System Actor owns all resources.

## Layer Model (Mermaid)

```mermaid
flowchart TB
  L0["L0: Component Internals (Unit)"]
  L1["L1: Component Behavior (Unit+Local Dependencies)"]
  L2["L2: Cross-Component Integration (In-Process)"]
  L3["L3: Surface Contract (SystemActor + Thin C ABI)"]
  L4["L4: End-to-End Scenarios (Caller Simulation)"]
  L5["L5: Holistic Runtime (Multi-FFI / Multi-Process / Persistence / Concurrency)"]

  L0 --> L1 --> L2 --> L3 --> L4 --> L5
```

## What Each Layer Proves

L0: invariants inside each component.
- Segmentor: extent splitting/merging, membership constraints, attached-segment safety.
- SegmentsPackage: set semantics (contains/attach/detach), empty-for-deletion conditions.

L1: component correctness including its immediate runtime dependencies.
- FileMapper: backing policy validation, runtime open/close, readiness projection.
- CentralAdmin: mapper lifecycle + deletion readiness gating.

L2: cross-component interactions inside one process.
- CentralAdmin -> FileMapper -> Segmentor -> SegmentsPackage.

L3: surface-level contract and mapping correctness.
- SystemActor: consumer-surface semantics and orchestration correctness.
- Thin C ABI: argument validation, result-code mapping, stable views, logging callback contract.

L4: E2E scenarios (Happy Path first, then negative-path hardening).
- Executed via Thin C ABI (and later via Python/C# FFIs).
- Outputs are certification CSVs for traceability.

L5: holistic runtime view.
- Long-running behavior, persistence artifacts, multi-process ownership model, concurrency and stress.
- This is VNext focus once layers L0..L4 are stable.

