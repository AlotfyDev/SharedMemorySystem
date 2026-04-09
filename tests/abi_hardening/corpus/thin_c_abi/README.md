# Thin C ABI Fuzz Corpus

This directory holds seed inputs for `shm_fuzz_thin_c_abi` (libFuzzer).

Guidelines:
- Keep seeds small and diverse (different first-byte opcodes, different id patterns).
- Add minimized crashers here once discovered to prevent regressions.

Seed format (current fuzz target):
- byte0 = opcode (0..15)
- next bytes optionally contain little-endian ids/sizes; missing bytes are tolerated by the target.

Regression rule:
- When running `tests/abi_hardening/tools/run_fuzz_campaign.ps1`, any crash artifacts are minimized (timeboxed)
  and the minimized result is copied here as `regress_<timestamp>_<artifact>`.

Dictionary:
- `recommended.dict` is extracted from libFuzzer's "Recommended dictionary" output to speed up coverage growth.
