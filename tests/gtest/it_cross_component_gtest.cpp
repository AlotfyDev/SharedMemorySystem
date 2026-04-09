#include <gtest/gtest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "system_actor.hpp"

namespace {

static void sort_ids(std::vector<std::uint64_t>& v) {
    std::sort(v.begin(), v.end());
}

} // namespace

TEST(IT_INT_001, HappyPathFullStackLifecycle) {
    // IT-INT-001
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;
    const std::uint64_t pid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());

    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 256).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, pid).ok());

    std::uint64_t off1 = 0;
    std::uint64_t off2 = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 16, off1).ok());
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 2, 16, off2).ok());
    EXPECT_EQ(off1, 0U);
    EXPECT_EQ(off2, 16U);

    ASSERT_TRUE(actor.managerial().attach_segment(mid, sid, pid, 1).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(mid, sid, pid, 2).ok());

    ipc::system_actor::package_status_view pkg{};
    ASSERT_TRUE(actor.query().query_package(mid, sid, pid, pkg).ok());
    EXPECT_EQ(pkg.empty, 0U);
    EXPECT_EQ(pkg.membership_count, 2U);

    std::vector<std::uint64_t> member_ids{};
    ASSERT_TRUE(actor.query().enumerate_package_segments(mid, sid, pid, member_ids).ok());
    sort_ids(member_ids);
    ASSERT_EQ(member_ids.size(), 2U);
    EXPECT_EQ(member_ids[0], 1U);
    EXPECT_EQ(member_ids[1], 2U);

    // Cleanup order: detach -> free -> delete package -> delete segmentor -> close/delete mapper.
    ASSERT_TRUE(actor.managerial().detach_segment(mid, sid, pid, 1).ok());
    ASSERT_TRUE(actor.managerial().detach_segment(mid, sid, pid, 2).ok());
    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 1).ok());
    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 2).ok());

    ASSERT_TRUE(actor.managerial().delete_package(mid, sid, pid).ok());
    ASSERT_TRUE(actor.managerial().delete_segmentor(mid, sid).ok());

    ASSERT_TRUE(actor.administrative().close_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().delete_mapper(mid).ok());
}

TEST(IT_INT_002, DeletionGating_MapperBlockedByChildren) {
    // IT-INT-002
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 64).ok());

    const auto r = actor.administrative().delete_mapper(mid);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::blocked_by_children);

    ASSERT_TRUE(actor.managerial().delete_segmentor(mid, sid).ok());
    ASSERT_TRUE(actor.administrative().close_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().delete_mapper(mid).ok());
}

TEST(IT_INT_003, DeletionGating_SegmentorBlockedByChildren) {
    // IT-INT-003
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, 1).ok());

    const auto r = actor.managerial().delete_segmentor(mid, sid);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::blocked_by_children);

    ASSERT_TRUE(actor.managerial().delete_package(mid, sid, 1).ok());
    ASSERT_TRUE(actor.managerial().delete_segmentor(mid, sid).ok());
}

TEST(IT_INT_004, DeletionGating_PackageNonEmptyBlocksDelete) {
    // IT-INT-004
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;
    const std::uint64_t pid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, pid).ok());

    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 8, off).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(mid, sid, pid, 1).ok());

    const auto r = actor.managerial().delete_package(mid, sid, pid);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::blocked_by_children);

    ASSERT_TRUE(actor.managerial().detach_segment(mid, sid, pid, 1).ok());
    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 1).ok());
    ASSERT_TRUE(actor.managerial().delete_package(mid, sid, pid).ok());
}

TEST(IT_INT_005, AttachedSegmentPreventsFree) {
    // IT-INT-005
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;
    const std::uint64_t pid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, pid).ok());

    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 8, off).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(mid, sid, pid, 1).ok());

    const auto r = actor.managerial().free_segment(mid, sid, 1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::attached_segment);

    ASSERT_TRUE(actor.managerial().detach_segment(mid, sid, pid, 1).ok());
    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 1).ok());
}

TEST(IT_INT_006, DuplicateMembershipGuard) {
    // IT-INT-006
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;
    const std::uint64_t pid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, pid).ok());

    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 8, off).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(mid, sid, pid, 1).ok());

    const auto r2 = actor.managerial().attach_segment(mid, sid, pid, 1);
    EXPECT_TRUE(r2.failed());
    EXPECT_EQ(r2.code, ipc::system_actor::actor_result_code::duplicate_membership);

    ipc::system_actor::package_status_view pkg{};
    ASSERT_TRUE(actor.query().query_package(mid, sid, pid, pkg).ok());
    EXPECT_EQ(pkg.membership_count, 1U);
}

TEST(IT_INT_007, DetachAbsentMembershipGuard) {
    // IT-INT-007
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;
    const std::uint64_t pid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid, sid, pid).ok());

    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 8, off).ok());

    const auto r = actor.managerial().detach_segment(mid, sid, pid, 1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::not_found);

    ipc::system_actor::package_status_view pkg{};
    ASSERT_TRUE(actor.query().query_package(mid, sid, pid, pkg).ok());
    EXPECT_EQ(pkg.membership_count, 0U);
}

TEST(IT_INT_008, AllocationCapacityEnforcement) {
    // IT-INT-008
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 32).ok());

    std::uint64_t off = 0;
    const auto r = actor.managerial().allocate_segment(mid, sid, 1, 33, off);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::system_actor::actor_result_code::insufficient_space);

    std::vector<std::uint64_t> seg_ids{};
    ASSERT_TRUE(actor.query().enumerate_segments(mid, sid, seg_ids).ok());
    EXPECT_TRUE(seg_ids.empty());
}

TEST(IT_INT_009, ExtentMergeAndReuse) {
    // IT-INT-009
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;
    const std::uint64_t sid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid, sid, 0, 64).ok());

    std::uint64_t off_a = 0;
    std::uint64_t off_b = 0;
    std::uint64_t off_c = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 1, 8, off_a).ok());
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 2, 8, off_b).ok());
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 3, 8, off_c).ok());
    EXPECT_EQ(off_a, 0U);
    EXPECT_EQ(off_b, 8U);
    EXPECT_EQ(off_c, 16U);

    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 2).ok());
    ASSERT_TRUE(actor.managerial().free_segment(mid, sid, 1).ok());

    std::uint64_t off_ab = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid, sid, 4, 16, off_ab).ok());
    EXPECT_EQ(off_ab, 0U);
}

TEST(IT_INT_010, FileBackedReadinessProjection) {
    // IT-INT-010
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    const std::uint64_t mid = 1;

    ASSERT_TRUE(actor.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor.administrative().configure_mapper_backing_mode(mid, 2U).ok()); // file_backed
    ASSERT_TRUE(actor.administrative().open_mapper(mid).ok());

    ipc::system_actor::access_readiness_view v_open{};
    ASSERT_TRUE(actor.query().query_access_readiness(mid, v_open).ok());
    EXPECT_EQ(v_open.mapper_available, 1U);
    EXPECT_EQ(v_open.backing_ready, 1U);

    ASSERT_TRUE(actor.administrative().close_mapper(mid).ok());

    ipc::system_actor::access_readiness_view v_closed{};
    ASSERT_TRUE(actor.query().query_access_readiness(mid, v_closed).ok());
    EXPECT_EQ(v_closed.mapper_available, 0U);
    EXPECT_EQ(v_closed.backing_ready, 0U);
}

TEST(IT_INT_011, IdSpaceIsolationBetweenActors) {
    // IT-INT-011
    // Each actor instance should own its own "world" unless the design explicitly globalizes ids.
    ipc::physical_core::CentralAdmin root1{};
    ipc::physical_core::CentralAdmin root2{};
    ipc::system_actor::system_actor actor1{root1};
    ipc::system_actor::system_actor actor2{root2};

    const std::uint64_t mid = 1;

    ASSERT_TRUE(actor1.administrative().create_mapper(mid).ok());
    ASSERT_TRUE(actor2.administrative().create_mapper(mid).ok());

    // Mapper id should exist in both, independently.
    ipc::system_actor::mapper_status_view v1{};
    ipc::system_actor::mapper_status_view v2{};
    ASSERT_TRUE(actor1.query().query_mapper_status(mid, v1).ok());
    ASSERT_TRUE(actor2.query().query_mapper_status(mid, v2).ok());

    // Deleting in actor1 should not affect actor2.
    ASSERT_TRUE(actor1.administrative().delete_mapper(mid).ok());
    const auto r2 = actor2.query().query_mapper_status(mid, v2);
    EXPECT_TRUE(r2.ok());
}

