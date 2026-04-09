#include <gtest/gtest.h>

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

#include "thin_c_abi/thin_c_abi.h"

// UT-ABI-001 needs access to the internal token struct definition.
#include "thin_c_abi_internal_bridge.hpp"

// Contract Coverage Tags (CT-ABI-*)
// - CT-ABI-001: Actor Token Semantics (IDs Only)            -> UT-ABI-001
// - CT-ABI-002: Null/Invalid Argument Validation            -> UT-ABI-002
// - CT-ABI-003: Unknown ID Semantics                        -> Covered in thin_c_abi_* wrappers (tag only here)
// - CT-ABI-004: Result-Code Mapping Completeness            -> Covered by Thin bridge mapping (tag only here)
// - CT-ABI-005: View Structure Stability                    -> UT-ABI-003
// - CT-ABI-006: Enumeration Buffer Contract                 -> Covered by thin_c_abi_enumeration.cpp (tag only here)
// - CT-ABI-007: Logging Callback Contract (Delivery)        -> UT-ABI-004
// - CT-ABI-008: Logging Callback Contract (Failure Events)  -> Covered in bridge emit_* paths (tag only here)
// - CT-ABI-009: Transport Thinness Rule                     -> UT-ABI-001 (ids-only token shape)

namespace {

static bool has_byte(const void* p, const std::size_t n, const unsigned char value) {
    const auto* b = static_cast<const unsigned char*>(p);
    for (std::size_t i = 0; i < n; ++i) {
        if (b[i] == value) return true;
    }
    return false;
}

struct log_state final {
    std::mutex mu{};
    std::vector<shm_log_record> records{};
};

static void THIN_C_ABI_CALL capture_info(const shm_log_record* record, void* user_data) {
    if (record == nullptr || user_data == nullptr) return;
    auto* st = static_cast<log_state*>(user_data);
    std::lock_guard<std::mutex> lock(st->mu);
    st->records.push_back(*record);
}

static void THIN_C_ABI_CALL capture_warning(const shm_log_record* record, void* user_data) {
    if (record == nullptr || user_data == nullptr) return;
    auto* st = static_cast<log_state*>(user_data);
    std::lock_guard<std::mutex> lock(st->mu);
    st->records.push_back(*record);
}

static std::atomic<std::uint32_t> g_reentrant_code{0};
static thin_c_abi_system_actor_handle g_reentrant_handle = nullptr;

static void THIN_C_ABI_CALL reentrant_info_sink(const shm_log_record*, void*) {
    // Intentionally violate the contract: call back into thin_c_abi_* while inside a logging callback.
    thin_c_abi_mapper_id mid = 0;
    const auto r = thin_c_abi_create_mapper(g_reentrant_handle, &mid);
    g_reentrant_code.store(r.code, std::memory_order_relaxed);
}

} // namespace

TEST(UT_ABI_001, ActorTokenSemantics_IdsOnly) {
    // UT-ABI-001
    // CT-ABI-001: Actor Token Semantics (IDs Only)
    // CT-ABI-009: Transport Thinness Rule (this test enforces the "ids only" shape constraint)
    static_assert(std::is_standard_layout_v<thin_c_abi_system_actor_handle_s>);
    static_assert(sizeof(thin_c_abi_system_actor_handle_s) == sizeof(thin_c_abi_actor_id),
                  "ABI token must carry ActorId only (no internal pointers/handles)");
    static_assert(offsetof(thin_c_abi_system_actor_handle_s, actor_id) == 0);
}

TEST(UT_ABI_002, NullInvalidArgumentValidation) {
    // UT-ABI-002
    // CT-ABI-002: Null/Invalid Argument Validation
    {
        const auto r = thin_c_abi_create_system_actor_handle(nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }

    thin_c_abi_system_actor_handle h = nullptr;
    {
        const auto r = thin_c_abi_create_system_actor_handle(&h);
        ASSERT_EQ(r.code, THIN_C_ABI_RESULT_OK);
        ASSERT_NE(h, nullptr);
    }

    {
        const auto r = thin_c_abi_get_system_actor_id(nullptr, nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }
    {
        const auto r = thin_c_abi_get_system_actor_id(h, nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }

    {
        thin_c_abi_mapper_id mid = 0;
        const auto r = thin_c_abi_create_mapper(nullptr, &mid);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }
    {
        const auto r = thin_c_abi_create_mapper(h, nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }

    {
        thin_c_abi_mapper_status_view v{};
        const auto r = thin_c_abi_query_mapper_state(nullptr, 1, &v);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }
    {
        const auto r = thin_c_abi_query_mapper_state(h, 1, nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }

    {
        const auto r = thin_c_abi_destroy_system_actor_handle(nullptr);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    }
    {
        const auto r = thin_c_abi_destroy_system_actor_handle(h);
        EXPECT_EQ(r.code, THIN_C_ABI_RESULT_OK);
    }
}

TEST(UT_ABI_003, ViewStructureStability_NoGarbageBytes) {
    // UT-ABI-003
    // CT-ABI-005: View Structure Stability
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);
    ASSERT_EQ(thin_c_abi_open_mapper(h, mid).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_segmentor_id sid = 0;
    ASSERT_EQ(thin_c_abi_create_segmentor(h, mid, 0, 256, &sid).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_package_id pid = 0;
    ASSERT_EQ(thin_c_abi_create_package(h, mid, sid, &pid).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_segment_id gid = 0;
    ASSERT_EQ(thin_c_abi_allocate_segment(h, mid, sid, 64, &gid).code, THIN_C_ABI_RESULT_OK);
    ASSERT_EQ(thin_c_abi_attach_segment(h, mid, sid, pid, gid).code, THIN_C_ABI_RESULT_OK);

    // Mapper view
    thin_c_abi_mapper_status_view mv{};
    std::memset(&mv, 0xCC, sizeof(mv));
    ASSERT_EQ(thin_c_abi_query_mapper_state(h, mid, &mv).code, THIN_C_ABI_RESULT_OK);
    EXPECT_FALSE(has_byte(&mv, sizeof(mv), 0xCC));
    EXPECT_EQ(mv.id, mid);
    EXPECT_EQ(mv.available, 1U);
    EXPECT_EQ(mv.state, THIN_C_ABI_MAPPER_STATE_OPENED);

    // Access readiness view
    thin_c_abi_access_readiness_view rv{};
    std::memset(&rv, 0xCC, sizeof(rv));
    ASSERT_EQ(thin_c_abi_query_mapper_access_readiness(h, mid, &rv).code, THIN_C_ABI_RESULT_OK);
    EXPECT_FALSE(has_byte(&rv, sizeof(rv), 0xCC));
    EXPECT_EQ(rv.mapper, mid);
    EXPECT_EQ(rv.mapper_available, 1U);
    EXPECT_EQ(rv.backing_ready, 1U);

    // Segment view
    thin_c_abi_segment_status_view sv{};
    std::memset(&sv, 0xCC, sizeof(sv));
    ASSERT_EQ(thin_c_abi_query_segment_by_id(h, mid, sid, gid, &sv).code, THIN_C_ABI_RESULT_OK);
    EXPECT_FALSE(has_byte(&sv, sizeof(sv), 0xCC));
    EXPECT_EQ(sv.id, gid);
    EXPECT_EQ(sv.size, 64U);
    EXPECT_EQ(sv.attached, 1U);
    EXPECT_EQ(sv.state, THIN_C_ABI_SEGMENT_STATE_ALLOCATED_ATTACHED);

    // Package view
    thin_c_abi_package_status_view pv{};
    std::memset(&pv, 0xCC, sizeof(pv));
    ASSERT_EQ(thin_c_abi_query_package(h, mid, sid, pid, &pv).code, THIN_C_ABI_RESULT_OK);
    EXPECT_FALSE(has_byte(&pv, sizeof(pv), 0xCC));
    EXPECT_EQ(pv.id, pid);
    EXPECT_EQ(pv.empty, 0U);
    EXPECT_EQ(pv.membership_count, 1U);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(UT_ABI_004, LoggingCallbackContract_Delivery) {
    // UT-ABI-004
    // CT-ABI-007: Logging Callback Contract (Delivery)
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    log_state st{};
    ASSERT_EQ(thin_c_abi_register_info_logger(h, &capture_info, &st).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);
    ASSERT_EQ(thin_c_abi_open_mapper(h, mid).code, THIN_C_ABI_RESULT_OK);

    {
        std::lock_guard<std::mutex> lock(st.mu);
        ASSERT_GE(st.records.size(), 2U);

        bool saw_created = false;
        bool saw_opened = false;
        for (const auto& r : st.records) {
            if (r.category == SHM_LOG_CATEGORY_ADMINISTRATIVE && r.event_code == SHM_LOG_EVENT_MAPPER_CREATED) {
                saw_created = true;
                EXPECT_EQ(r.mapper_id, mid);
            }
            if (r.category == SHM_LOG_CATEGORY_ADMINISTRATIVE && r.event_code == SHM_LOG_EVENT_MAPPER_OPENED) {
                saw_opened = true;
                EXPECT_EQ(r.mapper_id, mid);
            }
        }

        EXPECT_TRUE(saw_created);
        EXPECT_TRUE(saw_opened);
    }

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(CT_ABI_007, LoggingCallbacks_NoReentrancy_Rejected) {
    // CT-ABI-007 (Gate augmentation):
    // Enforce "logging is outbound-only + no reentrancy" at runtime by rejecting any nested thin_c_abi_* calls
    // made from within a logging callback.
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    g_reentrant_handle = h;
    g_reentrant_code.store(0, std::memory_order_relaxed);

    ASSERT_EQ(thin_c_abi_register_info_logger(h, &reentrant_info_sink, nullptr).code, THIN_C_ABI_RESULT_OK);

    // Trigger an info log event (mapper created).
    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);

    // The nested call from the callback must be rejected explicitly.
    EXPECT_EQ(g_reentrant_code.load(std::memory_order_relaxed), THIN_C_ABI_RESULT_REENTRANCY_VIOLATION);

    g_reentrant_handle = nullptr;
    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(CT_ABI_004, ResultMappingCompleteness_SpotChecks) {
    // CT-ABI-004 (Gate)
    // Goal: ensure numeric result-code mapping is stable and not drifting between layers.
    //
    // Primary guarantee: numeric alignment (actor_result_code <-> THIN_C_ABI_RESULT_*).
    using arc = ipc::system_actor::actor_result_code;
    static_assert(static_cast<std::uint32_t>(arc::ok) == THIN_C_ABI_RESULT_OK);
    static_assert(static_cast<std::uint32_t>(arc::not_found) == THIN_C_ABI_RESULT_NOT_FOUND);
    static_assert(static_cast<std::uint32_t>(arc::already_exists) == THIN_C_ABI_RESULT_ALREADY_EXISTS);
    static_assert(static_cast<std::uint32_t>(arc::invalid_argument) == THIN_C_ABI_RESULT_INVALID_ARGUMENT);
    static_assert(static_cast<std::uint32_t>(arc::invalid_state) == THIN_C_ABI_RESULT_INVALID_STATE);
    static_assert(static_cast<std::uint32_t>(arc::insufficient_space) == THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);
    static_assert(static_cast<std::uint32_t>(arc::blocked_by_children) == THIN_C_ABI_RESULT_BLOCKED_BY_CHILDREN);
    static_assert(static_cast<std::uint32_t>(arc::mapper_unavailable) == THIN_C_ABI_RESULT_MAPPER_UNAVAILABLE);
    static_assert(static_cast<std::uint32_t>(arc::backing_unavailable) == THIN_C_ABI_RESULT_BACKING_UNAVAILABLE);
    static_assert(static_cast<std::uint32_t>(arc::access_not_ready) == THIN_C_ABI_RESULT_ACCESS_NOT_READY);
    static_assert(static_cast<std::uint32_t>(arc::path_invalid) == THIN_C_ABI_RESULT_PATH_INVALID);
    static_assert(static_cast<std::uint32_t>(arc::io_failure) == THIN_C_ABI_RESULT_IO_FAILURE);
    static_assert(static_cast<std::uint32_t>(arc::persistence_unavailable) == THIN_C_ABI_RESULT_PERSISTENCE_UNAVAILABLE);
    static_assert(static_cast<std::uint32_t>(arc::duplicate_membership) == THIN_C_ABI_RESULT_DUPLICATE_MEMBERSHIP);
    static_assert(static_cast<std::uint32_t>(arc::attached_segment) == THIN_C_ABI_RESULT_ATTACHED_SEGMENT);
    static_assert(static_cast<std::uint32_t>(arc::not_implemented) == THIN_C_ABI_RESULT_NOT_IMPLEMENTED);

    // Spot-check via reachable Thin ABI paths (exercise some distinct result codes).
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    // not_found (open unknown mapper id)
    EXPECT_EQ(thin_c_abi_open_mapper(h, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);

    // already_exists (create mapper twice with same id via bridge id assignment is not possible from thin API,
    // so we validate already_exists via create_segmentor id collision through actor semantics is covered elsewhere.
    // Here we validate invalid_argument and insufficient_space, which are critical to boundary hardening.

    // invalid_argument (enum hardening)
    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);
    EXPECT_EQ(thin_c_abi_configure_mapper_backing_mode(h, mid, static_cast<thin_c_abi_backing_mode>(999)).code,
              THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    // insufficient_space
    ASSERT_EQ(thin_c_abi_open_mapper(h, mid).code, THIN_C_ABI_RESULT_OK);
    thin_c_abi_segmentor_id sid = 0;
    ASSERT_EQ(thin_c_abi_create_segmentor(h, mid, 0, 64, &sid).code, THIN_C_ABI_RESULT_OK);
    thin_c_abi_segment_id seg_id = 0;
    EXPECT_EQ(thin_c_abi_allocate_segment(h, mid, sid, 4096, &seg_id).code, THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(CT_ABI_006, EnumerationBufferContract_TwoPassAndTruncation) {
    // CT-ABI-006 (Gate)
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    thin_c_abi_mapper_id m1 = 0;
    thin_c_abi_mapper_id m2 = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &m1).code, THIN_C_ABI_RESULT_OK);
    ASSERT_EQ(thin_c_abi_create_mapper(h, &m2).code, THIN_C_ABI_RESULT_OK);

    // Two-pass contract: buffer=nullptr and in_out_count set to capacity (0 here) => returns OK and sets required size.
    uint64_t count = 0;
    ASSERT_EQ(thin_c_abi_enumerate_mappers(h, nullptr, &count).code, THIN_C_ABI_RESULT_OK);
    EXPECT_EQ(count, 2U);

    // Truncation: provide smaller capacity; function still returns OK and sets in_out_count to required size.
    thin_c_abi_mapper_id buf1[1] = {0};
    uint64_t cap1 = 1;
    ASSERT_EQ(thin_c_abi_enumerate_mappers(h, buf1, &cap1).code, THIN_C_ABI_RESULT_OK);
    EXPECT_EQ(cap1, 2U);
    EXPECT_TRUE(buf1[0] == m1 || buf1[0] == m2);

    // Invalid argument: in_out_count is required.
    EXPECT_EQ(thin_c_abi_enumerate_mappers(h, nullptr, nullptr).code, THIN_C_ABI_RESULT_INVALID_ARGUMENT);

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}

TEST(CT_ABI_008, LoggingFailureEvents_OpenFailedAndAllocationFailed) {
    // CT-ABI-008 (Gate)
    thin_c_abi_system_actor_handle h = nullptr;
    ASSERT_EQ(thin_c_abi_create_system_actor_handle(&h).code, THIN_C_ABI_RESULT_OK);
    ASSERT_NE(h, nullptr);

    log_state st{};
    ASSERT_EQ(thin_c_abi_register_warning_logger(h, &capture_warning, &st).code, THIN_C_ABI_RESULT_OK);

    // 1) Open failure event (mapper id not found).
    ASSERT_EQ(thin_c_abi_open_mapper(h, 999).code, THIN_C_ABI_RESULT_NOT_FOUND);

    // 2) Allocation failure (insufficient space).
    thin_c_abi_mapper_id mid = 0;
    ASSERT_EQ(thin_c_abi_create_mapper(h, &mid).code, THIN_C_ABI_RESULT_OK);
    ASSERT_EQ(thin_c_abi_open_mapper(h, mid).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_segmentor_id sid = 0;
    ASSERT_EQ(thin_c_abi_create_segmentor(h, mid, 0, 64, &sid).code, THIN_C_ABI_RESULT_OK);

    thin_c_abi_segment_id seg_id = 0;
    ASSERT_EQ(thin_c_abi_allocate_segment(h, mid, sid, 4096, &seg_id).code, THIN_C_ABI_RESULT_INSUFFICIENT_SPACE);

    // Verify warnings were emitted with correct event codes and ids.
    {
        std::lock_guard<std::mutex> lock(st.mu);
        bool saw_open_failed = false;
        bool saw_alloc_failed = false;
        for (const auto& r : st.records) {
            if (r.event_code == SHM_LOG_EVENT_MAPPER_OPEN_FAILED) {
                saw_open_failed = true;
                EXPECT_EQ(r.mapper_id, 999U);
            }
            if (r.event_code == SHM_LOG_EVENT_SEGMENT_ALLOCATION_FAILED_INSUFFICIENT_SPACE) {
                saw_alloc_failed = true;
                EXPECT_EQ(r.mapper_id, mid);
                EXPECT_EQ(r.segmentor_id, sid);
            }
        }
        EXPECT_TRUE(saw_open_failed);
        EXPECT_TRUE(saw_alloc_failed);
    }

    ASSERT_EQ(thin_c_abi_destroy_system_actor_handle(h).code, THIN_C_ABI_RESULT_OK);
}
