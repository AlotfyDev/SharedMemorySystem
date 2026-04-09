# SharedMemorySystem Logging Contract

## Outbound-Only Logging Path
SharedMemorySystem logging is strictly outbound-only: log records are generated inside system internals (physical core/components) and propagate to the outside world through the in-process System Actor and the Thin C ABI logging callbacks. The outside owner/moderator receives log records as data (category/event_code/ids/value0..value3/message) and must not provide business logic back into the system through the logging channel.

## No Reentrancy Rule
Logging callbacks are non-reentrant with respect to SharedMemorySystem operations: a logging sink must not call back into any `thin_c_abi_*` API (directly or indirectly) while executing a callback. ABI entrypoints enforce this by rejecting any nested call made during a callback with `THIN_C_ABI_RESULT_REENTRANCY_VIOLATION`.

## Gates
- `CT-ABI-007` (Delivery): registered sinks receive records with preserved fields.
- `CT-ABI-008` (Failure Events): failure paths emit warning/error records with correct ids and codes.
