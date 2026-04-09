# SharedMemorySystem C4 Modeling

## 1. Scope
This C4 set is aligned with the current evolving architecture:
- Lower stack ownership chain: `CentralAdmin -> FileMapper -> Segmentor -> SegmentsPackage`
- Role separation: `CentralAdmin` vs `System Actor` vs `Thin C ABI`
- Consumer surfaces: administrative, managerial, consuming/artifact-user
- Cross-cutting: extensions and logging as first-class VNext subsystem concerns

## 2. Diagram Set

### C4 Level 1 - System Context
- Mermaid: `SharedMemorySystem_C4_Context.mmd`
- Graphviz: `SharedMemorySystem_C4_Context.dot`

### C4 Level 2 - Container
- Mermaid: `SharedMemorySystem_C4_Container.mmd`
- Graphviz: `SharedMemorySystem_C4_Container.dot`

### C4 Level 3 - Component (Internal Runtime)
- Mermaid: `SharedMemorySystem_C4_Component.mmd`
- Graphviz: `SharedMemorySystem_C4_Component.dot`

### C4 Stereotype Legend
- Markdown: `SharedMemorySystem_C4_Stereotype_Legend.md`

## 3. Modeling Notes
- The C4 component view is runtime-architecture oriented, not file-by-file.
- FFI containers cover current adapters (`Python`, `C#`) and future adapter slot (`MQL5`).
- The model keeps `Thin C ABI` thin by intent and places heavy ownership logic in lower stack + actor.
- All stereotype tags used in C4 diagrams are defined in `SharedMemorySystem_C4_Stereotype_Legend.md`.
