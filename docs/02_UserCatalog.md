# Shared Memory System - User Catalog

## Table of Contents

1. [Introduction](#1-introduction)
2. [Architecture Overview](#2-architecture-overview)
3. [Core Concepts](#3-core-concepts)
4. [Getting Started](#4-getting-started)
5. [Quick Start Guide](#5-quick-start-guide)
6. [API Reference](#6-api-reference)
7. [Persistence and Durability](#7-persistence-and-durability)
8. [Logging](#8-logging)
9. [Error Handling](#9-error-handling)
10. [Troubleshooting](#10-troubleshooting)

---

## 1. Introduction

### 1.1 What is SharedMemorySystem?

SharedMemorySystem is a high-performance **Inter-Process Communication (IPC)** library designed for low-latency applications such as financial trading.

```mermaid
graph LR
    A[Process A] <-->|Shared Memory| B[SharedMemorySystem]
    B <--> C[Process B]
    B <--> D[Process C]
    
    style B fill:#e1f5fe
    style A fill:#c8e6c9
    style C fill:#c8e6c9
    style D fill:#c8e6c9
```

### 1.2 Why Use It?

| Use Case | Benefit |
|----------|---------|
| High-frequency trading | Minimal latency via shared memory |
| Multi-process data sharing | Avoid serialization overhead |
| Cross-language integration | Thin C ABI with Python/C# wrappers |
| Data persistence | File-backed mode with crash recovery |
| Resource isolation | Hierarchical ownership with guarded deletion |

### 1.3 Key Characteristics

- **Object-Driven Architecture**: Clear separation between physical core, domain objects, and orchestration
- **Ownership Hierarchy**: CentralAdmin → FileMapper → Segmentor → SegmentsPackage
- **Guarded Deletion**: Resources cannot be deleted while children exist
- **Thin ABI**: Minimal C interface designed for stability
- **First-Fit Allocation**: Memory segments allocated using first-fit free-extent selection

---

## 2. Architecture Overview

### 2.1 Ownership Chain

The system follows a strict ownership hierarchy where each parent blocks deletion if children exist.

```mermaid
graph TD
    CA[CentralAdmin<br/>Root Owner]
    FM1[FileMapper<br/>Memory Region 1]
    FM2[FileMapper<br/>Memory Region 2]
    SG1[Segmentor<br/>Allocator 1]
    SG2[Segmentor<br/>Allocator 2]
    PK1[SegmentsPackage<br/>Package A]
    PK2[SegmentsPackage<br/>Package B]
    S1[Segment<br/>Block 1]
    S2[Segment<br/>Block 2]
    S3[Segment<br/>Block 3]
    
    CA --> FM1
    CA --> FM2
    FM1 --> SG1
    FM1 --> SG2
    SG1 --> PK1
    SG1 --> PK2
    PK1 --> S1
    PK1 --> S2
    PK2 --> S3
    
    style CA fill:#ffcdd2,stroke:#c62828
    style FM1 fill:#fff9c4,stroke:#f9a825
    style FM2 fill:#fff9c4,stroke:#f9a825
    style SG1 fill:#c8e6c9,stroke:#388e3c
    style SG2 fill:#c8e6c9,stroke:#388e3c
    style PK1 fill:#bbdefb,stroke:#1976d2
    style PK2 fill:#bbdefb,stroke:#1976d2
    style S1 fill:#e1bee7,stroke:#7b1fa2
    style S2 fill:#e1bee7,stroke:#7b1fa2
    style S3 fill:#e1bee7,stroke:#7b1fa2
```

**Key Rules**:
- Deletion must flow **bottom-up**: Segment → Package → Segmentor → Mapper → CentralAdmin
- A parent **blocks deletion** if it has children
- Physical core owns executable truth; System Actor represents it for FFIs

### 2.2 System Actor Role

The **System Actor** is an **in-process representative** (not an owner) that delegates to the physical core.

```mermaid
graph TB
    subgraph External["External Consumers"]
        P[Python ctypes]
        CS[C# DllImport]
        MQL[MQL5 FFI]
    end
    
    subgraph ABI["Thin C ABI Layer"]
        TH[thin_c_abi.h]
        AD[Administrative]
        MG[Managerial]
        QY[Query]
        EN[Enumeration]
        CM[Composed]
        LG[Logging]
    end
    
    subgraph Actor["System Actor (Representative)"]
        SA[system_actor]
        subgraph IF["Interfaces"]
            AI[administrative_interface]
            MI[managerial_interface]
            QI[query_interface]
            CI[composed_interface]
        end
        BC[binding_context]
    end
    
    subgraph Core["Physical Core (Owner)"]
        CA[CentralAdmin]
        FM[FileMapper]
        SG[Segmentor]
        PK[SegmentsPackage]
        ST[Segment]
    end
    
    P --> TH
    CS --> TH
    MQL --> TH
    
    TH --> AD & MG & QY & EN & CM & LG
    
    AD & MG & QY & EN & CM --> SA
    SA --> AI & MI & QI & CI
    
    AI & MI & QI & CI --> BC
    BC --> CA
    CA --> FM
    FM --> SG
    SG --> PK
    PK --> ST
    
    style External fill:#fff3e0,stroke:#e65100
    style ABI fill:#e3f2fd,stroke:#1565c0
    style Actor fill:#e8f5e9,stroke:#2e7d32
    style Core fill:#fce4ec,stroke:#c2185b
    
    classDef owner fill:#ffcdd2,stroke:#c62828
    classDef representative fill:#c8e6c9,stroke:#2e7d32
    class CA,FM,SG,PK,ST owner
    class SA,AI,MI,QI,CI,BC representative
```

**System Actor Responsibilities**:
- Acts as unified surface presenter for foreign-language callers
- Wraps physical core operations through `binding_context`
- Translates internal results to consumer-friendly outcomes
- **Does NOT re-own** lower-stack truths

### 2.3 Thin C ABI Boundary

The **Thin C ABI** is a stable, thin interface using C-style structs and primitive types only.

```mermaid
flowchart LR
    subgraph Host["Host Language"]
        PY[Python]
        CS[C#]
    end
    
    subgraph FFI["FFI Layer"]
        PCT[python_ffi/]
        CST[csharp_ffi/]
    end
    
    subgraph ABI["Thin C ABI (C Interface)"]
        H[thin_c_abi.h]
        subgraph EXP["Exports"]
            EXP_A[Administrative]
            EXP_M[Managerial]
            EXP_Q[Query]
            EXP_E[Enumeration]
            EXP_C[Composed]
            EXP_L[Logging]
        end
    end
    
    subgraph NATIVE["Native Implementation"]
        IMPL[thin_c_abi_*.cpp]
    end
    
    PY --> PCT
    CS --> CST
    PCT --> H
    CST --> H
    H --> EXP_A & EXP_M & EXP_Q & EXP_E & EXP_C & EXP_L
    EXP_A & EXP_M & EXP_Q & EXP_E & EXP_C & EXP_L --> IMPL
    
    style FFI fill:#e1f5fe
    style ABI fill:#fff9c4
    style NATIVE fill:#c8e6c9
```

### 2.4 Consumer Surfaces

The system separates functionality by consumer type:

```mermaid
flowchart TD
    subgraph Admin["Administrative Surface<br/>(System Owner)"]
        A1[Create Mapper]
        A2[Open Mapper]
        A3[Close Mapper]
        A4[Delete Mapper]
        A5[Configure Backing Mode]
    end
    
    subgraph Mgr["Managerial Surface<br/>(Operations Manager)"]
        M1[Create Segmentor]
        M2[Delete Segmentor]
        M3[Create Package]
        M4[Delete Package]
        M5[Allocate Segment]
        M6[Free Segment]
        M7[Attach Segment]
        M8[Detach Segment]
    end
    
    subgraph Query["Query Surface<br/>(Status Inspection)"]
        Q1[Query Mapper State]
        Q2[Query Readiness]
        Q3[Query Segment by ID]
        Q4[Query Segment by Offset]
        Q5[Query Package]
    end
    
    subgraph Enum["Enumeration Surface<br/>(Discovery)"]
        E1[Enumerate Mappers]
        E2[Enumerate Segmentors]
        E3[Enumerate Packages]
        E4[Enumerate Segments]
    end
    
    subgraph Comp["Composed Surface<br/>(Convenience)"]
        C1[Create & Open Mapper]
        C2[Create Segmentor & Package]
        C3[Allocate & Attach]
        C4[Detach & Free]
    end
    
    style Admin fill:#ffcdd2
    style Mgr fill:#c8e6c9
    style Query fill:#bbdefb
    style Enum fill:#fff9c4
    style Comp fill:#e1bee7
```

---

## 3. Core Concepts

### 3.1 Mapper

A **Mapper** represents a memory region (either memory-only or file-backed).

#### Mapper State Machine

```mermaid
stateDiagram-v2
    [*] --> CREATED_CLOSED: create_mapper()
    CREATED_CLOSED --> OPENED: open_mapper()
    OPENED --> CLOSED: close_mapper()
    CLOSED --> OPENED: open_mapper()
    CLOSED --> [*]: delete_mapper()
    
    note right of CREATED_CLOSED
        Must set backing_mode
        and capacity before opening
    end note
    
    note right of OPENED
        Ready for segmentor creation
        Can flush for persistence
    end note
```

**Key Properties**:
- `mapper_id`: Unique identifier
- `backing_mode`: NONE, MEMORY_ONLY, or FILE_BACKED
- `runtime_capacity`: Total memory size
- `deletion_ready`: True when no segmentors exist

### 3.2 Segmentor

A **Segmentor** is the allocator within a Mapper using first-fit free-extent selection.

```mermaid
flowchart TD
    subgraph Segmentor["Segmentor"]
        direction TB
        F[Free Extents<br/>[base, capacity]]
        R[Segments Registry<br/>{id: descriptor}]
        P[Packages Registry<br/>{id: package}]
    end
    
    subgraph Allocation["First-Fit Allocation"]
        A1[Request: size N]
        A2{Find first extent<br/>where size >= N?}
        A3[Allocate at extent.offset]
        A4[Update extent:
        offset += size
        size -= size]
        A5[Add to registry]
        A6[Return offset]
    end
    
    A1 --> A2
    A2 -->|Yes| A3 --> A4 --> A5 --> A6
    A2 -->|No| E[INSUFFICIENT_SPACE]
    
    style Allocation fill:#e8f5e9
    style E fill:#ffcdd2
```

**Key Properties**:
- `segmentor_id`: Unique identifier
- `base_offset`: Start offset within mapper
- `capacity`: Total allocatable space

### 3.3 SegmentsPackage

A **SegmentsPackage** groups related segments together with membership rules.

```mermaid
flowchart LR
    subgraph Package["SegmentsPackage (package_id: PKG_001)"]
        direction TB
        M1[Member Segments]
        M2[Segment_001]
        M3[Segment_003]
        M4[Segment_007]
    end
    
    M1 --> M2 & M3 & M4
    
    subgraph Rules["Membership Rules"]
        R1[No duplicate membership]
        R2[Must detach before free]
        R3[Empty = no members]
    end
    
    style Package fill:#bbdefb
    style Rules fill:#fff9c4
```

**Key Properties**:
- `package_id`: Unique identifier
- `membership_count`: Number of attached segments
- `empty`: True when no segments attached

### 3.4 Segment

A **Segment** is an allocated memory block within a Segmentor.

```mermaid
stateDiagram-v2
    [*] --> ALLOCATED_UNATTACHED: allocate_segment()
    
    ALLOCATED_UNATTACHED --> ALLOCATED_ATTACHED: attach_segment()
    ALLOCATED_ATTACHED --> ALLOCATED_UNATTACHED: detach_segment()
    
    ALLOCATED_UNATTACHED --> FREED: free_segment()
    ALLOCATED_ATTACHED --> [*]: Error: Must detach first
    
    FREED --> [*]
    ALLOCATED_ATTACHED --> [*]: Error: Must detach first
    ALLOCATED_UNATTACHED --> [*]
    
    note right of FREED
        Returns memory to
        free extents pool
    end note
```

### 3.5 Backing Modes

```mermaid
flowchart TD
    subgraph BackingModes["Backing Modes"]
        N[NONE<br/>Value: 0]
        M[MEMORY_ONLY<br/>Value: 1<br/>Anonymous shared memory]
        F[FILE_BACKED<br/>Value: 2<br/>Memory-mapped file]
    end
    
    subgraph FileBacked["File-Backed Features"]
        FB1[Crash survival]
        FB2[Durability flush]
        FB3[Metadata serialization]
        FB4[Auto restore on reopen]
    end
    
    F --> FB1 & FB2 & FB3 & FB4
    
    style N fill:#eceff1
    style M fill:#bbdefb
    style F fill:#c8e6c9
```

---

## 4. Getting Started

### 4.1 Prerequisites

| Requirement | Minimum Version |
|-------------|-----------------|
| C++ Compiler | C++17 compatible (MSVC, GCC, Clang) |
| CMake | 3.20+ |
| Python | 3.6+ (for bindings) |
| .NET | 6.0+ (for C# bindings) |

### 4.2 Repository Structure

```mermaid
graph TD
    ROOT[02.00_SharedMemorySystem_Stable_ObjectDriven]
    
    SRC[src/]
    CORE[core/ipc_physical_core/]
    DOM[domain/]
    FM[file_mapper/]
    SG[segmentor/]
    ST[supporting_types/]
    ORCH[orchestration/system_actor/]
    ABI[interop/thin_c_abi/]
    
    BIND[bindings/]
    PY[python_ffi/]
    CS[csharp_ffi/]
    
    TEST[tests/]
    DOCS[docs/]
    ART[artifacts/bin/]
    
    ROOT --> SRC & BIND & TEST & DOCS & ART
    SRC --> CORE & DOM & ORCH & ABI
    DOM --> FM & SG & ST
    BIND --> PY & CS
    
    style ROOT fill:#e3f2fd,stroke:#1565c0,stroke-width:3px
    style SRC fill:#fff9c4
    style CORE fill:#ffcdd2
    style ORCH fill:#c8e6c9
    style ABI fill:#e1bee7
    style BIND fill:#bbdefb
```

### 4.3 Building the Project

#### Windows (Visual Studio Developer Command Prompt)

```mermaid
flowchart LR
    A([Start]) --> B[mkdir build]
    B --> C[cd build]
    C --> D[cmake ..]
    D --> E[cmake --build]
    E --> F([Output:<br/>artifacts/bin/thin_c_abi.dll])
    
    style D fill:#e3f2fd
    style E fill:#c8e6c9
    style F fill:#fff9c4
```

```batch
cd 02.00_SharedMemorySystem_Stable_ObjectDriven
mkdir build && cd build
cmake .. -DSHM_ENABLE_TESTING=ON -DSHM_BUILD_THIN_C_ABI=ON
cmake --build . --config Release
```

#### Build Options

| Option | Default | Description |
|--------|---------|-------------|
| `SHM_ENABLE_TESTING` | ON | Build test targets |
| `SHM_BUILD_THIN_C_ABI` | ON | Build thin_c_abi.dll |
| `SHM_WARNINGS_AS_ERRORS` | OFF | Treat warnings as errors |

---

## 5. Quick Start Guide

### 5.1 Basic Workflow

```mermaid
sequenceDiagram
    participant User
    participant Actor as System Actor
    participant Admin as CentralAdmin
    participant Core as Physical Core
    
    User->>Actor: create_mapper()
    Actor->>Admin: create_mapper()
    Admin-->>Actor: mapper_id
    Actor-->>User: mapper_id
    
    User->>Actor: open_mapper(mapper_id)
    Actor->>Admin: open_mapper(mapper_id)
    Admin->>Core: open FileMapper
    Core-->>Admin: success
    Admin-->>Actor: success
    Actor-->>User: success
    
    User->>Actor: create_segmentor(mapper_id, ...)
    Actor->>Admin: create_segmentor()
    Admin->>Core: create Segmentor
    Core-->>Admin: segmentor_id
    Admin-->>Actor: segmentor_id
    Actor-->>User: segmentor_id
    
    User->>Actor: allocate_segment(mapper_id, segmentor_id, size)
    Actor->>Admin: allocate_segment()
    Admin->>Core: allocate (first-fit)
    Core-->>Admin: segment_id, offset
    Admin-->>Actor: result
    Actor-->>User: segment_id
    
    Note over User,Core: Use segment at offset in shared memory
    
    User->>Actor: free_segment(...)
    User->>Actor: close_mapper(mapper_id)
    User->>Actor: delete_mapper(mapper_id)
```

### 5.2 C++ Example

```cpp
#include "system_actor.hpp"
#include "central_admin.hpp"
#include "file_mapper.hpp"

int main() {
    // 1. Create CentralAdmin (real owner)
    ipc::physical_core::CentralAdmin admin;

    // 2. Create System Actor (representative for FFIs)
    ipc::system_actor::system_actor actor(admin);

    // 3. Create and open mapper
    auto [r1, mapper_id] = actor.administrative().create_mapper();
    auto r2 = actor.administrative().open_mapper(mapper_id);

    // 4. Configure file-backed mode
    auto r3 = actor.administrative().configure_mapper_backing_mode(
        mapper_id,
        ipc::physical_core::backing_mode::file_backed
    );

    // 5. Create segmentor
    auto [r4, segmentor_id] = actor.managerial().create_segmentor(
        mapper_id,
        0,          // base_offset
        1024 * 1024 // 1MB capacity
    );

    // 6. Allocate segment
    auto [r5, segment_id] = actor.managerial().allocate_segment(
        mapper_id,
        segmentor_id,
        4096        // 4KB size
    );

    // 7. Query status
    auto view = actor.query().segment_status_by_id(mapper_id, segmentor_id, segment_id);

    // 8. Cleanup
    actor.managerial().free_segment(mapper_id, segmentor_id, segment_id);
    actor.administrative().close_mapper(mapper_id);
    actor.administrative().delete_mapper(mapper_id);

    return 0;
}
```

### 5.3 Python Example

```python
from python_ffi import SystemActorHandle, BackingMode

# 1. Load the ABI library
handle = SystemActorHandle.load("artifacts/bin/thin_c_abi.dll")

# 2. Create mapper
result, mapper_id = handle.administrative.create_mapper()
assert result.success, f"Failed: {result.code}"

# 3. Configure and open mapper
handle.administrative.configure_mapper_backing_mode(
    mapper_id, 
    BackingMode.FILE_BACKED
)
handle.administrative.open_mapper(mapper_id)

# 4. Create segmentor
_, segmentor_id = handle.managerial.create_segmentor(
    mapper_id,
    base_offset=0,
    capacity=1024 * 1024  # 1MB
)

# 5. Allocate segment
_, segment_id = handle.managerial.allocate_segment(
    mapper_id,
    segmentor_id,
    size=4096  # 4KB
)

# 6. Query status
status = handle.query.segment_status_by_id(mapper_id, segmentor_id, segment_id)
print(f"Segment {status.id}: offset={status.offset}, size={status.size}")

# 7. Cleanup
handle.managerial.free_segment(mapper_id, segmentor_id, segment_id)
handle.administrative.close_mapper(mapper_id)
handle.administrative.delete_mapper(mapper_id)
handle.destroy()
```

### 5.4 C# Example

```csharp
using SharedMemorySystem;

public class Example
{
    public static void Main()
    {
        // 1. Load the ABI library
        using var handle = SystemActorHandle.Load("artifacts/bin/thin_c_abi.dll");

        // 2. Create mapper
        var (result, mapperId) = handle.Administrative.CreateMapper();
        if (!result.Success)
            throw new Exception($"Failed: {result.Code}");

        // 3. Configure and open mapper
        handle.Administrative.ConfigureMapperBackingMode(
            mapperId,
            BackingMode.FileBacked
        );
        handle.Administrative.OpenMapper(mapperId);

        // 4. Create segmentor
        var (_, segmentorId) = handle.Managerial.CreateSegmentor(
            mapperId,
            baseOffset: 0,
            capacity: 1024 * 1024 // 1MB
        );

        // 5. Allocate segment
        var (_, segmentId) = handle.Managerial.AllocateSegment(
            mapperId,
            segmentorId,
            size: 4096 // 4KB
        );

        // 6. Query status
        var status = handle.Query.GetSegmentStatus(mapperId, segmentorId, segmentId);
        Console.WriteLine($"Segment {status.Id}: offset={status.Offset}, size={status.Size}");

        // 7. Cleanup
        handle.Managerial.FreeSegment(mapperId, segmentorId, segmentId);
        handle.Administrative.CloseMapper(mapperId);
        handle.Administrative.DeleteMapper(mapperId);
    }
}
```

---

## 6. API Reference

### 6.1 Administrative Surface

Manages mapper lifecycle (whole-system owner controls).

```mermaid
flowchart TD
    subgraph Admin["Administrative Interface"]
        CM[create_mapper]
        OM[open_mapper]
        CLM[close_mapper]
        DM[delete_mapper]
        CBM[configure_mapper_backing_mode]
    end
    
    subgraph StateCheck["State Transitions"]
        NC[CREATED_CLOSED]
        OP[OPENED]
        CL[CLOSED]
    end
    
    CM --> NC
    OM --> NC
    OM -->|requires NC| OP
    CLM --> OP
    CLM -->|flush if file-backed| CL
    OM --> CL
    DM -->|only if empty| NC
    
    style Admin fill:#ffcdd2
    style StateCheck fill:#fff9c4
```

| Function | Description |
|----------|-------------|
| `create_mapper` | Create new mapper, returns mapper_id |
| `open_mapper` | Open mapper for use |
| `close_mapper` | Close mapper, flush if file-backed |
| `delete_mapper` | Delete mapper (fails if segmentors exist) |
| `configure_mapper_backing_mode` | Set backing mode (before opening) |

### 6.2 Managerial Surface

Manages segmentors, packages, and segments (operational management).

```mermaid
flowchart TD
    subgraph SegOps["Segmentor Operations"]
        CSG[create_segmentor<br/>base_offset, capacity]
        DSG[delete_segmentor<br/>fails if packages/segments exist]
    end
    
    subgraph PkgOps["Package Operations"]
        CPK[create_package]
        DPK[delete_package<br/>fails if not empty]
    end
    
    subgraph SegMemOps["Segment Operations"]
        AS[allocate_segment<br/>first-fit allocation]
        FS[free_segment<br/>fails if attached]
        ATS[attach_segment<br/>to package]
        DTS[detach_segment<br/>from package]
    end
    
    CSG --> DSG
    CPK --> DPK
    AS --> ATS --> DTS --> FS
    
    style SegOps fill:#c8e6c9
    style PkgOps fill:#bbdefb
    style SegMemOps fill:#e1bee7
```

**Segmentor Operations**:
| Function | Description |
|----------|-------------|
| `create_segmentor` | Create segmentor with base_offset and capacity |
| `delete_segmentor` | Delete segmentor (fails if packages/segments exist) |

**Package Operations**:
| Function | Description |
|----------|-------------|
| `create_package` | Create empty package |
| `delete_package` | Delete package (fails if not empty) |

**Segment Operations**:
| Function | Description |
|----------|-------------|
| `allocate_segment` | Allocate segment of given size |
| `free_segment` | Free segment (fails if attached) |
| `attach_segment` | Attach segment to package |
| `detach_segment` | Detach segment from package |

### 6.3 Query Surface

Query status and readiness information.

```mermaid
flowchart LR
    subgraph Query["Query Interface"]
        QMS[query_mapper_state<br/>mapper_status_view]
        QMA[query_mapper_availability<br/>uint32_t]
        QAR[query_mapper_access_readiness<br/>access_readiness_view]
        QSI[query_segment_by_id<br/>segment_status_view]
        QSO[query_segment_by_offset<br/>segment_status_view]
        QPK[query_package<br/>package_status_view]
    end
    
    subgraph Views["Return Views"]
        MSV[mapper_status_view<br/>id, state, available,<br/>deletion_ready, backing_mode]
        ARV[access_readiness_view<br/>mapper_available, backing_ready,<br/>single_writer, mutation_required]
        SSV[segment_status_view<br/>id, offset, size, state, attached]
        PSV[package_status_view<br/>id, empty, membership_count]
    end
    
    QMS --> MSV
    QMA -->|1/0| ARV
    QAR --> ARV
    QSI --> SSV
    QSO --> SSV
    QPK --> PSV
    
    style Query fill:#bbdefb
    style Views fill:#fff9c4
```

### 6.4 Enumeration Surface

Enumerate counts and IDs of entities.

```mermaid
flowchart TD
    subgraph Counts["Count Functions"]
        EMC[enumerate_mappers_get_count]
        ESC[enumerate_segmentors_get_count]
        EPC[enumerate_packages_get_count]
        ESSC[enumerate_segments_get_count]
        EPSC[enumerate_package_segments_get_count]
    end
    
    subgraph IDs["ID Retrieval"]
        EMI[enumerate_mappers<br/>mapper_ids[]]
        ESI[enumerate_segmentors<br/>segmentor_ids[]]
        EPI[enumerate_packages<br/>package_ids[]]
        ESI2[enumerate_segments<br/>segment_ids[]]
        EPSI[enumerate_package_segments<br/>segment_ids[]]
    end
    
    EMC --> EMI
    ESC --> ESI
    EPC --> EPI
    ESSC --> ESI2
    EPSC --> EPSI
    
    style Counts fill:#e1bee7
    style IDs fill:#c8e6c9
```

### 6.5 Composed Surface

Convenience operations combining multiple steps.

```mermaid
flowchart LR
    subgraph Atomic["Atomic Operations"]
        CAO["create_and_open_mapper()
            ↳ create_mapper()
            ↳ open_mapper()"]
        
        CSP["create_segmentor_and_package()
             ↳ create_segmentor()
             ↳ create_package()"]
        
        ASA["allocate_segment_and_attach()
             ↳ allocate_segment()
             ↳ attach_segment()"]
        
        DSF["detach_segment_and_free()
             ↳ detach_segment()
             ↳ free_segment()"]
    end
    
    style Atomic fill:#fff9c4,stroke:#f9a825
```

| Function | Description |
|----------|-------------|
| `create_and_open_mapper` | Create + open in one call |
| `create_segmentor_and_package` | Create both in one call |
| `allocate_segment_and_attach` | Allocate + attach in one call |
| `detach_segment_and_free` | Detach + free in one call |

---

## 7. Persistence and Durability

### 7.1 File-Backed Mode

When a mapper is configured with `FILE_BACKED` mode:

```mermaid
flowchart TD
    subgraph Write["Write Path (flush)"]
        W1[Serialize metadata<br/>FMv1 format]
        W2[Flush memory data]
        W3[Write to file]
    end
    
    subgraph Read["Read Path (open)"]
        R1[Read metadata]
        R2[Parse FMv1 format]
        R3[Restore segmentors]
        R4[Restore packages]
        R5[Restore segments]
        R6[Rebuild free extents]
    end
    
    W1 --> W2 --> W3
    R1 --> R2 --> R3 --> R4 --> R5 --> R6
    
    style Write fill:#c8e6c9
    style Read fill:#bbdefb
```

**Metadata Format**:
```
┌─────────────────────────────────────────┐
│ Magic: "FMv1" (4 bytes)                │
├─────────────────────────────────────────┤
│ Version: 1 (4 bytes)                   │
├─────────────────────────────────────────┤
│ Segmentor Count (4 bytes)               │
├─────────────────────────────────────────┤
│ For Each Segmentor:                     │
│   - ID (8 bytes)                       │
│   - Base Offset (8 bytes)              │
│   - Capacity (8 bytes)                  │
│   - Segment Count (4 bytes)            │
│   - Segment Data (id, offset, size, attached) │
│   - Package Count (4 bytes)           │
│   - Package Data (id, member_ids[])     │
└─────────────────────────────────────────┘
```

### 7.2 Durability Contract

| Property | Guarantee |
|----------|-----------|
| Flush | Explicit flush writes metadata + data |
| Crash Recovery | On reopen, metadata restored, free extents recomputed |
| Atomicity | Flush is atomic for metadata; data flush is best-effort |

```mermaid
sequenceDiagram
    participant App
    participant Mapper as FileMapper
    participant Runtime as FileBackingRuntime
    participant File
    
    Note over App,File: Normal Operation
    App->>Mapper: allocate_segment()
    Mapper->>Runtime: write(data)
    
    Note over App,File: Durability Flush
    App->>Mapper: flush()
    Mapper->>Mapper: serialize_metadata()
    Mapper->>Runtime: flush_with_metadata()
    Runtime->>File: Write (metadata + data)
    File-->>Runtime: success
    Runtime-->>Mapper: success
    Mapper-->>App: success
    
    Note over App,File: Crash & Recovery
    App->>Mapper: close()
    App->>Mapper: open()
    Mapper->>Runtime: open()
    Runtime->>File: Read file
    File-->>Runtime: raw_data
    Mapper->>Mapper: restore_metadata()
    Mapper->>Mapper: rebuild free extents
```

---

## 8. Logging

### 8.1 Logging Contract

SharedMemorySystem logging is **outbound-only**:

```mermaid
flowchart TD
    subgraph Internal["SharedMemorySystem (Internal)"]
        Core[Physical Core]
        Actor[System Actor]
    end
    
    subgraph Bridge["Thin C ABI Bridge"]
        LogReg[Logger Registration]
    end
    
    subgraph External["External Consumer"]
        Callback[Logging Callback]
        Sink[Log Sink<br/>(file, console, etc.)]
    end
    
    Core -->|emit log record| Actor
    Actor -->|translate| LogReg
    LogReg -->|invoke| Callback
    Callback -->|no re-entry| Sink
    
    External -.->|register| LogReg
    
    style Internal fill:#ffcdd2
    style Bridge fill:#fff9c4
    style External fill:#c8e6c9
    style Sink fill:#bbdefb
```

**Rules**:
- Log records generated inside system propagate to outside through callbacks
- Outside owner receives: category, event_code, ids, value0-3, message
- **No business logic flows back** into system through logging

### 8.2 Callback Registration

```mermaid
sequenceDiagram
    participant Consumer
    participant ABI as Thin C ABI
    participant Actor as System Actor
    
    Consumer->>ABI: thin_c_abi_register_error_logger(handle, callback)
    ABI->>Actor: Register error callback
    Actor-->>Consumer: success
    
    Consumer->>ABI: thin_c_abi_register_warning_logger(handle, callback)
    Consumer->>ABI: thin_c_abi_register_info_logger(handle, callback)
    Consumer->>ABI: thin_c_abi_register_debug_logger(handle, callback)
    
    Note over Consumer,Actor: Normal operation triggers callback
    
    Actor->>Consumer: callback(category, event_code, actor_id, mapper_id, value0, value1, message)
    Consumer->>Consumer: Log to external sink
    
    Note over Consumer: REENTRANCY VIOLATION if callback calls thin_c_abi_* APIs
```

**Callback Signature**:
```c
typedef void (*error_logger_fn)(
    uint32_t category,
    uint32_t event_code,
    uint64_t actor_id,
    uint64_t mapper_id,
    uint64_t value0,
    uint64_t value1,
    const char* message
);
```

**No Reentrancy Rule**: Callbacks must not call back into `thin_c_abi_*` APIs during execution.

---

## 9. Error Handling

### 9.1 Result Codes

All operations return a `result` with a code:

```mermaid
flowchart TD
    subgraph Success["Success (Code 0)"]
        OK[SUCCESS]
    end
    
    subgraph Validation["Validation Errors"]
        IA[INVALID_ARGUMENT<br/>Code 2]
        IS[INVALID_STATE<br/>Code 5]
    end
    
    subgraph NotFound["Not Found (Code 3)"]
        NF[NOT_FOUND]
    end
    
    subgraph Existence["Existence Errors"]
        AE[ALREADY_EXISTS<br/>Code 4]
        AS[ATTACHED_SEGMENT<br/>Code 8]
    end
    
    subgraph Deletion["Deletion Errors (Code 6)"]
        BC[BLOCKED_BY_CHILDREN]
    end
    
    subgraph Resource["Resource Errors"]
        SP[INSUFFICIENT_SPACE<br/>Code 7]
        IO[IO_FAILURE<br/>Code 9]
    end
    
    subgraph Generic["Generic (Code 1)"]
        FL[FAILURE]
    end
    
    style Success fill:#c8e6c9
    style Validation fill:#fff9c4
    style Deletion fill:#ffcdd2
    style Resource fill:#ffccbc
```

| Code | Name | Description |
|------|------|-------------|
| 0 | SUCCESS | Operation succeeded |
| 1 | FAILURE | General failure |
| 2 | INVALID_ARGUMENT | Invalid input parameter |
| 3 | NOT_FOUND | Entity not found |
| 4 | ALREADY_EXISTS | Entity already exists |
| 5 | INVALID_STATE | Invalid state for operation |
| 6 | BLOCKED_BY_CHILDREN | Deletion blocked by children |
| 7 | INSUFFICIENT_SPACE | Not enough space |
| 8 | ATTACHED_SEGMENT | Segment is attached |
| 9 | IO_FAILURE | File I/O error |

### 9.2 Error Propagation

```mermaid
flowchart TD
    subgraph Layer1["Physical Core (C++)"]
        PC[result<br/>result_code enum]
    end
    
    subgraph Layer2["System Actor"]
        SA[actor_result<br/>translated codes]
    end
    
    subgraph Layer3["Thin C ABI"]
        ABI[thin_c_abi_result<br/>C struct]
    end
    
    subgraph Layer4["Foreign Language FFI"]
        FFI[OperationResult<br/>Python/C# wrapper]
    end
    
    PC -->|translate| SA
    SA -->|translate| ABI
    ABI -->|translate| FFI
    
    style Layer1 fill:#ffcdd2
    style Layer2 fill:#fff9c4
    style Layer3 fill:#bbdefb
    style Layer4 fill:#c8e6c9
```

---

## 10. Troubleshooting

### Common Issues

```mermaid
flowchart TD
    subgraph Issues["Common Issues"]
        BC[BLOCKED_BY_CHILDREN<br/>Cannot delete]
        IS[INVALID_STATE<br/>Cannot open]
        SP[INSUFFICIENT_SPACE<br/>Allocation failed]
        DLL[DLL not found<br/>OSError/DllNotFoundException]
    end
    
    subgraph Solutions["Solutions"]
        S_BC[Delete children first<br/>Segment → Package → Segmentor → Mapper]
        S_IS[Check state first<br/>Ensure capacity set]
        S_SP[Free segments or<br/>increase capacity]
        S_DLL[Set path to<br/>artifacts/bin/thin_c_abi.dll]
    end
    
    BC --> S_BC
    IS --> S_IS
    SP --> S_SP
    DLL --> S_DLL
    
    style Issues fill:#ffcdd2
    style Solutions fill:#c8e6c9
```

| Issue | Cause | Solution |
|-------|-------|----------|
| `BLOCKED_BY_CHILDREN` on delete | Children still exist | Delete children first (bottom-up) |
| `INVALID_STATE` on open | Already opened or not configured | Check state, ensure capacity set |
| `INSUFFICIENT_SPACE` | No free extents large enough | Free segments or increase capacity |
| Python `OSError: DLL not found` | DLL not in path | Set path to `artifacts/bin/thin_c_abi.dll` |
| C# `DllNotFoundException` | Same as above | Copy DLL to output directory |

### Debug Tips

1. **Check Mapper State**: Use `query_mapper_state` before operations
2. **Check Readiness**: Use `query_mapper_access_readiness` to verify open status
3. **Enumerate First**: List existing entities to understand current state
4. **Logging**: Register debug logger to trace internal events

```mermaid
flowchart TD
    subgraph Debug["Debug Workflow"]
        D1[1. Enumerate mappers]
        D2[2. For each mapper:<br/>query_mapper_state]
        D3[3. Check segmentors:<br/>enumerate_segmentors]
        D4[4. Check segments:<br/>enumerate_segments]
        D5[5. Register debug logger<br/>for event tracing]
    end
    
    D1 --> D2 --> D3 --> D4 --> D5
    
    style Debug fill:#fff9c4
```

---

## Appendix A: File Locations

| Component | Header Location |
|-----------|-----------------|
| Physical Core | `src/core/ipc_physical_core/*.hpp` |
| FileMapper | `src/domain/file_mapper/file_mapper.hpp` |
| Segmentor | `src/domain/segmentor/segmentor.hpp` |
| System Actor | `src/orchestration/system_actor/system_actor.hpp` |
| Thin C ABI | `src/interop/thin_c_abi/include/thin_c_abi*.h` |

## Appendix B: Build Output

After building, the DLL is copied to:
```
artifacts/bin/thin_c_abi.dll
```

On MSYS2/MinGW, runtime DLLs (libstdc++, libgcc) are also copied for portability.

---

*Document Version: 1.0*  
*Last Updated: Based on codebase analysis of 02.00_SharedMemorySystem_Stable_ObjectDriven*
