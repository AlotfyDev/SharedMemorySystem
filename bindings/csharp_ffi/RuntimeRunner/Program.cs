using System.Globalization;
using System.Reflection;
using System.Runtime.InteropServices;

using CSharpFfi.Handles;
using CSharpFfi.Native;
using CSharpFfi.Result;

static class Csv
{
    public static void EnsureDir(string path) => Directory.CreateDirectory(path);

    public static void WriteCertification(string csvPath, IEnumerable<Row> rows)
    {
        using var w = new StreamWriter(csvPath, false, System.Text.Encoding.ASCII);
        w.WriteLine("generated_utc,run_id,test_id,status,expected,actual,notes");
        foreach (var r in rows)
        {
            w.WriteLine($"{r.GeneratedUtc},{r.RunId},{r.TestId},{r.Status},{Escape(r.Expected)},{Escape(r.Actual)},{Escape(r.Notes)}");
        }
    }

    public static void WriteSummary(string csvPath, string generatedUtc, string runId, int total, int pass, int fail)
    {
        using var w = new StreamWriter(csvPath, false, System.Text.Encoding.ASCII);
        w.WriteLine("generated_utc,run_id,total,pass,fail,overall_status");
        var overall = fail == 0 ? "pass" : "fail";
        w.WriteLine($"{generatedUtc},{runId},{total},{pass},{fail},{overall}");
    }

    private static string Escape(string s)
    {
        if (s.IndexOfAny([',', '"', '\n', '\r']) < 0) return s;
        return "\"" + s.Replace("\"", "\"\"") + "\"";
    }
}

readonly record struct Row(
    string GeneratedUtc,
    string RunId,
    string TestId,
    string Status,
    string Expected,
    string Actual,
    string Notes
);

static class ThinAbiLoader
{
    public static void ConfigureResolver(string dllPath)
    {
        var full = Path.GetFullPath(dllPath);
        if (!File.Exists(full))
        {
            throw new FileNotFoundException("Thin ABI DLL not found.", full);
        }

        // Preload the DLL explicitly, then resolve DllImport("thin_c_abi") via this handle.
        var nativeHandle = NativeLibrary.Load(full);

        NativeLibrary.SetDllImportResolver(typeof(NativeMethods).Assembly, (name, _, _) =>
        {
            if (string.Equals(name, NativeMethods.LibraryName, StringComparison.OrdinalIgnoreCase))
            {
                return nativeHandle;
            }
            return IntPtr.Zero;
        });
    }
}

static class Runtime
{
    private static int _infoCount;
    private static readonly NativeMethods.NativeInfoLogSink InfoSink = (ref NativeLogRecordStruct _, IntPtr __) =>
    {
        Interlocked.Increment(ref _infoCount);
    };

    public static List<Row> Run(string runId)
    {
        var rows = new List<Row>();
        var nowUtc = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ssZ", CultureInfo.InvariantCulture);

        // CS-E2E-001: create handle ok
        var (createRes, actor) = SystemActorHandle.Create();
        rows.Add(new Row(nowUtc, runId, "CS-E2E-001", createRes.Ok ? "pass" : "fail", "OK", $"{(uint)createRes.Code}", "create handle ok"));
        if (!createRes.Ok || actor == null)
        {
            return rows;
        }

        using (actor)
        {
            // CS-E2E-002: actor id
            var getIdRes = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_get_system_actor_id(actor.RawHandle, out var actorId));
            var ok2 = getIdRes.Ok && actorId != 0;
            rows.Add(new Row(nowUtc, runId, "CS-E2E-002", ok2 ? "pass" : "fail", "OK + actor_id!=0", $"{(uint)getIdRes.Code} actor_id={actorId}", "get actor id"));
            if (!ok2) return rows;

            // CS-E2E-005 (logging delivery) needs to be registered before lifecycle.
            var regRes = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_register_info_logger(actor.RawHandle, InfoSink, IntPtr.Zero));
            if (!regRes.Ok)
            {
                rows.Add(new Row(nowUtc, runId, "CS-E2E-005", "fail", "OK", $"{(uint)regRes.Code}", "register info logger"));
                return rows;
            }

            // CS-E2E-003: full lifecycle (happy path)
            var lifecycleOk = true;
            var notes = new List<string>();

            var r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_create_and_open_mapper(actor.RawHandle, out var mapperId));
            lifecycleOk &= r.Ok;
            notes.Add($"create_open_mapper={r.Code} mapper={mapperId}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_create_segmentor_and_package(actor.RawHandle, mapperId, baseOffset: 0, capacity: 4096, out var segmentorId, out var packageId));
            lifecycleOk &= r.Ok;
            notes.Add($"create_seg_pkg={r.Code} seg={segmentorId} pkg={packageId}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_allocate_segment_and_attach(actor.RawHandle, mapperId, segmentorId, packageId, size: 128, out var segmentId));
            lifecycleOk &= r.Ok;
            notes.Add($"alloc_attach={r.Code} segId={segmentId}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_detach_segment_and_free(actor.RawHandle, mapperId, segmentorId, packageId, segmentId));
            lifecycleOk &= r.Ok;
            notes.Add($"detach_free={r.Code}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_package(actor.RawHandle, mapperId, segmentorId, packageId));
            lifecycleOk &= r.Ok;
            notes.Add($"delete_pkg={r.Code}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_segmentor(actor.RawHandle, mapperId, segmentorId));
            lifecycleOk &= r.Ok;
            notes.Add($"delete_seg={r.Code}");

            // Close/delete order.
            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_close_mapper(actor.RawHandle, mapperId));
            lifecycleOk &= r.Ok;
            notes.Add($"close_mapper={r.Code}");

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_mapper(actor.RawHandle, mapperId));
            lifecycleOk &= r.Ok;
            notes.Add($"delete_mapper={r.Code}");

            rows.Add(new Row(nowUtc, runId, "CS-E2E-003", lifecycleOk ? "pass" : "fail", "happy path ok", lifecycleOk ? "ok" : "fail", string.Join(";", notes)));

            // CS-E2E-004: detach absent membership => NOT_FOUND
            // Create new small happy-path context, then attempt invalid detach.
            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_create_and_open_mapper(actor.RawHandle, out var mapper2));
            if (!r.Ok)
            {
                rows.Add(new Row(nowUtc, runId, "CS-E2E-004", "fail", "OK (setup)", $"{(uint)r.Code}", "setup mapper2"));
                return rows;
            }

            r = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_create_segmentor_and_package(actor.RawHandle, mapper2, baseOffset: 0, capacity: 4096, out var seg2, out var pkg2));
            if (!r.Ok)
            {
                rows.Add(new Row(nowUtc, runId, "CS-E2E-004", "fail", "OK (setup)", $"{(uint)r.Code}", "setup seg2/pkg2"));
                return rows;
            }

            // segment id 999 is expected to be missing.
            var detRes = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_detach_segment(actor.RawHandle, mapper2, seg2, pkg2, 999));
            var ok4 = detRes.Code == ResultCode.NotFound;
            rows.Add(new Row(nowUtc, runId, "CS-E2E-004", ok4 ? "pass" : "fail", "NOT_FOUND", $"{(uint)detRes.Code}", "detach absent membership"));

            _ = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_package(actor.RawHandle, mapper2, seg2, pkg2));
            _ = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_segmentor(actor.RawHandle, mapper2, seg2));
            _ = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_close_mapper(actor.RawHandle, mapper2));
            _ = NativeAdapters.ToOperationResult(NativeMethods.thin_c_abi_delete_mapper(actor.RawHandle, mapper2));

            // Finalize CS-E2E-005: info logger delivery (best-effort: should have seen >= 1 record).
            var seen = Volatile.Read(ref _infoCount);
            var ok5 = seen >= 1;
            rows.Add(new Row(nowUtc, runId, "CS-E2E-005", ok5 ? "pass" : "fail", ">=1 record", $"seen={seen}", "info logger delivery"));
        }

        return rows;
    }
}

internal static class Program
{
    public static int Main(string[] args)
    {
        string dll = "artifacts/bin/thin_c_abi.dll";
        string outDir = "tests/ffi/certification_output";

        for (var i = 0; i < args.Length; i++)
        {
            if (args[i] == "--dll" && i + 1 < args.Length) { dll = args[++i]; continue; }
            if (args[i] == "--out" && i + 1 < args.Length) { outDir = args[++i]; continue; }
        }

        ThinAbiLoader.ConfigureResolver(dll);

        Csv.EnsureDir(outDir);
        var runId = DateTime.UtcNow.ToString("yyyyMMddTHHmmssZ", CultureInfo.InvariantCulture);
        var rows = Runtime.Run(runId);

        var nowUtc = DateTime.UtcNow.ToString("yyyy-MM-ddTHH:mm:ssZ", CultureInfo.InvariantCulture);
        var pass = rows.Count(r => r.Status == "pass");
        var fail = rows.Count - pass;

        var certPath = Path.Combine(outDir, "CSharp_Runtime_Certification.csv");
        var summaryPath = Path.Combine(outDir, "CSharp_Runtime_Summary.csv");

        Csv.WriteCertification(certPath, rows);
        Csv.WriteSummary(summaryPath, nowUtc, runId, rows.Count, pass, fail);

        // Aliases (package-style names used by the readiness checklist and CI manifests).
        Csv.WriteCertification(Path.Combine(outDir, "FFI_CSharp_E2E.csv"), rows);
        Csv.WriteSummary(Path.Combine(outDir, "FFI_CSharp_E2E_Summary.csv"), nowUtc, runId, rows.Count, pass, fail);

        return fail == 0 ? 0 : 2;
    }
}
