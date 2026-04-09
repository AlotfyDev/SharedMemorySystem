#pragma once
namespace ipc::physical_core {
struct guarded_deletion_policy final {
    static constexpr bool mapper_requires_no_segmentors() noexcept { return true; }
    static constexpr bool segmentor_requires_no_packages_or_segments() noexcept { return true; }
    static constexpr bool package_requires_no_attached_segments() noexcept { return true; }
    static constexpr bool segment_requires_detach_before_free() noexcept { return true; }
};
}
