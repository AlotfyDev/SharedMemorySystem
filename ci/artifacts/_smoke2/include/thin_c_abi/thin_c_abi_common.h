#ifndef THIN_C_ABI_COMMON_H
#define THIN_C_ABI_COMMON_H

/**
 * 1. File Purpose
 * 1.1. Defines common ABI compatibility macros for the Thin C ABI revised package.
 * 1.2. Integrates platform-aware calling convention and export visibility shaping.
 *
 * 2. Mapping
 * 2.1. Feedback Review:
 *      2.1.1. G1 -> Fully Integrated
 *      2.1.2. G2 -> Fully Integrated
 *      2.1.3. G5 -> Structurally Enforced
 *
 * 3. ABI Usage Assumptions
 * 3.1. Administrative and managerial use is currently assumed to be single-owner and serialized.
 * 3.2. No general thread-safety guarantee is provided at this stage.
 * 3.3. Caller-side synchronization remains the caller's responsibility where relevant.
 */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#define THIN_C_ABI_EXTERN_C_BEGIN extern "C" {
#define THIN_C_ABI_EXTERN_C_END }
#else
#define THIN_C_ABI_EXTERN_C_BEGIN
#define THIN_C_ABI_EXTERN_C_END
#endif

#if defined(_WIN32) || defined(_WIN64)
    #ifdef THIN_C_ABI_BUILDING_DLL
        #define THIN_C_ABI_EXPORT __declspec(dllexport)
    #else
        #define THIN_C_ABI_EXPORT __declspec(dllimport)
    #endif
    #define THIN_C_ABI_CALL __cdecl
#else
    #define THIN_C_ABI_EXPORT __attribute__((visibility("default")))
    #define THIN_C_ABI_CALL
#endif

#endif /* THIN_C_ABI_COMMON_H */