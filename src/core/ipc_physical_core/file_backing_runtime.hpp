#pragma once
#include "file_backing_policy.hpp"
#include "ids.hpp"
#include "result.hpp"
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#endif

namespace ipc::physical_core
{
    class file_backing_runtime final
    {
    public:
        using byte = unsigned char;

        [[nodiscard]] result open(const file_backing_policy& policy, memory_size capacity) noexcept
        {
            (void)close();
            loaded_metadata_.clear();
            metadata_generation_ = 0U;
            active_slot_ = 0U;

            if (capacity == 0U)
            {
                return result::make(result_code::invalid_argument);
            }

            if (policy.mode == backing_mode::none || policy.mode == backing_mode::memory_only)
            {
                buffer_.assign(static_cast<std::size_t>(capacity), byte{0});
                ready_ = true;
                file_backed_ = false;
                require_persistence_ = (policy.require_persistence != 0U);
                return result::success();
            }

            auto vr = validate_file_policy(policy);
            if (vr.failed())
            {
                return vr;
            }

            std::FILE* fp = nullptr;
#if defined(_WIN32)
            // Use Win32 CreateFile to allow write-through mode when persistence is required.
            const DWORD access = GENERIC_READ | GENERIC_WRITE;
            const DWORD share = FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE;
            const DWORD disposition = (policy.create_if_missing != 0U) ? OPEN_ALWAYS : OPEN_EXISTING;
            DWORD flags = FILE_ATTRIBUTE_NORMAL;
            if (policy.require_persistence != 0U)
            {
                // Best-effort: request write-through to reduce risk under sudden power loss.
                flags |= FILE_FLAG_WRITE_THROUGH;
            }

            HANDLE h = CreateFileA(policy.path, access, share, nullptr, disposition, flags, nullptr);
            if (h == INVALID_HANDLE_VALUE)
            {
                return result::make(result_code::io_failure);
            }

            const int fd = _open_osfhandle(reinterpret_cast<intptr_t>(h), _O_BINARY);
            if (fd < 0)
            {
                CloseHandle(h);
                return result::make(result_code::io_failure);
            }

            fp = _fdopen(fd, "r+b");
            if (fp == nullptr)
            {
                _close(fd); // closes the underlying handle too
                return result::make(result_code::io_failure);
            }

            // Avoid user-space buffering interfering with crash/flush semantics.
            (void)std::setvbuf(fp, nullptr, _IONBF, 0);
#else
            fp = std::fopen(policy.path, "r+b");
            if (fp == nullptr && policy.create_if_missing != 0U)
            {
                fp = std::fopen(policy.path, "w+b");
            }
            if (fp == nullptr)
            {
                return result::make(result_code::io_failure);
            }
#endif

            file_ = fp;
            owned_path_ = policy.path;
            file_backed_ = true;
            require_persistence_ = (policy.require_persistence != 0U);
            buffer_.assign(static_cast<std::size_t>(capacity), byte{0});

            if (std::fseek(file_, 0, SEEK_END) != 0) { (void)close(); return result::make(result_code::io_failure); }
            long file_size = std::ftell(file_);
            if (file_size < 0) { (void)close(); return result::make(result_code::io_failure); }
            if (std::fseek(file_, 0, SEEK_SET) != 0) { (void)close(); return result::make(result_code::io_failure); }

            std::size_t to_read = static_cast<std::size_t>(file_size) < buffer_.size()
                ? static_cast<std::size_t>(file_size)
                : buffer_.size();

            if (to_read > 0U)
            {
                auto read_count = std::fread(buffer_.data(), 1U, to_read, file_);
                if (read_count != to_read) { (void)close(); return result::make(result_code::io_failure); }
            }

            // Load metadata journal if present; otherwise fall back to legacy appended footer format.
            auto mr = try_load_metadata_journal_or_legacy(static_cast<std::uint64_t>(file_size), capacity);
            if (mr.failed()) { (void)close(); return mr; }

            // Ensure the journal storage exists for future crash-consistent commits (without breaking legacy load above).
            (void)ensure_journal_storage(capacity);

            ready_ = true;
            return result::success();
        }

        [[nodiscard]] result flush() noexcept
        {
            return flush_with_metadata(nullptr, 0U);
        }

        [[nodiscard]] result flush_with_metadata(const byte* meta, const std::size_t meta_size) noexcept
        {
            if (!ready_) { return result::make(result_code::invalid_state); }
            if (!file_backed_) { return result::success(); }
            if (file_ == nullptr) { return result::make(result_code::backing_unavailable); }

            // Policy:
            // - In best-effort mode, we keep a single (stdio) flush at the end for performance.
            // - In require_persistence mode, we add explicit barriers to reduce risk under crash/power loss:
            //   (1) push payload to OS + FlushFileBuffers
            //   (2) if journaling metadata, ensure commit footer is not "durable" unless its blob is durable too
            const bool enforce_persistence = require_persistence_;

            if (std::fseek(file_, 0, SEEK_SET) != 0)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            auto write_count = std::fwrite(buffer_.data(), 1U, buffer_.size(), file_);
            if (write_count != buffer_.size())
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            if (enforce_persistence)
            {
                // Ensure payload bytes are durably pushed before committing any new metadata generation.
                if (std::fflush(file_) != 0)
                {
                    return result::make(result_code::persistence_unavailable);
                }
                auto pr = persist_to_disk();
                if (pr.failed()) return pr;
            }

            if (meta != nullptr && meta_size > 0U)
            {
                auto wr = write_metadata_journal(meta, meta_size, static_cast<memory_size>(buffer_.size()));
                if (wr.failed()) { return wr; }
            }

            if (std::fflush(file_) != 0)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            if (require_persistence_)
            {
                auto pr = persist_to_disk();
                if (pr.failed()) return pr;
            }

            return result::success();
        }

        [[nodiscard]] result close() noexcept
        {
            result flush_result = result::success();

            if (ready_ && file_backed_ && file_ != nullptr)
            {
                flush_result = flush();
            }

            if (file_ != nullptr)
            {
                std::fclose(file_);
                file_ = nullptr;
            }

            owned_path_.clear();
            buffer_.clear();
            ready_ = false;
            file_backed_ = false;
            require_persistence_ = false;

            return flush_result;
        }

        [[nodiscard]] bool ready() const noexcept { return ready_; }
        [[nodiscard]] bool file_backed() const noexcept { return file_backed_; }
        [[nodiscard]] memory_size size() const noexcept { return static_cast<memory_size>(buffer_.size()); }
        [[nodiscard]] byte* data() noexcept { return buffer_.empty() ? nullptr : buffer_.data(); }
        [[nodiscard]] const byte* data() const noexcept { return buffer_.empty() ? nullptr : buffer_.data(); }

        [[nodiscard]] std::vector<byte> take_loaded_metadata() noexcept
        {
            auto tmp = std::move(loaded_metadata_);
            loaded_metadata_.clear();
            return tmp;
        }

    private:
        // Legacy footer format (append-only at end of file): used for backward compatibility only.
        static constexpr char k_legacy_meta_magic_[8] = {'S','H','M','M','E','T','A','1'};
        static constexpr std::uint32_t k_legacy_meta_version_ = 1U;
        static constexpr std::size_t k_legacy_footer_size_ = 8U + 4U + 4U + 4U + 8U; // magic + ver + size + hash + gen

        // Crash-consistent journal (double-buffered slots after payload).
        static constexpr char k_journal_magic_[8] = {'S','H','M','J','N','L','0','1'};
        static constexpr std::uint32_t k_journal_version_ = 1U;
        static constexpr std::size_t k_journal_footer_size_ = 8U + 4U + 4U + 4U + 8U; // magic + ver + size + hash + gen
        static constexpr std::size_t k_journal_meta_max_ = 256U * 1024U;
        static constexpr std::size_t k_journal_slot_size_ = k_journal_meta_max_ + k_journal_footer_size_;

        static std::uint32_t fnv1a_32(const byte* p, const std::size_t n) noexcept
        {
            std::uint32_t h = 2166136261u;
            for (std::size_t i = 0; i < n; ++i)
            {
                h ^= static_cast<std::uint32_t>(p[i]);
                h *= 16777619u;
            }
            return h;
        }

        [[nodiscard]] result ensure_journal_storage(const memory_size payload_size) noexcept
        {
            if (!file_backed_ || file_ == nullptr) return result::success();
            const std::uint64_t min_size = static_cast<std::uint64_t>(payload_size) + 2ULL * static_cast<std::uint64_t>(k_journal_slot_size_);

            if (std::fseek(file_, 0, SEEK_END) != 0) return result::make(result_code::io_failure);
            const long fs_l = std::ftell(file_);
            if (fs_l < 0) return result::make(result_code::io_failure);
            const std::uint64_t fs = static_cast<std::uint64_t>(fs_l);
            if (fs >= min_size) return result::success();

            // Extend file deterministically (write a single zero byte at min_size-1).
            if (std::fseek(file_, static_cast<long>(min_size - 1ULL), SEEK_SET) != 0)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }
            const byte z = 0;
            if (std::fwrite(&z, 1U, 1U, file_) != 1U)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }
            (void)std::fflush(file_);
            if (require_persistence_)
            {
                (void)persist_to_disk();
            }
            return result::success();
        }

        [[nodiscard]] result try_load_metadata_journal_or_legacy(const std::uint64_t file_size, const memory_size payload_size) noexcept
        {
            // Prefer journal if present.
            if (file_size >= static_cast<std::uint64_t>(payload_size) + 2ULL * static_cast<std::uint64_t>(k_journal_slot_size_))
            {
                auto jr = try_load_journal_slots(payload_size);
                if (jr.failed()) return jr;
                if (!loaded_metadata_.empty()) return result::success();
            }

            // Fallback: legacy appended footer at end-of-file.
            return try_load_legacy_appended_metadata(file_size, payload_size);
        }

        [[nodiscard]] result try_load_legacy_appended_metadata(const std::uint64_t file_size, const memory_size payload_size) noexcept
        {
            if (!file_backed_ || file_ == nullptr) { return result::success(); }

            if (file_size < static_cast<std::uint64_t>(payload_size) + k_legacy_footer_size_) { return result::success(); }

            const std::uint64_t footer_off = file_size - k_legacy_footer_size_;
            if (std::fseek(file_, static_cast<long>(footer_off), SEEK_SET) != 0) { return result::make(result_code::io_failure); }

            byte footer[k_legacy_footer_size_]{};
            if (std::fread(footer, 1U, k_legacy_footer_size_, file_) != k_legacy_footer_size_) { return result::make(result_code::io_failure); }

            if (std::memcmp(footer, k_legacy_meta_magic_, 8U) != 0) { return result::success(); }

            const auto read_u32 = [&](std::size_t off) -> std::uint32_t {
                std::uint32_t v{};
                std::memcpy(&v, footer + off, sizeof(v));
                return v;
            };
            const auto read_u64 = [&](std::size_t off) -> std::uint64_t {
                std::uint64_t v{};
                std::memcpy(&v, footer + off, sizeof(v));
                return v;
            };

            const std::uint32_t ver = read_u32(8U);
            const std::uint32_t meta_size = read_u32(12U);
            const std::uint32_t meta_hash = read_u32(16U);
            const std::uint64_t gen = read_u64(20U);

            if (ver != k_legacy_meta_version_) { return result::make(result_code::io_failure); }
            if (meta_size == 0U) { return result::success(); }
            if (meta_size > (1024U * 1024U)) { return result::make(result_code::io_failure); } // sanity cap

            const std::uint64_t meta_off = footer_off - meta_size;
            if (meta_off < static_cast<std::uint64_t>(payload_size)) { return result::make(result_code::io_failure); }

            loaded_metadata_.assign(meta_size, byte{0});
            if (std::fseek(file_, static_cast<long>(meta_off), SEEK_SET) != 0) { return result::make(result_code::io_failure); }
            if (std::fread(loaded_metadata_.data(), 1U, meta_size, file_) != meta_size) { return result::make(result_code::io_failure); }

            const auto h = fnv1a_32(loaded_metadata_.data(), loaded_metadata_.size());
            if (h != meta_hash) { return result::make(result_code::io_failure); }

            metadata_generation_ = gen;
            return result::success();
        }

        [[nodiscard]] result try_load_journal_slots(const memory_size payload_size) noexcept
        {
            if (!file_backed_ || file_ == nullptr) { return result::success(); }

            struct candidate final {
                std::uint32_t slot{0};
                std::uint64_t gen{0};
                std::uint32_t meta_size{0};
                std::uint32_t hash{0};
                bool valid{false};
            };

            auto read_footer = [&](std::uint32_t slot) -> candidate {
                candidate c{};
                c.slot = slot;
                const std::uint64_t slot_off = static_cast<std::uint64_t>(payload_size) + static_cast<std::uint64_t>(slot) * static_cast<std::uint64_t>(k_journal_slot_size_);
                const std::uint64_t footer_off = slot_off + static_cast<std::uint64_t>(k_journal_meta_max_);
                if (std::fseek(file_, static_cast<long>(footer_off), SEEK_SET) != 0) { return c; }

                byte footer[k_journal_footer_size_]{};
                if (std::fread(footer, 1U, k_journal_footer_size_, file_) != k_journal_footer_size_) { return c; }
                if (std::memcmp(footer, k_journal_magic_, 8U) != 0) { return c; }

                std::uint32_t ver = 0, msz = 0, h = 0;
                std::uint64_t gen = 0;
                std::memcpy(&ver, footer + 8U, 4U);
                std::memcpy(&msz, footer + 12U, 4U);
                std::memcpy(&h, footer + 16U, 4U);
                std::memcpy(&gen, footer + 20U, 8U);

                if (ver != k_journal_version_) { return c; }
                if (msz == 0U || msz > k_journal_meta_max_) { return c; }

                c.gen = gen;
                c.meta_size = msz;
                c.hash = h;
                c.valid = true;
                return c;
            };

            const auto a = read_footer(0U);
            const auto b = read_footer(1U);

            candidate best{};
            if (a.valid && (!b.valid || a.gen >= b.gen)) best = a;
            else if (b.valid) best = b;
            else return result::success();

            const std::uint64_t slot_off = static_cast<std::uint64_t>(payload_size) + static_cast<std::uint64_t>(best.slot) * static_cast<std::uint64_t>(k_journal_slot_size_);
            loaded_metadata_.assign(best.meta_size, byte{0});
            if (std::fseek(file_, static_cast<long>(slot_off), SEEK_SET) != 0) { return result::make(result_code::io_failure); }
            if (std::fread(loaded_metadata_.data(), 1U, best.meta_size, file_) != best.meta_size) { return result::make(result_code::io_failure); }

            const auto hh = fnv1a_32(loaded_metadata_.data(), loaded_metadata_.size());
            if (hh != best.hash) {
                loaded_metadata_.clear();
                return result::success(); // treat as "no valid journal" and let legacy fallback handle it if desired
            }

            metadata_generation_ = best.gen;
            active_slot_ = best.slot;
            return result::success();
        }

        [[nodiscard]] result write_metadata_journal(const byte* meta, const std::size_t meta_size, const memory_size payload_size) noexcept
        {
            if (meta == nullptr || meta_size == 0U) { return result::success(); }
            if (meta_size > k_journal_meta_max_) {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            auto sr = ensure_journal_storage(payload_size);
            if (sr.failed()) return sr;

            const std::uint32_t target_slot = (active_slot_ == 0U) ? 1U : 0U;
            const std::uint64_t next_gen = metadata_generation_ + 1ULL;

            const std::uint64_t slot_off = static_cast<std::uint64_t>(payload_size) + static_cast<std::uint64_t>(target_slot) * static_cast<std::uint64_t>(k_journal_slot_size_);
            const std::uint64_t footer_off = slot_off + static_cast<std::uint64_t>(k_journal_meta_max_);

            // 1) Write blob at slot start.
            if (std::fseek(file_, static_cast<long>(slot_off), SEEK_SET) != 0)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }
            if (std::fwrite(meta, 1U, meta_size, file_) != meta_size)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            // If we require persistence, make the blob durable *before* writing the commit footer.
            // This is the key crash-consistency rule: the footer must not become durable unless the blob is durable.
            if (require_persistence_)
            {
                if (std::fflush(file_) != 0)
                {
                    return result::make(result_code::persistence_unavailable);
                }
                auto pr = persist_to_disk();
                if (pr.failed()) return pr;
            }

#ifdef SHM_DURABILITY_FAULT_INJECT
            if (const char* m = std::getenv("SHM_DURABILITY_INJECT")) {
                if (std::strcmp(m, "PAUSE_BEFORE_FOOTER") == 0) {
                    if (const char* marker = std::getenv("SHM_DURABILITY_MARKER_PATH")) {
                        std::FILE* fp = std::fopen(marker, "wb");
                        if (fp != nullptr) { (void)std::fwrite("1", 1U, 1U, fp); std::fclose(fp); }
                    }
                    // Pause so parent can deterministically kill the process mid-commit.
                    // No flushing of footer has happened yet.
                    std::this_thread::sleep_for(std::chrono::seconds(5));
                }
                if (std::strcmp(m, "ABORT_BEFORE_FOOTER") == 0) {
                    if (const char* marker = std::getenv("SHM_DURABILITY_MARKER_PATH")) {
                        std::FILE* fp = std::fopen(marker, "wb");
                        if (fp != nullptr) { (void)std::fwrite("1", 1U, 1U, fp); std::fclose(fp); }
                    }
                    std::abort();
                }
            }
#endif

            // 2) Write footer at fixed location (commit marker).
            byte footer[k_journal_footer_size_]{};
            std::memcpy(footer, k_journal_magic_, 8U);
            const std::uint32_t ver = k_journal_version_;
            const std::uint32_t msz = static_cast<std::uint32_t>(meta_size);
            const std::uint32_t h = fnv1a_32(meta, meta_size);
            const std::uint64_t gen = next_gen;
            std::memcpy(footer + 8U, &ver, sizeof(ver));
            std::memcpy(footer + 12U, &msz, sizeof(msz));
            std::memcpy(footer + 16U, &h, sizeof(h));
            std::memcpy(footer + 20U, &gen, sizeof(gen));

            if (std::fseek(file_, static_cast<long>(footer_off), SEEK_SET) != 0)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }
            if (std::fwrite(footer, 1U, k_journal_footer_size_, file_) != k_journal_footer_size_)
            {
                return require_persistence_ ? result::make(result_code::persistence_unavailable)
                                            : result::make(result_code::io_failure);
            }

            if (require_persistence_)
            {
                if (std::fflush(file_) != 0)
                {
                    return result::make(result_code::persistence_unavailable);
                }
                auto pr = persist_to_disk();
                if (pr.failed()) return pr;
            }

            // Commit succeeded (as far as stdio can guarantee); update in-memory tracker.
            metadata_generation_ = next_gen;
            active_slot_ = target_slot;
            return result::success();
        }

        [[nodiscard]] result persist_to_disk() noexcept
        {
#ifdef SHM_DURABILITY_FAULT_INJECT
            if (const char* m = std::getenv("SHM_DURABILITY_INJECT")) {
                if (std::strcmp(m, "FAIL_PERSIST") == 0) {
                    return result::make(result_code::persistence_unavailable);
                }
            }
#endif

#if defined(_WIN32)
            if (file_ == nullptr) return result::make(result_code::backing_unavailable);
            const int fd = _fileno(file_);
            if (fd < 0) return result::make(result_code::io_failure);
            const intptr_t os = _get_osfhandle(fd);
            if (os == -1) return result::make(result_code::io_failure);
            const HANDLE h = reinterpret_cast<HANDLE>(os);
            if (FlushFileBuffers(h) == 0)
            {
                return result::make(result_code::persistence_unavailable);
            }
            return result::success();
#else
            // Non-Windows: best-effort only in this repo version.
            return result::success();
#endif
        }

        std::FILE* file_{nullptr};
        std::string owned_path_{};
        std::vector<byte> buffer_{};
        std::vector<byte> loaded_metadata_{};
        std::uint64_t metadata_generation_{0};
        std::uint32_t active_slot_{0};
        bool ready_{false};
        bool file_backed_{false};
        bool require_persistence_{false};
    };
}
