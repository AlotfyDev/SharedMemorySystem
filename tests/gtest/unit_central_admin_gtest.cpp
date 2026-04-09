#include <gtest/gtest.h>

#include <algorithm>

#include "central_admin.hpp"

TEST(UT_ADM_001, CreateMapperAlreadyExists) {
    // UT-ADM-001
    ipc::physical_core::CentralAdmin admin{};
    ASSERT_TRUE(admin.create_mapper(1).ok());
    const auto r = admin.create_mapper(1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::already_exists);
}

TEST(UT_ADM_002, DeleteUnknownMapperNotFound) {
    // UT-ADM-002
    ipc::physical_core::CentralAdmin admin{};
    const auto r = admin.delete_mapper(999);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::not_found);
}

TEST(UT_ADM_003, DeleteMapperBlockedByChildren) {
    // UT-ADM-003
    ipc::physical_core::CentralAdmin admin{};
    ASSERT_TRUE(admin.create_mapper(1).ok());

    auto* mapper = admin.find_mapper(1);
    ASSERT_NE(mapper, nullptr);

    // Child exists => mapper deletion_ready() is false.
    ASSERT_TRUE(mapper->create_segmentor(1, 0, 128).ok());

    auto r = admin.delete_mapper(1);
    EXPECT_TRUE(r.failed());
    EXPECT_EQ(r.code, ipc::physical_core::result_code::blocked_by_children);

    // Cleanup => mapper deletable.
    ASSERT_TRUE(mapper->delete_segmentor(1).ok());
    r = admin.delete_mapper(1);
    EXPECT_TRUE(r.ok());
}

TEST(UT_ADM_004, MapperIdsOnlyLive) {
    // UT-ADM-004
    ipc::physical_core::CentralAdmin admin{};
    ASSERT_TRUE(admin.create_mapper(1).ok());
    ASSERT_TRUE(admin.create_mapper(2).ok());

    auto ids = admin.mapper_ids();
    ASSERT_EQ(ids.size(), 2U);
    EXPECT_NE(std::find(ids.begin(), ids.end(), 1), ids.end());
    EXPECT_NE(std::find(ids.begin(), ids.end(), 2), ids.end());

    ASSERT_TRUE(admin.delete_mapper(1).ok());
    ids = admin.mapper_ids();
    ASSERT_EQ(ids.size(), 1U);
    EXPECT_EQ(ids[0], 2U);
}
