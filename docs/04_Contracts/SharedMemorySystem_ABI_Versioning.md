# Thin C ABI Versioning (Policy)

This project exposes a Thin C ABI intended for multi-language bindings (Python/C#/future).

## Principles
1. The ABI surface is defined by the exported C headers under:
   - `src/interop/thin_c_abi/include/`
2. ABI consumers depend on:
   - symbol names and calling convention
   - struct layouts and padding stability
   - enum numeric values (result codes, states)

## Version Source Of Truth
Version macros:
- `THIN_C_ABI_VERSION_MAJOR`
- `THIN_C_ABI_VERSION_MINOR`
- `THIN_C_ABI_VERSION_PATCH`
- `THIN_C_ABI_VERSION_STRING`

Declared in:
- `src/interop/thin_c_abi/include/thin_c_abi_version.h`

## Compatibility Rule (Current)
Non-breaking changes:
- Adding new optional APIs (new functions) can be considered non-breaking for existing callers,
  but it must be reflected in bindings parity gates (`CT-FFI-003`) and gated by CI.
- Adding new enum values is non-breaking if existing values remain stable.

Breaking changes:
- Renaming/removing exports.
- Changing struct layout or field meaning.
- Changing numeric values of existing enums.

## Frozen Header Export
The "published" header set is exported to:
- `artifacts/include/thin_c_abi/`

Export script:
- `tools/export_thin_c_abi_headers.ps1`

