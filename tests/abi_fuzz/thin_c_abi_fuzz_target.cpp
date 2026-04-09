#include <cstdint>
#include <cstddef>
#include <vector>

#include "thin_c_abi/thin_c_abi.h"

namespace {

struct bytes_view final {
    const std::uint8_t* p{};
    std::size_t n{};
    std::size_t off{};
};

static bool take_u8(bytes_view& v, std::uint8_t& out) {
    if (v.off + 1 > v.n) return false;
    out = v.p[v.off++];
    return true;
}

static bool take_u32(bytes_view& v, std::uint32_t& out) {
    if (v.off + 4 > v.n) return false;
    out = 0;
    out |= static_cast<std::uint32_t>(v.p[v.off + 0]) << 0;
    out |= static_cast<std::uint32_t>(v.p[v.off + 1]) << 8;
    out |= static_cast<std::uint32_t>(v.p[v.off + 2]) << 16;
    out |= static_cast<std::uint32_t>(v.p[v.off + 3]) << 24;
    v.off += 4;
    return true;
}

static bool take_u64(bytes_view& v, std::uint64_t& out) {
    if (v.off + 8 > v.n) return false;
    out = 0;
    for (int i = 0; i < 8; ++i) {
        out |= (static_cast<std::uint64_t>(v.p[v.off + static_cast<std::size_t>(i)]) << (8 * i));
    }
    v.off += 8;
    return true;
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
    if (data == nullptr || size == 0) return 0;

    bytes_view v{data, size, 0};

    thin_c_abi_system_actor_handle h = nullptr;
    if (thin_c_abi_create_system_actor_handle(&h).code != THIN_C_ABI_RESULT_OK || h == nullptr) {
        return 0;
    }

    // Keep a small set of created ids (bounded).
    std::vector<thin_c_abi_mapper_id> mappers{};
    std::vector<thin_c_abi_segmentor_id> segors{};
    std::vector<thin_c_abi_package_id> pkgs{};
    std::vector<thin_c_abi_segment_id> segs{};
    mappers.reserve(8);
    segors.reserve(16);
    pkgs.reserve(16);
    segs.reserve(64);

    // Execute a bounded number of operations per input.
    for (int step = 0; step < 128; ++step) {
        std::uint8_t op = 0;
        if (!take_u8(v, op)) break;
        op = static_cast<std::uint8_t>(op % 16);

        // Some random-ish ids (may be invalid).
        std::uint32_t id32 = 0;
        (void)take_u32(v, id32);

        const auto pick_mapper = [&]() -> thin_c_abi_mapper_id {
            if (!mappers.empty() && ((id32 & 1U) == 0U)) return mappers[static_cast<std::size_t>(id32 % mappers.size())];
            return static_cast<thin_c_abi_mapper_id>(id32);
        };
        const auto pick_seg = [&]() -> thin_c_abi_segmentor_id {
            if (!segors.empty() && ((id32 & 2U) == 0U)) return segors[static_cast<std::size_t>((id32 >> 1) % segors.size())];
            return static_cast<thin_c_abi_segmentor_id>(id32);
        };
        const auto pick_pkg = [&]() -> thin_c_abi_package_id {
            if (!pkgs.empty() && ((id32 & 4U) == 0U)) return pkgs[static_cast<std::size_t>((id32 >> 2) % pkgs.size())];
            return static_cast<thin_c_abi_package_id>(id32);
        };
        const auto pick_segment = [&]() -> thin_c_abi_segment_id {
            if (!segs.empty() && ((id32 & 8U) == 0U)) return segs[static_cast<std::size_t>((id32 >> 3) % segs.size())];
            return static_cast<thin_c_abi_segment_id>(id32);
        };

        const auto mid = pick_mapper();
        const auto sid = pick_seg();
        const auto pid = pick_pkg();
        const auto seg = pick_segment();

        thin_c_abi_result r{};

        switch (op) {
            case 0: { // create+open mapper
                thin_c_abi_mapper_id out = 0;
                r = thin_c_abi_create_and_open_mapper(h, &out);
                if (r.code == THIN_C_ABI_RESULT_OK && out != 0 && mappers.size() < 8) mappers.push_back(out);
                break;
            }
            case 1: { // close mapper
                r = thin_c_abi_close_mapper(h, mid);
                break;
            }
            case 2: { // delete mapper
                r = thin_c_abi_delete_mapper(h, mid);
                break;
            }
            case 3: { // create segmentor
                std::uint64_t base = 0, cap = 0;
                (void)take_u64(v, base);
                (void)take_u64(v, cap);
                thin_c_abi_segmentor_id out = 0;
                r = thin_c_abi_create_segmentor(h, mid,
                    static_cast<thin_c_abi_offset_value>(base),
                    static_cast<thin_c_abi_size_value>(cap % (1024 * 1024)),
                    &out);
                if (r.code == THIN_C_ABI_RESULT_OK && out != 0 && segors.size() < 16) segors.push_back(out);
                break;
            }
            case 4: { // delete segmentor
                r = thin_c_abi_delete_segmentor(h, mid, sid);
                break;
            }
            case 5: { // create package
                thin_c_abi_package_id out = 0;
                r = thin_c_abi_create_package(h, mid, sid, &out);
                if (r.code == THIN_C_ABI_RESULT_OK && out != 0 && pkgs.size() < 16) pkgs.push_back(out);
                break;
            }
            case 6: { // delete package
                r = thin_c_abi_delete_package(h, mid, sid, pid);
                break;
            }
            case 7: { // allocate segment
                std::uint64_t sz = 0;
                (void)take_u64(v, sz);
                thin_c_abi_segment_id out = 0;
                r = thin_c_abi_allocate_segment(h, mid, sid, static_cast<thin_c_abi_size_value>(sz % 4096), &out);
                if (r.code == THIN_C_ABI_RESULT_OK && out != 0 && segs.size() < 64) segs.push_back(out);
                break;
            }
            case 8: { // free segment
                r = thin_c_abi_free_segment(h, mid, sid, seg);
                break;
            }
            case 9: { // attach segment
                r = thin_c_abi_attach_segment(h, mid, sid, pid, seg);
                break;
            }
            case 10: { // detach segment
                r = thin_c_abi_detach_segment(h, mid, sid, pid, seg);
                break;
            }
            case 11: { // query readiness
                thin_c_abi_access_readiness_view rv{};
                r = thin_c_abi_query_mapper_access_readiness(h, mid, &rv);
                break;
            }
            case 12: { // enum count
                std::uint64_t count = 0;
                r = thin_c_abi_enumerate_mappers_get_count(h, &count);
                break;
            }
            case 13: { // invalid enum check
                r = thin_c_abi_configure_mapper_backing_mode(h, mid, static_cast<thin_c_abi_backing_mode>(999));
                break;
            }
            default: { // composed lifecycle helper (may fail)
                thin_c_abi_segmentor_id osid = 0;
                thin_c_abi_package_id opid = 0;
                r = thin_c_abi_create_segmentor_and_package(h, mid, 0, 4096, &osid, &opid);
                if (r.code == THIN_C_ABI_RESULT_OK) {
                    if (segors.size() < 16) segors.push_back(osid);
                    if (pkgs.size() < 16) pkgs.push_back(opid);
                }
                break;
            }
        }

        (void)r; // fuzzer target should not enforce semantic correctness beyond "no crash".
    }

    (void)thin_c_abi_destroy_system_actor_handle(h);
    return 0;
}
