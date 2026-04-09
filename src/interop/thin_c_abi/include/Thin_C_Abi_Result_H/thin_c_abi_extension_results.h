#ifndef THIN_C_ABI_EXTENSION_RESULTS_H
#define THIN_C_ABI_EXTENSION_RESULTS_H

#include <stdint.h>

typedef enum thin_c_abi_result_code_e {
    THIN_C_ABI_RESULT_OK = 0,
    THIN_C_ABI_RESULT_NOT_FOUND = 1,
    THIN_C_ABI_RESULT_ALREADY_EXISTS = 2,
    THIN_C_ABI_RESULT_INVALID_ARGUMENT = 3,
    THIN_C_ABI_RESULT_INVALID_STATE = 4,
    THIN_C_ABI_RESULT_INSUFFICIENT_SPACE = 5,
    THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN = 6,
    THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE = 7,
    THIN_C_ABI_RESULT_BACKING_UNAVAILABLE = 8,
    THIN_C_ABI_RESULT_ACCESS_NOT_READY = 9,
    THIN_C_ABI_RESULT_PATH_INVALID = 10,
    THIN_C_ABI_RESULT_IO_FAILURE = 11,
    THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE = 12,
    THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP = 13,
    THIN_C_ABI_RESULT_ATTACHED_SEGMENT = 14,
    THIN_C_ABI_RESULT_NOT_IMPLEMENTED = 15,
    // Logging callbacks are outbound-only and must not call back into any thin_c_abi_* API.
    // If a callback violates this rule, ABI entrypoints reject re-entrant calls with this result.
    THIN_C_ABI_RESULT_REENTRANCY_VIOLATION = 16
} thin_c_abi_result_code;

typedef struct thin_c_abi_result_s {
    uint32_t code;
} thin_c_abi_result;

#endif
