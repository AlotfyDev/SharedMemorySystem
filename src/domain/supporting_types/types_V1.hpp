#pragma once

#include <cstddef>
#include <cstdint>

namespace ipc::physical_core {

/**
 * 1. File Purpose
 * 1.1. Defines primitive identities and scalar aliases for the Physical Core.
 */

using MapperId = std::uint64_t;
using SegmentorId = std::uint64_t;
using PackageId = std::uint64_t;
using SegmentId = std::uint64_t;

using Offset = std::uint64_t;
using Size = std::uint64_t;

} // namespace ipc::physical_core
