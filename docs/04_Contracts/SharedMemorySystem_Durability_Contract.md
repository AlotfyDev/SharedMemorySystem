# SharedMemorySystem Durability Contract (File-Backed)

This document defines **what durability means** at the current maturity level of the SharedMemorySystem "physical core".

## Scope
Applies to:
- `ipc::physical_core::file_backing_runtime`
- `ipc::physical_core::FileMapper` when configured with file-backed policy

## What Is Durable Today
1. The **backing byte buffer** (the mapper runtime memory image) is durable **only when flushed**.
2. The **physical-core metadata** for allocation topology is durable (segmentors, segments, packages, membership) **when flushed**.
3. `close()` performs an implicit flush for file-backed mode (best-effort; returns a result).
4. If a process crashes after a successful `flush()`, a later `open()` should read the flushed bytes back and restore metadata.

## Durability Levels (Policy)
File-backed mode has two operational durability levels controlled by `file_backing_policy.require_persistence`:
1. Best-effort crash recovery (`require_persistence=0`)
   - `flush()` writes the payload bytes and metadata journal and then uses stdio `fflush()`.
   - This supports deterministic crash-recovery tests (crash-after-flush) but does not claim "power-loss hardening".
2. Persistence required (`require_persistence=1`)
   - `flush()` enforces explicit persistence barriers on Windows:
     - open uses `CreateFile(..., FILE_FLAG_WRITE_THROUGH)` (best-effort write-through)
     - barriers use `FlushFileBuffers(handle)`
   - metadata journal enforces "blob durable before commit footer durable" when persistence is required.
   - if persistence cannot be satisfied, `flush()` must fail with `result_code::persistence_unavailable`.

## What Is Not Durable Today (Explicitly Out Of Scope)
1. "Slot layout" or any higher-level semantic structures inside the buffer are owned by the external/moderator side and are out of scope for the physical core.

## Deterministic Crash-Recovery Rule
For deterministic behavior in tests and certification:
- If the system requires crash recovery semantics, it must issue an explicit `flush()` (or equivalent barrier) before the crash point.

## Crash-Consistent Metadata Journaling (Current)
For file-backed mode, physical-core metadata is written using a crash-consistent, double-buffered journal:
- Two fixed metadata slots exist after the payload.
- Each commit writes metadata blob then writes a footer (commit marker) containing a generation number and hash.
- On open, the runtime selects the highest valid generation.

This ensures:
- A crash during metadata commit does not corrupt the last committed metadata generation.

## Certification
- Matrix: `tests/durability/Durability_Matrix.csv`
- Runner output:
  - `tests/durability/certification_output/Durability_Certification_DUR_*.csv`
  - `tests/durability/certification_output/Durability_Summary_DUR_*.csv`
