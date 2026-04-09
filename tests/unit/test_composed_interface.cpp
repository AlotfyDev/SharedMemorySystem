// Unit test harness index (tagging pass)
//
// This file intentionally focuses on traceability tags first:
// it is a stable landing place for UT-/IT- ids so the planned-test mapping becomes strong.
// Implementations can be added incrementally without changing ids.
//
// NOTE: This is not wired into a build target yet. It is a TODO-index for the upcoming unit harness.

// CentralAdmin
// TODO(UT-ADM-001): create_mapper rejects already_exists
// TODO(UT-ADM-002): delete_mapper returns not_found for unknown id
// TODO(UT-ADM-003): delete_mapper blocked_by_children when mapper not deletion_ready
// TODO(UT-ADM-004): mapper_ids returns only live ids

// FileMapper
// TODO(UT-MAP-001): invalid file-backed policy rejected (PATH_INVALID)
// TODO(UT-MAP-002): configure_* rejected after open (INVALID_STATE)
// TODO(UT-MAP-003): open requires runtime_capacity!=0 (INVALID_ARGUMENT)
// TODO(UT-MAP-004): readiness projection open/close contract
// TODO(UT-MAP-005): create_segmentor rejects already_exists
// TODO(UT-MAP-006): deletion_ready true iff no segmentors exist
// TODO(UT-MAP-007): delete_segmentor blocked when not empty_for_deletion

// Segmentor
// TODO(UT-SEG-001): allocate(size=0) invalid_argument
// TODO(UT-SEG-002): allocate rejects already_exists
// TODO(UT-SEG-003): allocate insufficient_space path
// TODO(UT-SEG-004): free extent merge + reuse determinism
// TODO(UT-SEG-005): free_segment rejects attached_segment
// TODO(UT-SEG-006): attach requires package+segment exist (NOT_FOUND)
// TODO(UT-SEG-007): duplicate membership guard
// TODO(UT-SEG-008): attach already-attached -> invalid_state
// TODO(UT-SEG-009): delete_package blocked_by_children when non-empty
// TODO(UT-SEG-010): empty_for_deletion gating consistency

// SegmentsPackage
// TODO(UT-PKG-001): attach duplicate rejected (set semantics)
// TODO(UT-PKG-002): detach absent membership -> not_found
// TODO(UT-PKG-003): package empty/deletion readiness semantics

// SystemActor
// TODO(IT-ACTOR-001): consumer surface separation (admin/managerial/consuming)
// TODO(IT-ACTOR-002): actor_result_code -> thin_c_abi_result mapping completeness
// TODO(IT-ACTOR-003): composed interface delegation equivalence to explicit sequence

// Thin C ABI
// TODO(UT-ABI-001): transport-thin compliance (ActorId-only token; registry owns state)
// TODO(UT-ABI-002): argument validation matrix completeness
// TODO(UT-ABI-003): view correctness + query/enumeration consistency matrix
// TODO(UT-ABI-004): logging callback contract coverage (success + failure events)
