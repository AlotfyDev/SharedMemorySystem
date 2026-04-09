#include <gtest/gtest.h>

#include "file_backing_policy.hpp"
#include "file_mapper.hpp"

TEST(UT_MAP_001, FileBackedPolicyWithoutPathRejected) {
    // UT-MAP-001
    ipc::physical_core::file_backing_policy p{};
    p.mode = ipc::physical_core::backing_mode::file_backed;
    p.path = nullptr;

    const auto r = ipc::physical_core::validate_file_policy(p);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::path_invalid);

    ipc::physical_core::FileMapper m{1};
    const auto r2 = m.configure_backing_policy(p);
    EXPECT_TRUE(r2.failed());
    EXPECT_EQ(r2.code, ipc::physical_core::result_code::path_invalid);
}

TEST(UT_MAP_003, OpenRequiresRuntimeCapacity) {
    // UT-MAP-003
    ipc::physical_core::FileMapper m{1};
    const auto r = m.open();
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::invalid_argument);
}

TEST(UT_MAP_004, ReadinessProjectionOpenClose) {
    // UT-MAP-004
    ipc::physical_core::FileMapper m{1};
    ASSERT_TRUE(m.configure_runtime_capacity(128).ok());

    auto r = m.open();
    ASSERT_TRUE(r.ok());

    const auto open_ready = m.access_readiness();
    EXPECT_EQ(open_ready.mapper_available, 1U);
    EXPECT_EQ(open_ready.backing_ready, 1U);

    r = m.close();
    ASSERT_TRUE(r.ok());

    const auto closed_ready = m.access_readiness();
    EXPECT_EQ(closed_ready.mapper_available, 0U);
    EXPECT_EQ(closed_ready.backing_ready, 0U);
}

TEST(UT_MAP_002, ConfigureAfterOpenRejected) {
    // UT-MAP-002
    ipc::physical_core::FileMapper m{1};
    ASSERT_TRUE(m.configure_runtime_capacity(128).ok());
    ASSERT_TRUE(m.open().ok());

    const auto r1 = m.configure_runtime_capacity(256);
    EXPECT_TRUE(r1.failed());
    EXPECT_EQ(r1.code, ipc::physical_core::result_code::invalid_state);

    ipc::physical_core::file_backing_policy p{};
    p.mode = ipc::physical_core::backing_mode::memory_only;
    const auto r2 = m.configure_backing_policy(p);
    EXPECT_TRUE(r2.failed());
    EXPECT_EQ(r2.code, ipc::physical_core::result_code::invalid_state);
}

TEST(UT_MAP_005, CreateSegmentorAlreadyExists) {
    // UT-MAP-005
    ipc::physical_core::FileMapper m{1};
    ASSERT_TRUE(m.create_segmentor(1, 0, 128).ok());
    const auto r = m.create_segmentor(1, 0, 128);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::already_exists);
}

TEST(UT_MAP_006, DeletionReadyDependsOnChildren) {
    // UT-MAP-006
    ipc::physical_core::FileMapper m{1};
    EXPECT_TRUE(m.deletion_ready());

    ASSERT_TRUE(m.create_segmentor(1, 0, 128).ok());
    EXPECT_FALSE(m.deletion_ready());

    ASSERT_TRUE(m.delete_segmentor(1).ok());
    EXPECT_TRUE(m.deletion_ready());
}

TEST(UT_MAP_007, DeleteSegmentorBlockedWhenNotEmptyForDeletion) {
    // UT-MAP-007
    ipc::physical_core::FileMapper m{1};
    ASSERT_TRUE(m.create_segmentor(1, 0, 128).ok());

    auto* seg = m.find_segmentor(1);
    ASSERT_NE(seg, nullptr);

    // Create a package so the segmentor is not empty_for_deletion.
    ASSERT_TRUE(seg->create_package(1).ok());

    const auto r = m.delete_segmentor(1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::blocked_by_children);

    // Cleanup so the segmentor becomes deletable.
    ASSERT_TRUE(seg->delete_package(1).ok());
    ASSERT_TRUE(m.delete_segmentor(1).ok());
}
