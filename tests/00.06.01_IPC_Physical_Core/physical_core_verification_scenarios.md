# Physical Core Verification Scenarios

## 1. Blocking Scenarios
1. mapper guarded deletion
2. segmentor guarded deletion
3. package guarded deletion
4. free attached segment rejected
5. invalid file-backed policy rejected
6. first-fit allocation correctness
7. merged free extent reuse

### Planned Test IDs (Traceability)
- UT-ADM-003: CentralAdmin delete_mapper blocked_by_children when mapper not deletion_ready
- UT-MAP-006: FileMapper deletion_ready gating (children exist)
- UT-SEG-010: Segmentor empty_for_deletion gating
- UT-SEG-005: Segmentor free_segment rejects attached_segment
- UT-MAP-001: File backing policy validation rejects invalid path
- UT-SEG-004: Segmentor free extent merge + reuse (first-fit / merged extents)

## 2. Implemented in Test Header
1. mapper lifecycle
2. mapper readiness
3. segmentor/package lifecycle
4. allocation/attach/detach/free
5. invalid file policy
6. lookup paths

### Planned Test IDs (Traceability)
- UT-ADM-002: Unknown id -> not_found
- UT-MAP-004: Readiness projection open/close
- UT-SEG-003: Insufficient space allocation path
- UT-PKG-001: Duplicate membership guard
- UT-PKG-002: Detach absent membership -> not_found

## 3. Remaining Immediate Extension Candidates
1. package duplicate membership explicit path
2. detach absent membership explicit path
3. insufficient-space scenario
4. file-backed valid-path readiness scenario
