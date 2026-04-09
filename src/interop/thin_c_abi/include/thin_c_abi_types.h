#ifndef THIN_C_ABI_TYPES_H
#define THIN_C_ABI_TYPES_H

#include "thin_c_abi_common.h"

THIN_C_ABI_EXTERN_C_BEGIN

// ActorId is the only identifier that should cross the ABI boundary for "who is calling".
// The in-process System Actor owns all internal handles/resources; external callers hold ids only.
typedef uint64_t thin_c_abi_actor_id;

typedef uint64_t thin_c_abi_mapper_id;
typedef uint64_t thin_c_abi_segmentor_id;
typedef uint64_t thin_c_abi_package_id;
typedef uint64_t thin_c_abi_segment_id;
typedef uint64_t thin_c_abi_offset_value;
typedef uint64_t thin_c_abi_size_value;

typedef enum thin_c_abi_backing_mode_e {
    THIN_C_ABI_BACKING_MODE_NONE = 0,
    THIN_C_ABI_BACKING_MODE_MEMORY_ONLY = 1,
    THIN_C_ABI_BACKING_MODE_FILE_BACKED = 2
} thin_c_abi_backing_mode;

typedef enum thin_c_abi_mapper_state_e {
    THIN_C_ABI_MAPPER_STATE_UNKNOWN = 0,
    THIN_C_ABI_MAPPER_STATE_CREATED_CLOSED = 1,
    THIN_C_ABI_MAPPER_STATE_OPENED = 2,
    THIN_C_ABI_MAPPER_STATE_CLOSED = 3
} thin_c_abi_mapper_state;

typedef enum thin_c_abi_segment_state_e {
    THIN_C_ABI_SEGMENT_STATE_UNKNOWN = 0,
    THIN_C_ABI_SEGMENT_STATE_ALLOCATED_UNATTACHED = 1,
    THIN_C_ABI_SEGMENT_STATE_ALLOCATED_ATTACHED = 2,
    THIN_C_ABI_SEGMENT_STATE_FREED = 3
} thin_c_abi_segment_state;

typedef struct thin_c_abi_mapper_status_view_s {
    thin_c_abi_mapper_id id;
    thin_c_abi_mapper_state state;
    uint32_t available;
    uint32_t deletion_ready;
    thin_c_abi_backing_mode backing_mode;
} thin_c_abi_mapper_status_view;

typedef struct thin_c_abi_access_readiness_view_s {
    thin_c_abi_mapper_id mapper;
    uint32_t mapper_available;
    uint32_t backing_ready;
    uint32_t owner_model_single_writer;
    uint32_t serialized_mutation_required;
} thin_c_abi_access_readiness_view;

typedef struct thin_c_abi_segment_status_view_s {
    thin_c_abi_segment_id id;
    thin_c_abi_offset_value offset;
    thin_c_abi_size_value size;
    thin_c_abi_segment_state state;
    uint32_t attached;
} thin_c_abi_segment_status_view;

typedef struct thin_c_abi_package_status_view_s {
    thin_c_abi_package_id id;
    uint32_t empty;
    uint64_t membership_count;
} thin_c_abi_package_status_view;

THIN_C_ABI_EXTERN_C_END

#endif /* THIN_C_ABI_TYPES_H */
