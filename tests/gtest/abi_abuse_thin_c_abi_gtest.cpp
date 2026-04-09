#include <gtest/gtest.h>

#include <cstdint>
#include "thin_c_abi/thin_c_abi.h"

TEST(ABI_ABUSE_001, NullAndInvalidArgumentCoverage) {
    // ABI_ABUSE-001
    // Basic negative validation: NULL out pointers + NULL handle.
    EXPECT_EQ(thin_c_abi_create_system_actor_handle(nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    // Null outs
    EXPECT_EQ(thin_c_abi_get_system_actor_id(h, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_create_mapper(h, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_create_segmentor(h, 1, 0, 64, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_create_package(h, 1, 1, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_allocate_segment(h, 1, 1, 64, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    // Null handle
    thin_c_abi_mapper_id mid = 0;
    EXPECT_EQ(thin_c_abi_create_mapper(nullptr, &mid).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_open_mapper(nullptr, 1).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_enumerate_mappers_get_count(nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(ABI_ABUSE_002, InvalidIdsMustNotCrashAndMustReturnDeterministicCodes) {
    // ABI_ABUSE-002
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    // Unknown ids across surfaces.
    EXPECT_EQ(thin_c_abi_open_mapper(h, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);
    EXPECT_EQ(thin_c_abi_close_mapper(h, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);
    EXPECT_EQ(thin_c_abi_delete_mapper(h, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);

    thin_c_abi_segmentor_id sid = 0;
    EXPECT_EQ(thin_c_abi_create_segmentor(h, 999, 0, 64, &sid).code, THIN_C_ABI_RESULT_NOT_FOUND);

    thin_c_abi_package_id pid = 0;
    EXPECT_EQ(thin_c_abi_create_package(h, 999, 1, &pid).code, THIN_C_ABI_RESULT_NOT_FOUND);
    EXPECT_EQ(thin_c_abi_create_package(h, 1, 999, &pid).code, THIN_C_ABI_RESULT_NOT_FOUND);

    thin_c_abi_segment_id seg = 0;
    EXPECT_EQ(thin_c_abi_allocate_segment(h, 999, 1, 8, &seg).code, THIN_C_ABI_RESULT_NOT_FOUND);
    EXPECT_EQ(thin_c_abi_allocate_segment(h, 1, 999, 8, &seg).code, THIN_C_ABI_RESULT_NOT_FOUND);

    EXPECT_EQ(thin_c_abi_attach_segment(h, 1, 1, 1, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);
    EXPECT_EQ(thin_c_abi_detach_segment(h, 1, 1, 1, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(ABI_ABUSE_003, InvalidEnumValuesMustBeRejected) {
    // ABI_ABUSE-003
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);

    // Hardening: unknown backing mode must be rejected.
    EXPECT_EQ(thin_c_abi_configure_mapper_backing_mode(h, mid, static_cast<thin_c_abi_backing_mode>(999)).code,
              THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    // Known values should be accepted.
    EXPECT_EQ(thin_c_abi_configure_mapper_backing_mode(h, mid, THIN_C_ABI_BACKING_MODE_NONE).code, THIN_C_ABI_RESULT_OK);
    EXPECT_EQ(thin_c_abi_configure_mapper_backing_mode(h, mid, THIN_C_ABI_BACKING_MODE_MEMORY_ONLY).code, THIN_C_ABI_RESULT_OK);
    EXPECT_EQ(thin_c_abi_configure_mapper_backing_mode(h, mid, THIN_C_ABI_BACKING_MODE_FILE_BACKED).code, THIN_C_ABI_RESULT_OK);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(ABI_ABUSE_004, EnumerationContracts_InvalidArgumentMustHold) {
    // ABI_ABUSE-004
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    // in_out_count is required.
    EXPECT_EQ(thin_c_abi_enumerate_mappers(h, nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_enumerate_segmentors(h, 1, nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_enumerate_packages(h, 1, 1, nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    EXPECT_EQ(thin_c_abi_enumerate_segments(h, 1, 1, nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}
