#include <algorithm>
#include <cstdint>
#include <vector>

#include <gtest/gtest.h>

#include "central_admin.hpp"
#include "system_actor.hpp"

namespace {

static bool contains_id(const std::vector<std::uint64_t>& v, const std::uint64_t id) {
    return std::find(v.begin(), v.end(), id) != v.end();
}

static void expect_set_eq(std::vector<std::uint64_t> got, std::vector<std::uint64_t> expected) {
    std::sort(got.begin(), got.end());
    got.erase(std::unique(got.begin(), got.end()), got.end());

    std::sort(expected.begin(), expected.end());
    expected.erase(std::unique(expected.begin(), expected.end()), expected.end());

    EXPECT_EQ(got, expected);
}

} // namespace

// CT-REG-001: Mapper registry semantics (create/delete/enumerate/query + already_exists/not_found).
TEST(CT_REG_001, MapperRegistry_CreateEnumerateDelete) {
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor(root);

    std::vector<std::uint64_t> mids{};
    EXPECT_TRUE(actor.query().enumerate_mappers(mids).ok());
    EXPECT_TRUE(mids.empty());

    EXPECT_TRUE(actor.administrative().create_mapper(1).ok());
    EXPECT_EQ(actor.administrative().create_mapper(1).code, ipc::system_actor::actor_result_code::already_exists);

    EXPECT_TRUE(actor.query().enumerate_mappers(mids).ok());
    ASSERT_TRUE(contains_id(mids, 1));

    ipc::system_actor::mapper_status_view mv{};
    EXPECT_TRUE(actor.query().query_mapper_status(1, mv).ok());
    EXPECT_EQ(mv.id, 1U);
    EXPECT_EQ(mv.opened, 0U); // created but not opened

    EXPECT_TRUE(actor.administrative().open_mapper(1).ok());
    EXPECT_TRUE(actor.query().query_mapper_status(1, mv).ok());
    EXPECT_EQ(mv.opened, 1U);

    EXPECT_TRUE(actor.administrative().close_mapper(1).ok());
    EXPECT_TRUE(actor.administrative().delete_mapper(1).ok());

    EXPECT_TRUE(actor.query().enumerate_mappers(mids).ok());
    EXPECT_FALSE(contains_id(mids, 1));

    EXPECT_EQ(actor.administrative().delete_mapper(1).code, ipc::system_actor::actor_result_code::not_found);
    EXPECT_EQ(actor.query().query_mapper_status(1, mv).code, ipc::system_actor::actor_result_code::not_found);
}

// CT-REG-002: Segmentor registry per mapper (uniqueness + blocked_by_children).
TEST(CT_REG_002, SegmentorRegistry_UniquenessAndBlockedByChildren) {
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor(root);

    ASSERT_TRUE(actor.administrative().create_mapper(10).ok());

    std::vector<std::uint64_t> sids{};
    EXPECT_EQ(actor.query().enumerate_segmentors(10, sids).code, ipc::system_actor::actor_result_code::ok);
    EXPECT_TRUE(sids.empty());

    EXPECT_TRUE(actor.managerial().create_segmentor(10, 7, 0, 256).ok());
    EXPECT_EQ(actor.managerial().create_segmentor(10, 7, 0, 256).code, ipc::system_actor::actor_result_code::already_exists);

    EXPECT_TRUE(actor.query().enumerate_segmentors(10, sids).ok());
    expect_set_eq(sids, {7});

    // Create child package to block deletion of segmentor.
    ASSERT_TRUE(actor.managerial().create_package(10, 7, 1).ok());
    EXPECT_EQ(actor.managerial().delete_segmentor(10, 7).code, ipc::system_actor::actor_result_code::blocked_by_children);

    ASSERT_TRUE(actor.managerial().delete_package(10, 7, 1).ok());
    EXPECT_TRUE(actor.managerial().delete_segmentor(10, 7).ok());

    EXPECT_TRUE(actor.query().enumerate_segmentors(10, sids).ok());
    EXPECT_TRUE(sids.empty());
}

// CT-REG-003: Package registry + membership registry behavior (blocked_by_children + enumerate membership).
TEST(CT_REG_003, PackageRegistry_MembershipAndBlockedByChildren) {
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor(root);

    ASSERT_TRUE(actor.administrative().create_mapper(20).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(20, 3, 0, 512).ok());

    std::vector<std::uint64_t> pids{};
    EXPECT_TRUE(actor.query().enumerate_packages(20, 3, pids).ok());
    EXPECT_TRUE(pids.empty());

    ASSERT_TRUE(actor.managerial().create_package(20, 3, 9).ok());
    EXPECT_EQ(actor.managerial().create_package(20, 3, 9).code, ipc::system_actor::actor_result_code::already_exists);

    EXPECT_TRUE(actor.query().enumerate_packages(20, 3, pids).ok());
    expect_set_eq(pids, {9});

    // Allocate and attach a segment -> package becomes non-empty, delete_package blocked.
    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(20, 3, 100, 64, off).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(20, 3, 9, 100).ok());

    std::vector<std::uint64_t> members{};
    ASSERT_TRUE(actor.query().enumerate_package_segments(20, 3, 9, members).ok());
    expect_set_eq(members, {100});

    EXPECT_EQ(actor.managerial().delete_package(20, 3, 9).code, ipc::system_actor::actor_result_code::blocked_by_children);

    ASSERT_TRUE(actor.managerial().detach_segment(20, 3, 9, 100).ok());
    ASSERT_TRUE(actor.managerial().free_segment(20, 3, 100).ok());
    ASSERT_TRUE(actor.managerial().delete_package(20, 3, 9).ok());

    EXPECT_TRUE(actor.query().enumerate_packages(20, 3, pids).ok());
    EXPECT_TRUE(pids.empty());
}

// CT-REG-004: Segment registry semantics (already_exists/not_found/attached guard + enumerate).
TEST(CT_REG_004, SegmentRegistry_AttachGuardAndEnumerate) {
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor(root);

    ASSERT_TRUE(actor.administrative().create_mapper(30).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(30, 1, 0, 256).ok());
    ASSERT_TRUE(actor.managerial().create_package(30, 1, 1).ok());

    std::vector<std::uint64_t> segs{};
    ASSERT_TRUE(actor.query().enumerate_segments(30, 1, segs).ok());
    EXPECT_TRUE(segs.empty());

    std::uint64_t off = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(30, 1, 1, 32, off).ok());
    EXPECT_EQ(actor.managerial().allocate_segment(30, 1, 1, 32, off).code, ipc::system_actor::actor_result_code::already_exists);

    ASSERT_TRUE(actor.query().enumerate_segments(30, 1, segs).ok());
    expect_set_eq(segs, {1});

    ASSERT_TRUE(actor.managerial().attach_segment(30, 1, 1, 1).ok());
    EXPECT_EQ(actor.managerial().free_segment(30, 1, 1).code, ipc::system_actor::actor_result_code::attached_segment);

    ASSERT_TRUE(actor.managerial().detach_segment(30, 1, 1, 1).ok());
    ASSERT_TRUE(actor.managerial().free_segment(30, 1, 1).ok());
    EXPECT_EQ(actor.managerial().free_segment(30, 1, 1).code, ipc::system_actor::actor_result_code::not_found);
}

// CT-REG-005: Registry isolation across mappers (same IDs under different mappers must not collide).
TEST(CT_REG_005, IsolationAcrossMappers_SameIdsDoNotCollide) {
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor(root);

    ASSERT_TRUE(actor.administrative().create_mapper(1).ok());
    ASSERT_TRUE(actor.administrative().create_mapper(2).ok());

    // Same segmentor id under different mapper ids.
    ASSERT_TRUE(actor.managerial().create_segmentor(1, 5, 0, 128).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(2, 5, 0, 128).ok());

    std::vector<std::uint64_t> s1{}, s2{};
    ASSERT_TRUE(actor.query().enumerate_segmentors(1, s1).ok());
    ASSERT_TRUE(actor.query().enumerate_segmentors(2, s2).ok());
    expect_set_eq(s1, {5});
    expect_set_eq(s2, {5});

    // Package exists only in mapper 1.
    ASSERT_TRUE(actor.managerial().create_package(1, 5, 9).ok());
    std::vector<std::uint64_t> p1{}, p2{};
    ASSERT_TRUE(actor.query().enumerate_packages(1, 5, p1).ok());
    ASSERT_TRUE(actor.query().enumerate_packages(2, 5, p2).ok());
    expect_set_eq(p1, {9});
    EXPECT_TRUE(p2.empty());

    // Operations on wrong mapper/segmentor combo should be NOT_FOUND.
    std::uint64_t off = 0;
    EXPECT_EQ(actor.managerial().allocate_segment(2, 999, 1, 8, off).code, ipc::system_actor::actor_result_code::not_found);
    EXPECT_EQ(actor.managerial().create_package(2, 999, 1).code, ipc::system_actor::actor_result_code::not_found);
    EXPECT_EQ(actor.query().enumerate_packages(2, 999, p2).code, ipc::system_actor::actor_result_code::not_found);
}

