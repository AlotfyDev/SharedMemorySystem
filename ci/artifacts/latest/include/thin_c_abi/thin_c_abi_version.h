#ifndef THIN_C_ABI_VERSION_H
#define THIN_C_ABI_VERSION_H

// ABI versioning policy:
// - Header set is the single source of truth for ABI consumers.
// - The ABI is considered "frozen" only when these numbers are explicitly gated in CI.

#define THIN_C_ABI_VERSION_MAJOR 0
#define THIN_C_ABI_VERSION_MINOR 1
#define THIN_C_ABI_VERSION_PATCH 0

#define THIN_C_ABI_VERSION_STRING "0.1.0"

#endif /* THIN_C_ABI_VERSION_H */

