#include <gtest/gtest.h>

#include "segmentor.hpp"
#include "segments_package.hpp"

// These tests are L0 (component internals) and are deliberately deterministic.
// IDs are embedded as strings for traceability with the planned-test mapping CSVs.

TEST(UT_SEG_001, AllocateSizeZeroIsInvalidArgument) {
    // UT-SEG-001
    ipc::physical_core::Segmentor seg{1, 0, 64};
    ipc::physical_core::memory_offset out_off = 0;
    const auto r = seg.allocate_segment(1, 0, out_off);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::invalid_argument);
}

TEST(UT_SEG_003, AllocateInsufficientSpace) {
    // UT-SEG-003
    ipc::physical_core::Segmentor seg{1, 0, 64};
    ipc::physical_core::memory_offset out_off = 0;
    const auto r = seg.allocate_segment(1, 65, out_off);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::insufficient_space);
}

TEST(UT_SEG_002, AllocateAlreadyExistsDoesNotCorruptExtents) {
    // UT-SEG-002
    ipc::physical_core::Segmentor seg{1, 0, 64};
    ipc::physical_core::memory_offset off1 = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off1).ok());
    EXPECT_EQ(off1, 0U);

    // Same id again must be rejected, and must not consume/shift the free extents.
    ipc::physical_core::memory_offset off_dup = 0;
    const auto r_dup = seg.allocate_segment(1, 8, off_dup);
    EXPECT_TRUE(r_dup.failed());
    EXPECT_EQ(r_dup.code, ipc::physical_core::result_code::already_exists);

    ipc::physical_core::memory_offset off2 = 0;
    ASSERT_TRUE(seg.allocate_segment(2, 8, off2).ok());
    EXPECT_EQ(off2, 8U);
}

TEST(UT_SEG_004, FreeMergesAdjacentExtentsAndReusesDeterministically) {
    // UT-SEG-004
    // allocate A,B,C then free B then free A (adjacent) => merged extent (0..16)
    // then allocate size==A+B => should reuse at offset 0 deterministically.
    ipc::physical_core::Segmentor seg{1, 0, 64};

    ipc::physical_core::memory_offset off_a = 0;
    ipc::physical_core::memory_offset off_b = 0;
    ipc::physical_core::memory_offset off_c = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off_a).ok());
    ASSERT_TRUE(seg.allocate_segment(2, 8, off_b).ok());
    ASSERT_TRUE(seg.allocate_segment(3, 8, off_c).ok());
    EXPECT_EQ(off_a, 0U);
    EXPECT_EQ(off_b, 8U);
    EXPECT_EQ(off_c, 16U);

    ASSERT_TRUE(seg.free_segment(2).ok());
    ASSERT_TRUE(seg.free_segment(1).ok());

    ipc::physical_core::memory_offset off_ab = 0;
    ASSERT_TRUE(seg.allocate_segment(4, 16, off_ab).ok());
    EXPECT_EQ(off_ab, 0U);
}

TEST(UT_SEG_005, FreeAttachedSegmentRejected) {
    // UT-SEG-005
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.create_package(1).ok());
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());
    ASSERT_TRUE(seg.attach_segment(1, 1).ok());

    const auto r = seg.free_segment(1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::attached_segment);
}

TEST(UT_SEG_006, AttachRequiresPackageAndSegmentExist) {
    // UT-SEG-006
    ipc::physical_core::Segmentor seg{1, 0, 64};

    // Missing package and missing segment.
    {
        const auto r = seg.attach_segment(1, 1);
        EXPECT_TRUE(r.failed());
        EXPECT_EQ(r.code, ipc::physical_core::result_code::not_found);
    }

    // Package exists, segment missing.
    ASSERT_TRUE(seg.create_package(1).ok());
    {
        const auto r = seg.attach_segment(1, 1);
        EXPECT_TRUE(r.failed());
        EXPECT_EQ(r.code, ipc::physical_core::result_code::not_found);
    }

    // Segment exists, package missing.
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());
    {
        const auto r = seg.attach_segment(999, 1);
        EXPECT_TRUE(r.failed());
        EXPECT_EQ(r.code, ipc::physical_core::result_code::not_found);
    }
}

TEST(UT_SEG_007, AttachRejectsDuplicateMembership) {
    // UT-SEG-007
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ASSERT_TRUE(seg.create_package(1).ok());
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());

    ASSERT_TRUE(seg.attach_segment(1, 1).ok());
    const auto r2 = seg.attach_segment(1, 1);
    EXPECT_TRUE(r2.failed());
    EXPECT_EQ(r2.code, ipc::physical_core::result_code::duplicate_membership);

    auto* pkg = seg.find_package(1);
    ASSERT_NE(pkg, nullptr);
    EXPECT_EQ(pkg->membership_count(), 1U);

    auto* desc = seg.find_segment(1);
    ASSERT_NE(desc, nullptr);
    EXPECT_EQ(desc->attached, 1U);
}

TEST(UT_SEG_008, AttachRejectsAlreadyAttachedSegmentAsInvalidState) {
    // UT-SEG-008
    // Attach a segment to pkg1 then attempt attach to pkg2 => invalid_state, pkg2 unchanged.
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ASSERT_TRUE(seg.create_package(1).ok());
    ASSERT_TRUE(seg.create_package(2).ok());

    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());
    ASSERT_TRUE(seg.attach_segment(1, 1).ok());

    const auto r = seg.attach_segment(2, 1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::invalid_state);

    auto* pkg2 = seg.find_package(2);
    ASSERT_NE(pkg2, nullptr);
    EXPECT_TRUE(pkg2->empty());
    EXPECT_EQ(pkg2->membership_count(), 0U);
}

TEST(UT_SEG_009, DeletePackageBlockedWhenNonEmpty) {
    // UT-SEG-009
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ASSERT_TRUE(seg.create_package(1).ok());
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());
    ASSERT_TRUE(seg.attach_segment(1, 1).ok());

    const auto r = seg.delete_package(1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::blocked_by_children);

    // After detach, deletion should succeed.
    ASSERT_TRUE(seg.detach_segment(1, 1).ok());
    ASSERT_TRUE(seg.delete_package(1).ok());
}

TEST(UT_SEG_010, EmptyForDeletionGatingIsConsistent) {
    // UT-SEG-010
    ipc::physical_core::Segmentor seg{1, 0, 128};
    EXPECT_TRUE(seg.empty_for_deletion());

    ASSERT_TRUE(seg.create_package(1).ok());
    EXPECT_FALSE(seg.empty_for_deletion());
    ASSERT_TRUE(seg.delete_package(1).ok());
    EXPECT_TRUE(seg.empty_for_deletion());

    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());
    EXPECT_FALSE(seg.empty_for_deletion());
    ASSERT_TRUE(seg.free_segment(1).ok());
    EXPECT_TRUE(seg.empty_for_deletion());
}

TEST(UT_PKG_001, DuplicateMembershipRejected) {
    // UT-PKG-001
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.create_package(1).ok());
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());

    ASSERT_TRUE(seg.attach_segment(1, 1).ok());
    const auto r = seg.attach_segment(1, 1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::duplicate_membership);
}

TEST(UT_PKG_002, DetachAbsentMembershipNotFound) {
    // UT-PKG-002
    ipc::physical_core::Segmentor seg{1, 0, 128};
    ipc::physical_core::memory_offset off = 0;
    ASSERT_TRUE(seg.create_package(1).ok());
    ASSERT_TRUE(seg.allocate_segment(1, 8, off).ok());

    const auto r = seg.detach_segment(1, 1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::not_found);
}

TEST(UT_PKG_003, EmptyTrueIffMembershipCountIsZero) {
    // UT-PKG-003
    ipc::physical_core::SegmentsPackage pkg{1};
    EXPECT_TRUE(pkg.empty());
    EXPECT_EQ(pkg.membership_count(), 0U);

    ASSERT_TRUE(pkg.attach(10).ok());
    EXPECT_FALSE(pkg.empty());
    EXPECT_EQ(pkg.membership_count(), 1U);

    ASSERT_TRUE(pkg.detach(10).ok());
    EXPECT_TRUE(pkg.empty());
    EXPECT_EQ(pkg.membership_count(), 0U);
}
