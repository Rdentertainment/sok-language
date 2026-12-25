# SOKBC v2 shared byte fixtures

This directory contains byte-exact inputs for the experimental SOKBC v2 decoder.

- `valid-minimal.hex` is the canonical 145-byte vector from `runtime/native/tests/test_bytecode_golden.c`.
- Each invalid `*.hex` file is a complete byte sequence (or intentionally truncated sequence), not a text SOKBC program.
- `manifest.json` records byte lengths and the expected result from the current native C11 decoder.

## Consumption rules

1. Decode lowercase hexadecimal pairs into bytes.
2. Do not include whitespace or a trailing NUL in the decoded byte sequence.
3. Compare the decoder result against the manifest.
4. Keep wire-format failures (`INVALID_FORMAT`, `UNSUPPORTED_VERSION`, `TRUNCATED`, `TRAILING_DATA`, `LIMIT_EXCEEDED`) distinct from program-validation failures (`INVALID_PROGRAM`).
5. Do not treat this fixture corpus as proof that a SOK codec exists or that the native runtime is self-hosted.

The expected result codes are a snapshot of the current C11 oracle. If the v2 implementation changes, update the format specification and fixtures deliberately; do not silently rewrite expected outcomes.

## Current coverage boundary

The native decoder fixture corpus covers valid minimal/prototype programs; bad magic; unsupported version; unknown constant tags; invalid boolean and number-kind payloads; truncated header, string, instruction, and source-map data; invalid source-map columns; invalid constant and instruction operands; unknown opcodes; trailing bytes; and invalid prototype names, parameters, and ranges.

The native unit tests additionally cover encode/decode round-trip, source-map validation, prototype overlap and related semantic validator cases, and oversized input rejection at the 64 MiB boundary.

Allocation-failure classification is handled through explicit error paths, but deterministic allocator-failure injection is not currently part of the test suite. The fixture corpus and native tests remain a bounded compatibility oracle, not proof of exhaustive decoder correctness or SOK-owned codec/runtime independence.
