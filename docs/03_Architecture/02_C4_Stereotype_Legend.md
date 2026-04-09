# SharedMemorySystem C4 Stereotype Legend

## Purpose
This file defines the stereotype tags used across C4 Mermaid and Graphviz diagrams in `00.00_ProjectManagement/00.000_Overview`.

## Stereotypes
- `<<SharedSubstrate>>`
  - Shared contracts/primitives utility layer.
  - Not the owner of mapper-local runtime behavior.

- `<<GovernanceOwner>>`
  - System-level governance and guarded root authority.
  - Owns lifecycle control policy, not local runtime internals.

- `<<RuntimeOwner>>`
  - Owner of executable runtime truth for its scoped artifacts/components.

- `<<Representative>>`
  - In-process representative/twin for external/interprocess owner semantics.
  - Projects/coordinates semantics; does not replace lower ownership truth.

- `<<ThinBoundary>>`
  - Thin protocol/transport boundary.
  - Should not become a second behavioral center.

- `<<HostAdapter>>`
  - Host-language adaptation layer over ABI.
  - Must not reinterpret core semantics.

- `<<RuntimeResource>>`
  - Runtime resource/storage dependency used by runtime owners.
  - Not a semantic orchestration owner.

## Reuse Rule
All new or revised C4 diagrams in this folder should reuse these tags unchanged unless a deliberate architecture decision updates this legend first.
