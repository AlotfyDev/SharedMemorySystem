#include <gtest/gtest.h>

#include <cstdint>
#include <type_traits>
#include <utility>

#include "binding_context.hpp"
#include "system_actor.hpp"

namespace {

template <typename T, typename = void>
struct has_admin_create_mapper : std::false_type {};
template <typename T>
struct has_admin_create_mapper<T, std::void_t<decltype(std::declval<T&>().create_mapper(std::uint64_t{}))>> : std::true_type {};

template <typename T, typename = void>
struct has_mgr_create_segmentor : std::false_type {};
template <typename T>
struct has_mgr_create_segmentor<T, std::void_t<decltype(std::declval<T&>().create_segmentor(
    std::uint64_t{}, std::uint64_t{}, std::uint64_t{}, std::uint64_t{}))>> : std::true_type {};

template <typename T, typename = void>
struct has_query_mapper_status : std::false_type {};
template <typename T>
struct has_query_mapper_status<T, std::void_t<decltype(std::declval<T&>().query_mapper_status(
    std::uint64_t{}, std::declval<ipc::system_actor::mapper_status_view&>()))>> : std::true_type {};

template <typename T, typename = void>
struct has_admin_allocate_segment : std::false_type {};
template <typename T>
struct has_admin_allocate_segment<T, std::void_t<decltype(std::declval<T&>().allocate_segment(
    std::uint64_t{}, std::uint64_t{}, std::uint64_t{}, std::uint64_t{}, std::declval<std::uint64_t&>()))>> : std::true_type {};

} // namespace

TEST(IT_ACTOR_001, SurfaceSeparation) {
    // IT-ACTOR-001
    // CT-ACTOR-001: Consumer Surface Separation (contract tagging)
    using ipc::system_actor::administrative_interface;
    using ipc::system_actor::managerial_interface;
    using ipc::system_actor::query_interface;

    static_assert(has_admin_create_mapper<administrative_interface>::value, "admin must expose create_mapper");
    static_assert(!has_mgr_create_segmentor<administrative_interface>::value, "admin must not expose create_segmentor");
    static_assert(!has_query_mapper_status<administrative_interface>::value, "admin must not expose query");

    static_assert(has_mgr_create_segmentor<managerial_interface>::value, "managerial must expose create_segmentor");
    static_assert(!has_admin_create_mapper<managerial_interface>::value, "managerial must not expose create_mapper");

    static_assert(has_query_mapper_status<query_interface>::value, "query must expose mapper status queries");
    static_assert(!has_admin_create_mapper<query_interface>::value, "query must not expose create_mapper");
    static_assert(!has_mgr_create_segmentor<query_interface>::value, "query must not expose create_segmentor");

    // Bonus: the consuming/composed surface is not allowed to leak low-level primitives onto the admin surface.
    static_assert(!has_admin_allocate_segment<administrative_interface>::value, "admin must not expose allocation operations");
}

TEST(IT_ACTOR_002, ResultMapping) {
    // IT-ACTOR-002
    using ipc::physical_core::result;
    using ipc::physical_core::result_code;
    using ipc::system_actor::actor_result_code;

    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::binding_context ctx{root};

    const std::pair<result_code, actor_result_code> cases[] = {
        {result_code::ok, actor_result_code::ok},
        {result_code::not_found, actor_result_code::not_found},
        {result_code::already_exists, actor_result_code::already_exists},
        {result_code::invalid_argument, actor_result_code::invalid_argument},
        {result_code::invalid_state, actor_result_code::invalid_state},
        {result_code::insufficient_space, actor_result_code::insufficient_space},
        {result_code::blocked_by_children, actor_result_code::blocked_by_children},
        {result_code::mapper_unavailable, actor_result_code::mapper_unavailable},
        {result_code::backing_unavailable, actor_result_code::backing_unavailable},
        {result_code::access_not_ready, actor_result_code::access_not_ready},
        {result_code::path_invalid, actor_result_code::path_invalid},
        {result_code::io_failure, actor_result_code::io_failure},
        {result_code::persistence_unavailable, actor_result_code::persistence_unavailable},
        {result_code::duplicate_membership, actor_result_code::duplicate_membership},
        {result_code::attached_segment, actor_result_code::attached_segment},
        {result_code::not_implemented, actor_result_code::not_implemented},
    };

    for (const auto& [pc, expected] : cases) {
        const auto ar = ctx.translate(result::make(pc));
        EXPECT_EQ(ar.code, expected);
    }
}

TEST(IT_ACTOR_003, ComposedHappyPathDelegationEquivalence) {
    // IT-ACTOR-003
    // CT-ACTOR-002: Composed Interface Delegation (contract tagging)
    ipc::physical_core::CentralAdmin root{};
    ipc::system_actor::system_actor actor{root};

    // Path A: use composed helpers.
    constexpr std::uint64_t mid_a = 1;
    constexpr std::uint64_t sid_a = 1;
    constexpr std::uint64_t pid_a = 1;
    constexpr std::uint64_t gid_a = 1;

    ASSERT_TRUE(actor.composed().create_and_open_mapper(mid_a).ok());
    ASSERT_TRUE(actor.composed().create_segmentor_and_package(mid_a, sid_a, 0, 256, pid_a).ok());

    std::uint64_t off_a = 0;
    ASSERT_TRUE(actor.composed().allocate_segment_and_attach(mid_a, sid_a, pid_a, gid_a, 64, off_a).ok());
    EXPECT_EQ(off_a, 0U);

    ipc::system_actor::segment_status_view seg_a{};
    ASSERT_TRUE(actor.query().query_segment_by_id(mid_a, sid_a, gid_a, seg_a).ok());
    EXPECT_EQ(seg_a.attached, 1U);
    EXPECT_EQ(seg_a.size, 64U);

    ipc::system_actor::package_status_view pkg_a{};
    ASSERT_TRUE(actor.query().query_package(mid_a, sid_a, pid_a, pkg_a).ok());
    EXPECT_EQ(pkg_a.empty, 0U);
    EXPECT_EQ(pkg_a.membership_count, 1U);

    // Path B: same logical flow, but explicit admin+managerial calls.
    constexpr std::uint64_t mid_b = 2;
    constexpr std::uint64_t sid_b = 2;
    constexpr std::uint64_t pid_b = 2;
    constexpr std::uint64_t gid_b = 2;

    ASSERT_TRUE(actor.administrative().create_mapper(mid_b).ok());
    ASSERT_TRUE(actor.administrative().open_mapper(mid_b).ok());
    ASSERT_TRUE(actor.managerial().create_segmentor(mid_b, sid_b, 0, 256).ok());
    ASSERT_TRUE(actor.managerial().create_package(mid_b, sid_b, pid_b).ok());

    std::uint64_t off_b = 0;
    ASSERT_TRUE(actor.managerial().allocate_segment(mid_b, sid_b, gid_b, 64, off_b).ok());
    ASSERT_TRUE(actor.managerial().attach_segment(mid_b, sid_b, pid_b, gid_b).ok());

    ipc::system_actor::segment_status_view seg_b{};
    ASSERT_TRUE(actor.query().query_segment_by_id(mid_b, sid_b, gid_b, seg_b).ok());
    EXPECT_EQ(seg_b.attached, 1U);
    EXPECT_EQ(seg_b.size, 64U);

    ipc::system_actor::package_status_view pkg_b{};
    ASSERT_TRUE(actor.query().query_package(mid_b, sid_b, pid_b, pkg_b).ok());
    EXPECT_EQ(pkg_b.empty, 0U);
    EXPECT_EQ(pkg_b.membership_count, 1U);
}
