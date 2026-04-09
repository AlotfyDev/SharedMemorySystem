# SharedMemorySystem Project Overview

## 1. Scope of This Overview
This overview is built from direct inspection of:
- `D:\CppBridgeVSC\SharedMemory\01.01_SharedMemorySystem_V2`
- `D:\CppBridgeVSC\SharedMemory\00.00_ProjectManagement\00.001_Docs`

It reflects the current draft implementation state, not only intended contract state.

## 2. Current Repository Shape
- Approximate source files in `01.01_SharedMemorySystem_V2`: `~90`
- Approximate documents in `00.001_Docs`: `~256`
- Primary source layers:
  - `00.00_IPC_Physic_Core`
  - `00.01_SegmentorLevel`
  - `00.02_FileMapperLevel`
  - `00.03_System_Actor_Level`
  - `00.04_Thin_C_ABI_Baseline`
  - `00.05_Bindings` (Python and C#)
  - `00.06_Tests` (markdown scenario definitions)
- Topic-corpus observation:
  - `Topics/00.02_Segmentor_Level` is currently empty
  - `Topics/00.03_FileMapper_Level` is currently empty
  - lower-stack concepts are therefore scattered mostly across `00.01_IPC_Physic_Core`, then echoed in later System Actor / ABI / FFI topic packets
- Package-corpus observation:
  - roadmap, extension, and certification packages behave more like execution programs than static specifications
  - `03.00_FullyproductionRoadMap` and `07.00_full_production_roadmap_v2_package` are not equivalent; the later package revises production criteria materially
  - `09.*` packages define a dependency-ordered extension/logging propagation line ending in runtime-proof and certification gates

## 3. Evolution Narrative Clarified
The current draft makes more sense when read as an evolving architecture rather than as a single frozen design.

Observed lineage from the user-provided architectural story:
1. the original happy-path stack was:
   - `FileMapper -> Segmentor -> SegmentsPackage`
2. each level was intended to remain modular and deal only with its own layer issues
3. functionality categories were intentionally separated by consumer type:
   - administrative surfaces
   - managerial surfaces
   - consuming / artifact-user surfaces
4. `CentralAdmin` appeared later as a whole-system administrative facade, not merely as one mapper-level helper
5. `System Actor` appeared later still as an in-process representative of the external/interprocess system owner, mainly to support unified cross-language ownership through thin C-style boundaries
6. `Thin C ABI` was then meant to stay as a thin primitive/struct transport layer with minimal logic and no heavy protocol/serialization burden

This lineage explains why the draft still shows overlap and naming tension between `CentralAdmin` and `System Actor`.

## 4. Architectural Intent (from docs) vs Current Draft Code

The topic corpus should be read as an evolving package chronology, not as one flat source of truth.

In practice, that means:
- architecture contracts define intended boundaries
- matrices and inventories expand coverage obligations
- review packets summarize package-local confidence
- closure/sign-off documents often express target maturity ahead of currently hardened code
- roadmap and certification packages define sequencing and proof expectations, not automatic proof of current executable completeness

For VNext planning, extensions should be treated as first-class system elements rather than only as cross-layer add-ons.
That means:
- semantic extension canon is part of system identity
- logging/observability boundary is part of system identity
- scenario spine `S-001..S-005` is part of system certification identity

| Area | Documented trajectory | Observed code state |
|---|---|---|
| Physical Core | Near/final signoff pending runtime proof | Substantially implemented, header-first, with concrete file-backed runtime class |
| System Actor | Production-grade closure updates | Implemented interface families, result translation, basic composed flows |
| Thin C ABI | Pre-signoff accepted, actor-dispatch bridge | Functional C exports exist, but behavior is currently internal-record bridge, not actor dispatch |
| Python FFI | Pre-signoff accepted pending runtime certification | ABI-backed wrappers exist for administrative/managerial/query/composed/enumeration and extension APIs; runnable proof and build verification still pending |
| C# FFI | Pre-signoff accepted pending runtime certification | ABI-backed wrappers exist for administrative/managerial/query/composed/enumeration and handle lifecycle; compile/runtime verification still pending |
| Extension/Logging line | Structurally propagated, awaiting runtime proof | ABI logging registration entry points exist in both headers and source; callback-delivery proof still pending |

## 5. Role Separation Rule
The cleanest current reading is:
- `CentralAdmin` is the whole-system administrative facade and root owner-entry into the lower stack
- `System Actor` is the in-process representative/twin of the external system owner for cross-language and interprocess-facing concerns
- `Thin C ABI` is not supposed to be a heavy orchestration layer; it is supposed to expose a thin unified primitive/struct protocol

That means the `CentralAdmin` / `System Actor` overlap is real in the draft, but it is not a total role collision:
- `CentralAdmin` answers "who owns and resolves the real lower-stack runtime state?"
- `System Actor` answers "who represents that ownership model inside one process for foreign-language and interprocess consumers?"

The architectural tension only becomes harmful when:
- `System Actor` starts re-owning lower-stack truths instead of representing them
- `Thin C ABI` starts carrying behavior that should belong to the actor or lower stack

## 6. Layer-by-Layer Internal Summary (Conceptual Roles)

The core conceptual rule is:
- lower stack owns executable truth
- `CentralAdmin` is the whole-system administrative facade over that truth
- `System Actor` is the in-process representative of the external/interprocess owner side and the unified consumer-family presentation layer
- `Thin C ABI` is the thin unified protocol entry point (primitive types + C structs, minimal logic)
- FFIs adapt the same protocol into host-native APIs

### 6.0 Consumer Surface Model (Administrative / Managerial / Consuming)
The system separates functionality by consumer type:
- administrative: whole-system owner/admin controls (system owner persona)
- managerial: operational management controls (capacity/config/state inspection for managers)
- consuming / artifact-user: end-user operations over the produced artifacts (segments/packages) with minimal administrative power

Role placement rule (VNext target, matches your clarified story):
- `CentralAdmin` is the whole-system administrative facade over *lower-stack truth*; it should not become a cross-language API hub.
- `System Actor` is the in-process twin/representative of the external/interprocess system owner; it is the unified surface presenter for foreign-language callers.
- `Thin C ABI` is the stable “protocol boundary”: C-style structs + primitive types only, designed to avoid network/protocol serialization overhead and to keep heavy logic out of the boundary.
- `Python FFI` / `C# FFI` (and future FFIs such as MQL5) are adapters only; they should not invent new semantics.

Traceability source of truth (CSV):
- `00.00_ProjectManagement/00.002_ArchitectureDesign/14_ConsumerSurfaceMatrix/Consumer_Surface_Matrix.csv`
- `00.00_ProjectManagement/00.002_ArchitectureDesign/15_SurfaceOperationTraceability/Surface_To_Code_Files_Missing_Operations_Matrix.csv`

### 6.1 IPC Physical Core
This is the foundational substrate, not the full operational middle of the system.

It currently provides:
- shared identifiers, result codes, readiness structs, and runtime primitives
- file-backing runtime behavior used by upper operational layers

### 6.2 CentralAdmin Layer
`CentralAdmin` is the top control node of the lower stack.

Implemented responsibilities:
- owns the mapper registry
- creates mapper instances
- resolves mapper lookup by id
- enforces guarded mapper deletion through `deletion_ready()`

This layer is thin, but architecturally critical because it establishes the first ownership boundary in the executable hierarchy.

### 6.3 FileMapper Layer
This is the runtime-ownership layer directly below `CentralAdmin`.

Implemented responsibilities:
- owns mapper open/close lifecycle
- owns runtime-capacity and file-backing policy configuration
- projects readiness (`mapper_available`, `backing_ready`)
- owns `Segmentor` registry
- blocks mapper deletion while segmentors still exist

### 6.4 Segmentor Layer
This is the allocation and membership-control layer below `FileMapper`.

Implemented responsibilities:
- owns `SegmentsPackage` and `segment_descriptor` collections
- allocates segments using first-fit free-extent selection
- merges free extents on segment release
- enforces attach/detach membership rules
- blocks deletion while packages or segments still exist

### 6.5 SegmentsPackage Layer
This is the deepest membership micro-layer in the lower stack.

Implemented responsibilities:
- owns the attached-segment id set for one package
- rejects duplicate membership
- rejects absent detach
- exposes emptiness and containment state used by higher guarded deletion flows

### 6.6 System Actor
Implemented families:
- Administrative
- Managerial
- Query
- Composed

Implemented functions mostly wrap Physical Core operations through `binding_context`, including explicit result translation.

### 6.7 Thin C ABI
Export families exist in headers:
- Handle lifecycle
- Administrative
- Managerial
- Query
- Enumeration
- Composed

Current draft behavior in source:
- Private `thin_c_abi_internal::Bridge` stores its own mapper/segmentor/package/segment records.
- ABI logic currently executes against this bridge model, not against `System Actor`.

### 6.8 Python / C# Bindings
Common current shape:
- Good contract-driven file organization.
- Extension/logging adaptation modules exist.
- Administrative/managerial/query/enumeration/composed wrappers exist over the ABI surface.
- Integration proof still depends on build + runtime execution capture.

## 7. High-Impact Drift Observed in Draft

### 7.1 Contract-to-code maturity drift
Several docs report pre-signoff status while host binding implementations are still mostly scaffold-level.

### 7.2 ABI dispatch drift
Docs describe ABI dispatching to actor interfaces; current ABI bridge is internal in-memory behavioral model.

### 7.3 Wiring drift
Multiple include/import path mismatches indicate packaging/integration is not yet hardened.

### 7.4 Logging execution drift
Logging contracts and host adapters are present; ABI-side registration functions exist, but end-to-end callback delivery still needs runnable proof capture.

## 8. Traceability Matrices (CSV)
All matrices should be maintained in CSV form for validity and exact traceability.

Current CSV references:
- `00.00_ProjectManagement/00.002_ArchitectureDesign/14_ConsumerSurfaceMatrix/Consumer_Surface_Matrix.csv`
- `00.00_ProjectManagement/00.002_ArchitectureDesign/15_SurfaceOperationTraceability/Surface_To_Code_Files_Missing_Operations_Matrix.csv`
- `00.00_ProjectManagement/00.002_ArchitectureDesign/12_ExtensionEmbeddingTraceability/Component_Code_Extension_Embedding_Matrix.csv`
- `00.00_ProjectManagement/00.002_ArchitectureDesign/13_ImplementationBacklog/Per_Component_Implementation_Backlog.csv`

## 9. Practical Current State
The project is strongest in:
- Lower-stack semantics (`CentralAdmin -> FileMapper -> Segmentor -> SegmentsPackage`)
- Actor structure
- Contract corpus depth

The project is weakest in:
- Build-integrated ABI wiring consistency
- Host FFI production implementation completeness
- Runtime proof and certification execution capture

For VNext architecture direction:
- extensions should no longer be documented only as a propagation line
- they should be elevated into a first-class subsystem contract spanning:
  - semantic extension set
  - logging/observability boundary
  - extension runtime-proof spine

For VNext role clarity:
- `CentralAdmin` should remain the real administrative root over the actual lower stack
- `System Actor` should be documented as the in-process representative of the external owner side
- `Thin C ABI` should stay thin and protocol-like, carrying primitive/struct exchange rather than a second heavy logic center

## 10. Recommended Immediate Closure Sequence
1. Readiness alignment across `FileMapper -> Actor -> Thin C ABI -> Python/C#` (treat readiness view as a contract, not a convenience).
2. ABI logger runtime closure (registration, storage, callback delivery) and runnable proof capture.
3. Python/C# surface completion aligned to the consumer-surface rule (administrative/managerial/consuming), backed by the ABI.
4. Decide ABI boundary strategy explicitly: actor dispatch vs explicitly frozen bridge semantics, but keep the ABI thin either way.
5. Execute and capture proof scenarios (`S-001` to `S-005`), especially logging callback delivery (`S-005`).

## 11. C4 Modeling Artifacts (Overview Directory)
The project overview now includes C4 model views in both Mermaid and Graphviz:

- index:
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Modeling.md`
- level 1 context:
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Context.mmd`
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Context.dot`
- level 2 container:
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Container.mmd`
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Container.dot`
- level 3 component:
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Component.mmd`
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Component.dot`
- C4 stereotype legend:
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_C4_Stereotype_Legend.md`

## 12. ABI-Thin Compliance And Migration Gates
Strict acceptance checklist and file-level mapping for the ABI boundary decision:

- checklist (normative):
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_ABI_Thin_Compliance_Checklist.md`
- criterion -> exact files matrix (CSV):
  - `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_ABI_Thin_Compliance_Checklist.csv`

## 13. Related Party Spec Completion
To propagate ABI-thin boundary closure into each relevant level/participant:

- architecture-party matrix (CSV authority):
  - `00.00_ProjectManagement/00.002_ArchitectureDesign/16_PartySpecCompletion/Party_Spec_Completion_Matrix.csv`
- matrix description:
  - `00.00_ProjectManagement/00.002_ArchitectureDesign/16_PartySpecCompletion/Party_Spec_Completion_Matrix.md`

## 14. IPC Ownership Split (Physical Core vs Mapper-Owned Runtime)
Decision direction for evolving structure and semantics:
- `CentralAdmin` owns system-level governance only (mapper root registry and guarded lifecycle authority).
- `FileMapper` owns mapper-local IPC runtime truth (file backing runtime instance, runtime capacity, backing policy, open/close readiness).
- `IPC Physical Core` remains shared substrate for common primitives/contracts, not the owner of mapper-local runtime behavior.

This means:
- do not centralize all IPC runtime logic under `CentralAdmin`.
- do not duplicate mapper runtime truth in ABI internals.
- keep ownership chain explicit: `CentralAdmin -> FileMapper -> Segmentor -> SegmentsPackage`.

Specialized ownership graphs:
- `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_IPC_Ownership_Split.mmd`
- `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_IPC_Ownership_Split.dot`
- `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_IPC_Ownership_Refactor_Strategy.mmd`
- `00.00_ProjectManagement/00.000_Overview/SharedMemorySystem_IPC_Ownership_Refactor_Strategy.dot`

## 15. Package Relative Content Propagation
To ensure every layer/component spec contains relevant inherited package obligations:

- matrix (CSV authority):
  - `00.00_ProjectManagement/00.002_ArchitectureDesign/17_PackageRelativeContentCoverage/Package_Relative_Content_Coverage_Matrix.csv`
- matrix description:
  - `00.00_ProjectManagement/00.002_ArchitectureDesign/17_PackageRelativeContentCoverage/Package_Relative_Content_Coverage_Matrix.md`

## 16. Topics vs ArchitectureDesign Operating Boundary
Operational split for ongoing evolution:

- `Topics` holds granular component-spec details, exploratory alternatives, and unresolved detail-level semantics.
- `ArchitectureDesign` holds finalized realized architecture boundaries, internal structure/behavior, and canonical traceability matrices.

Boundary governance docs:
- `00.00_ProjectManagement/00.001_Docs/Topics/Topics_ComponentSpec_Detail_Governance.md`
- `00.00_ProjectManagement/00.002_ArchitectureDesign/18_TopicsArchitectureBoundary/Topics_Architecture_Boundary.md`

Realization register (CSV authority):
- `00.00_ProjectManagement/00.001_Docs/Topics/Topics_To_Architecture_Realization_Register.csv`

