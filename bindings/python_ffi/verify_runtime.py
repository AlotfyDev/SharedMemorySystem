from __future__ import annotations

import argparse
import csv
import os
from dataclasses import dataclass
from datetime import datetime, timezone
from pathlib import Path
from typing import Any

from . import library_loader
from . import system_actor_handle
from . import administrative
from . import managerial
from . import query
from . import extension_api
from .logging_callbacks import LoggingCallbackRegistry
from .result import ResultCode


@dataclass
class CaseResult:
    test_id: str
    status: str
    expected: str
    actual: str
    notes: str


def _utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def _write_csv(path: Path, rows: list[dict[str, Any]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        if not rows:
            f.write("")
            return
        w = csv.DictWriter(f, fieldnames=list(rows[0].keys()))
        w.writeheader()
        w.writerows(rows)


def _ok(code: ResultCode) -> bool:
    return int(code) == int(ResultCode.OK)


def run(dll_path: Path, out_dir: Path) -> int:
    generated_utc = _utc_now()
    run_id = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")

    results: list[CaseResult] = []

    # Ensure Windows can resolve adjacent dependencies (if any) using the DLL directory.
    os.add_dll_directory(str(dll_path.parent))

    lib = library_loader.load_library(str(dll_path))

    r_handle, handle = system_actor_handle.SystemActorHandle.create(lib)
    if not _ok(r_handle.code):
        results.append(CaseResult("PY-E2E-001", "fail", "OK", str(r_handle.code), "create handle failed"))
        _emit(out_dir, generated_utc, run_id, results)
        return 1
    assert handle is not None
    results.append(CaseResult("PY-E2E-001", "pass", "OK", str(r_handle.code), "create handle ok"))

    # Basic actor id (smoke).
    try:
        import ctypes

        out_actor_id = ctypes.c_uint64()
        raw = lib.thin_c_abi_get_system_actor_id(handle.raw_handle, ctypes.byref(out_actor_id))
        code = ResultCode(int(raw.code))
        status = "pass" if _ok(code) and int(out_actor_id.value) != 0 else "fail"
        results.append(CaseResult("PY-E2E-002", status, "OK + actor_id!=0", f"{code} actor_id={int(out_actor_id.value)}", "get actor id"))
        if status != "pass":
            raise RuntimeError("actor id retrieval failed")
    except Exception as e:
        results.append(CaseResult("PY-E2E-002", "fail", "OK + actor_id!=0", "exception", f"{e}"))

    # Happy path end-to-end (Thin ABI via Python).
    mid = sid = pid = seg_id = 0
    try:
        r_mid, mid = administrative.create_mapper(handle)
        _assert_ok(r_mid.code, "create_mapper")
        _assert_ok(administrative.open_mapper(handle, mid).code, "open_mapper")

        r_sid, sid = managerial.create_segmentor(handle, mid, 0, 256)
        _assert_ok(r_sid.code, "create_segmentor")

        r_pid, pid = managerial.create_package(handle, mid, sid)
        _assert_ok(r_pid.code, "create_package")

        r_seg, seg_id = managerial.allocate_segment(handle, mid, sid, 64)
        _assert_ok(r_seg.code, "allocate_segment")
        _assert_ok(managerial.attach_segment(handle, mid, sid, pid, seg_id).code, "attach_segment")

        r_pkg, pkg_view = query.query_package(handle, mid, sid, pid)
        _assert_ok(r_pkg.code, "query_package")
        assert pkg_view.membership_count == 1

        r_seg_view, seg_view = query.query_segment_by_id(handle, mid, sid, seg_id)
        _assert_ok(r_seg_view.code, "query_segment_by_id")
        assert seg_view.attached == 1

        _assert_ok(managerial.detach_segment(handle, mid, sid, pid, seg_id).code, "detach_segment")
        _assert_ok(managerial.free_segment(handle, mid, sid, seg_id).code, "free_segment")
        _assert_ok(managerial.delete_package(handle, mid, sid, pid).code, "delete_package")
        _assert_ok(managerial.delete_segmentor(handle, mid, sid).code, "delete_segmentor")
        _assert_ok(administrative.close_mapper(handle, mid).code, "close_mapper")
        _assert_ok(administrative.delete_mapper(handle, mid).code, "delete_mapper")

        results.append(CaseResult("PY-E2E-003", "pass", "happy path ok", "ok", "full lifecycle"))
    except Exception as e:
        results.append(CaseResult("PY-E2E-003", "fail", "happy path ok", "exception", f"{e} mid={mid} sid={sid} pid={pid} seg={seg_id}"))

    # Negative path: detach absent membership should be NOT_FOUND.
    try:
        r_mid, mid = administrative.create_mapper(handle)
        _assert_ok(r_mid.code, "create_mapper2")
        _assert_ok(administrative.open_mapper(handle, mid).code, "open_mapper2")
        r_sid, sid = managerial.create_segmentor(handle, mid, 0, 128)
        _assert_ok(r_sid.code, "create_segmentor2")
        r_pid, pid = managerial.create_package(handle, mid, sid)
        _assert_ok(r_pid.code, "create_package2")
        r_seg, seg_id = managerial.allocate_segment(handle, mid, sid, 8)
        _assert_ok(r_seg.code, "allocate_segment2")

        r_det = managerial.detach_segment(handle, mid, sid, pid, seg_id)
        status = "pass" if int(r_det.code) == int(ResultCode.NOT_FOUND) else "fail"
        results.append(CaseResult("PY-E2E-004", status, "NOT_FOUND", str(r_det.code), "detach absent membership"))

        # cleanup
        _ = managerial.free_segment(handle, mid, sid, seg_id)
        _ = managerial.delete_package(handle, mid, sid, pid)
        _ = managerial.delete_segmentor(handle, mid, sid)
        _ = administrative.close_mapper(handle, mid)
        _ = administrative.delete_mapper(handle, mid)
    except Exception as e:
        results.append(CaseResult("PY-E2E-004", "fail", "NOT_FOUND", "exception", f"{e}"))

    # Logging callback delivery (runtime) via Python registry.
    try:
        seen: list[Any] = []

        def sink(rec: Any) -> None:
            seen.append(rec)

        registry = LoggingCallbackRegistry()
        r_reg = extension_api.register_info_logger(handle, registry, sink)
        _assert_ok(r_reg.code, "register_info_logger")

        r_mid, mid = administrative.create_mapper(handle)
        _assert_ok(r_mid.code, "create_mapper_for_log")
        _assert_ok(administrative.open_mapper(handle, mid).code, "open_mapper_for_log")

        # Create seg/pkg/seg + attach to trigger a membership log record (if emitted by bridge).
        r_sid, sid = managerial.create_segmentor(handle, mid, 0, 256)
        _assert_ok(r_sid.code, "create_segmentor_for_log")
        r_pid, pid = managerial.create_package(handle, mid, sid)
        _assert_ok(r_pid.code, "create_package_for_log")
        r_seg, seg_id = managerial.allocate_segment(handle, mid, sid, 8)
        _assert_ok(r_seg.code, "allocate_segment_for_log")
        _assert_ok(managerial.attach_segment(handle, mid, sid, pid, seg_id).code, "attach_segment_for_log")

        status = "pass" if len(seen) > 0 else "fail"
        results.append(CaseResult("PY-E2E-005", status, ">=1 record", f"seen={len(seen)}", "info logger delivery"))

        # cleanup best-effort
        _ = managerial.detach_segment(handle, mid, sid, pid, seg_id)
        _ = managerial.free_segment(handle, mid, sid, seg_id)
        _ = managerial.delete_package(handle, mid, sid, pid)
        _ = managerial.delete_segmentor(handle, mid, sid)
        _ = administrative.close_mapper(handle, mid)
        _ = administrative.delete_mapper(handle, mid)
    except Exception as e:
        results.append(CaseResult("PY-E2E-005", "fail", ">=1 record", "exception", f"{e}"))

    # Close handle.
    _ = handle.close()

    _emit(out_dir, generated_utc, run_id, results)

    failed = any(r.status != "pass" for r in results)
    return 1 if failed else 0


def _assert_ok(code: ResultCode, op: str) -> None:
    if int(code) != int(ResultCode.OK):
        raise RuntimeError(f"{op} failed: {code}")


def _emit(out_dir: Path, generated_utc: str, run_id: str, results: list[CaseResult]) -> None:
    rows = [
        {
            "generated_utc": generated_utc,
            "run_id": run_id,
            "test_id": r.test_id,
            "status": r.status,
            "expected": r.expected,
            "actual": r.actual,
            "notes": r.notes,
        }
        for r in results
    ]

    # Canonical outputs (historical names).
    cert = out_dir / "Python_Runtime_Certification.csv"
    summ = out_dir / "Python_Runtime_Summary.csv"
    _write_csv(cert, rows)

    total = len(results)
    passed = sum(1 for r in results if r.status == "pass")
    failed = sum(1 for r in results if r.status == "fail")
    summary_rows = [
        {
            "generated_utc": generated_utc,
            "run_id": run_id,
            "total": total,
            "pass": passed,
            "fail": failed,
            "overall_status": "pass" if failed == 0 else "fail",
        }
    ]
    _write_csv(summ, summary_rows)

    # Aliases (package-style names used by the readiness checklist and CI manifests).
    _write_csv(out_dir / "FFI_Python_E2E.csv", rows)
    _write_csv(out_dir / "FFI_Python_E2E_Summary.csv", summary_rows)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--dll", required=True, help="Path to thin_c_abi.dll")
    ap.add_argument("--outdir", default="", help="Output directory for certification CSVs")
    args = ap.parse_args()

    dll = Path(args.dll).resolve()
    if not dll.exists():
        raise SystemExit(f"DLL not found: {dll}")

    if args.outdir:
        out_dir = Path(args.outdir).resolve()
    else:
        # Default: stable-root/tests/ffi/certification_output
        # (this file is under stable-root/bindings/python_ffi)
        stable_root = Path(__file__).resolve().parents[2]
        out_dir = stable_root / "tests" / "ffi" / "certification_output"

    return run(dll, out_dir)


if __name__ == "__main__":
    raise SystemExit(main())
