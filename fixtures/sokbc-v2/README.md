# SOKBC v2 shared byte fixtures

This directory contains byte-exact inputs for the experimental SOKBC v2 decoder.

- `valid-minimal.hex` is the canonical 145-byte vector from `runtime/native/tests/test_bytecode_golden.c`.
- Each invalid `*.hex` file is a complete byte sequence (or intentionally truncated sequence), not a text SOKBC program.
- `manifest.json` records byte lengths and the expected result from the current native C11 decoder.

## Consumption rules

1. Decode lowercase hexadecimal pairs into bytes.
2. Do not include whitespace or a trailing NUL in the decoded byte sequence.
3. Compare the decoder result against the manifest.
4. Keep wire-format failures (`INVALID_FORMAT`, `UNSUPPORTED_VERSION`, `TRUNCATED`, `TRAILING_DATA`) distinct from program-validation failures (`INVALID_PROGRAM`).
5. Do not treat this fixture corpus as proof that a SOK codec exists or that the native runtime is self-hosted.

The expected result codes are a snapshot of the current C11 oracle. If the v2 implementation changes, update the format specification and fixtures deliberately; do not silently rewrite expected outcomes.

## Current coverage boundary

The initial corpus covers valid encoding, bad magic, unsupported version, unknown constant tag, invalid number-kind flag, truncated header/string/instruction/source-map data, invalid source-map column, invalid constant operand, unknown opcode, and trailing bytes.

Boolean payload, prototype truncation/validation, operand-b, resource-limit, and allocation-failure cases remain follow-up coverage. The native C test suite still contains additional semantic validator cases not yet serialized as independent byte fixtures.
