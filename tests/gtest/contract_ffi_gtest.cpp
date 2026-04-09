#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

namespace {

static std::string read_text(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::in | std::ios::binary);
    if (!in.is_open()) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static std::vector<std::filesystem::path> list_files(const std::filesystem::path& root, const char* ext) {
    std::vector<std::filesystem::path> out{};
    if (!std::filesystem::exists(root)) return out;
    for (auto const& de : std::filesystem::recursive_directory_iterator(root)) {
        if (!de.is_regular_file()) continue;
        if (de.path().extension() == ext) out.push_back(de.path());
    }
    std::sort(out.begin(), out.end());
    return out;
}

static std::vector<std::string> extract_thin_c_abi_symbols(const std::string& text) {
    std::vector<std::string> out{};
    std::regex re(R"(\bthin_c_abi_[A-Za-z0-9_]+)");
    for (std::sregex_iterator it(text.begin(), text.end(), re), end; it != end; ++it) {
        out.push_back(it->str());
    }
    std::sort(out.begin(), out.end());
    out.erase(std::unique(out.begin(), out.end()), out.end());
    return out;
}

static bool contains(const std::string& text, const std::string& needle) {
    return text.find(needle) != std::string::npos;
}

} // namespace

TEST(CT_FFI_001, PythonFfi_IdOnlyDiscipline) {
    // CT-FFI-001
#ifndef SHM_STABLE_ROOT_DIR
    GTEST_SKIP() << "SHM_STABLE_ROOT_DIR not defined";
#else
    const auto root = std::filesystem::path(SHM_STABLE_ROOT_DIR);
    const auto pyRoot = root / "bindings" / "python_ffi";

    const auto handleText = read_text(pyRoot / "system_actor_handle.py");
    ASSERT_FALSE(handleText.empty());

    // Actor token is opaque (raw_handle) and represented as c_void_p only.
    EXPECT_TRUE(contains(handleText, "raw_handle: ctypes.c_void_p"));

    // No propagation of internal handles: reject pointer-to-void-handle patterns.
    const auto pyFiles = list_files(pyRoot, ".py");
    ASSERT_FALSE(pyFiles.empty());

    for (const auto& f : pyFiles) {
        const auto t = read_text(f);
        if (t.empty()) continue;

        // Disallow exporting/receiving handles as pointer arrays or pointer-to-void*.
        //
        // Allow-list:
        // - ctypes.POINTER(ctypes.c_void_p) is allowed ONLY for thin_c_abi_create_system_actor_handle(out_handle),
        //   because the ABI returns an opaque handle token via an out-pointer.
        // Everything else must be ids (uint64/uint32) and structs.
        {
            std::istringstream iss(t);
            std::string line;
            std::size_t lineNo = 0;
            while (std::getline(iss, line)) {
                ++lineNo;
                if (line.find("ctypes.POINTER(ctypes.c_void_p)") != std::string::npos) {
                    const bool allowed =
                        (line.find("thin_c_abi_create_system_actor_handle.argtypes") != std::string::npos);
                    EXPECT_TRUE(allowed) << f.string() << ":" << lineNo << " => " << line;
                }
                EXPECT_EQ(line.find("ctypes.c_void_p *"), std::string::npos) << f.string() << ":" << lineNo;
            }
        }
    }

    // library_loader must bind ids as c_uint64, not c_void_p.
    const auto loaderText = read_text(pyRoot / "library_loader.py");
    ASSERT_FALSE(loaderText.empty());

    // After the first handle argument, all id-like args in bindings must be uint64/uint32, not c_void_p.
    // (We allow c_void_p in destroy_system_actor_handle and callback user_data.)
    EXPECT_EQ(loaderText.find("argtypes = [ctypes.c_void_p, ctypes.c_void_p"), std::string::npos);
    EXPECT_TRUE(contains(loaderText, "ctypes.c_uint64"));
#endif
}

TEST(CT_FFI_002, CSharpFfi_IdOnlyDiscipline) {
    // CT-FFI-002
#ifndef SHM_STABLE_ROOT_DIR
    GTEST_SKIP() << "SHM_STABLE_ROOT_DIR not defined";
#else
    const auto root = std::filesystem::path(SHM_STABLE_ROOT_DIR);
    const auto csRoot = root / "bindings" / "csharp_ffi";

    const auto nativeMethods = read_text(csRoot / "Native" / "NativeMethods.cs");
    ASSERT_FALSE(nativeMethods.empty());

    // IntPtr is used only as the actor handle token.
    EXPECT_EQ(nativeMethods.find("IntPtr mapperId"), std::string::npos);
    EXPECT_EQ(nativeMethods.find("IntPtr segmentorId"), std::string::npos);
    EXPECT_EQ(nativeMethods.find("IntPtr packageId"), std::string::npos);
    EXPECT_EQ(nativeMethods.find("IntPtr segmentId"), std::string::npos);

    // IDs are carried as ulong in the P/Invoke surface.
    EXPECT_TRUE(contains(nativeMethods, "ulong mapperId"));
    EXPECT_TRUE(contains(nativeMethods, "ulong segmentorId"));
    EXPECT_TRUE(contains(nativeMethods, "ulong packageId"));
    EXPECT_TRUE(contains(nativeMethods, "ulong segmentId"));

    const auto handleText = read_text(csRoot / "SystemActorHandle.cs");
    ASSERT_FALSE(handleText.empty());
    EXPECT_TRUE(contains(handleText, "public IntPtr RawHandle"));
#endif
}

TEST(CT_FFI_003, PythonAndCSharpSurfaceParity) {
    // CT-FFI-003
#ifndef SHM_STABLE_ROOT_DIR
    GTEST_SKIP() << "SHM_STABLE_ROOT_DIR not defined";
#else
    const auto root = std::filesystem::path(SHM_STABLE_ROOT_DIR);
    const auto pyRoot = root / "bindings" / "python_ffi";
    const auto csRoot = root / "bindings" / "csharp_ffi";

    // Extract all referenced/declared thin_c_abi_* symbols in each binding set.
    std::string pyAll{};
    for (const auto& f : list_files(pyRoot, ".py")) {
        pyAll += read_text(f);
        pyAll.push_back('\n');
    }

    std::string csAll{};
    for (const auto& f : list_files(csRoot, ".cs")) {
        csAll += read_text(f);
        csAll.push_back('\n');
    }

    const auto pySyms = extract_thin_c_abi_symbols(pyAll);
    const auto csSyms = extract_thin_c_abi_symbols(csAll);

    ASSERT_FALSE(pySyms.empty());
    ASSERT_FALSE(csSyms.empty());

    // Strict parity: same symbol set across both wrappers.
    if (pySyms != csSyms) {
        std::vector<std::string> missingInCs{};
        std::vector<std::string> missingInPy{};

        std::set_difference(pySyms.begin(), pySyms.end(), csSyms.begin(), csSyms.end(), std::back_inserter(missingInCs));
        std::set_difference(csSyms.begin(), csSyms.end(), pySyms.begin(), pySyms.end(), std::back_inserter(missingInPy));

        std::ostringstream msg;
        msg << "FFI parity mismatch.\n";
        msg << "missing_in_csharp=" << missingInCs.size() << "\n";
        for (size_t i = 0; i < missingInCs.size() && i < 50; ++i) msg << "  " << missingInCs[i] << "\n";
        msg << "missing_in_python=" << missingInPy.size() << "\n";
        for (size_t i = 0; i < missingInPy.size() && i < 50; ++i) msg << "  " << missingInPy[i] << "\n";
        FAIL() << msg.str();
    }
#endif
}
