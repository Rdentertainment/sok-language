# SOK-owned VM-S3B2: Collections and Indexing Contract

Status: Implementation commit `9df512dde0475abb40399d95990240e5563232f6` passed 13/13 checks. Follow-up documentation commit `824d5a5afab85c66391c05bcd8658f321dc12331` also passed both exact-head workflows: SOK tests (13 jobs) and Native Runtime (1 job). The S3B2 implementation remains experimental; PR #314 remains Draft and unmerged pending final review and merge authorization. Base: VM-S3B1 merge commit `5e81debbab8f57c26afcfadf90a6aba960454de0`.

## Goal

Extend the SOK-written VM and source pipeline with a bounded, native-parity subset for list/dictionary construction and indexing. Execution must remain inside `runtime/vm.sok`; the native VM is a behavioral reference, never an execution fallback.

Pipeline remains:

`source -> parser -> semantic analyzer -> symbolic compiler -> verifier -> SOK VM capability gate -> SOK-written VM`

## Included scope

1. List construction (`BUILD_LIST`): pop N values and preserve source order. Implemented.
2. Dictionary construction (`BUILD_DICT`): pop key/value pairs and apply them in source order. Implemented.
3. Index reads (`GET_INDEX`): list, dictionary, and string. Implemented.
4. Index writes (`STORE_INDEX`): list and dictionary. Implemented.
5. Negative list/string indices, with normalization equivalent to `length + index`.
6. String indexing by Unicode codepoint, returning a one-character SOK string—not by byte offset.
7. Structured error behavior and operand-stack integrity for supported operations.

Iteration (`ITER_START`, `ITER_NEXT`), slicing, comprehensions, collection methods, and collection iteration protocols are explicitly excluded. Keep these for a separately designed S3C phase.

## Required semantics

### Lists
- Construction preserves left-to-right source order.
- Read and write accept integral numeric indices only.
- Negative indices normalize relative to list length.
- Native parity: invalid, non-integral, non-numeric, negative-out-of-range, or positive-out-of-range list index returns `INDEX_ERROR` (the native `normalize_index` path uses one error category).
- `STORE_INDEX` consumes target, index, and value operands and pushes no result, matching native dispatch order/effect.

### Dictionaries
- Construction consumes key/value pairs in source order.
- Supported keys are strings, booleans, and numbers only.
- String keys compare by exact string content.
- Boolean and numeric keys use native numeric equality (`true == 1`, `false == 0`).
- A later duplicate key overwrites the earlier value; native behavior retains the key's original insertion position.
- Unsupported key types during dictionary construction (`BUILD_DICT`) and indexed assignment (`STORE_INDEX`) produce `TYPE_ERROR`.
- Dictionary indexed reads (`GET_INDEX`) classify an invalid or absent key as `KEY_ERROR`, matching the current native CLI differential contract; this is intentionally operation-specific.
- `STORE_INDEX` inserts or replaces a key and pushes no result.

### Strings
- `GET_INDEX` accepts integral numeric indices only.
- Negative indices normalize relative to Unicode codepoint count.
- Return exactly one Unicode codepoint as a string.
- Out-of-range indices produce `INDEX_ERROR`; invalid index types produce `TYPE_ERROR`.
- Invalid UTF-8 handling must follow the runtime's established string invariant; do not silently index raw bytes or fabricate replacement behavior.

### Operand and allocation safety
- Validate operand availability before dispatch; the verifier must reject statically provable underflow before execution.
- Runtime failures terminate the current VM execution with a structured error; no later instruction may execute after a failed collection operation.
- Do not promise operand-stack rollback on allocation failure unless both SOK and native implementations demonstrably provide it. Avoid exposing a partially constructed collection as a successful result.
- Allocation failure must be surfaced as an out-of-memory/runtime allocation failure where the native VM distinguishes it; do not misreport it as an index/key error.
- Keep the S3B1 call-frame, closure, and control-flow behavior unchanged.

## Capability gate and verifier
- Admit only the four operations above once their implementation and fixtures are complete.
- Preserve verifier stack effects: GET_INDEX requires 2/net -1; STORE_INDEX requires 3/net -3; BUILD_LIST requires N/net (1-N); BUILD_DICT requires 2N/net (1-2N).
- Reject malformed counts, negative counts, invalid operands, stack underflow, and unsupported opcodes before dispatch where verifier guarantees apply.
- The source-pipeline capability gate must not claim generic collection or iteration support.
- Confirm the compiler's operand encoding and runtime value representation from the current source before implementation; do not assume a descriptor field layout.

## Acceptance fixtures

Positive:
- empty list and list with at least three distinct values, proving order;
- empty dictionary and dictionary with multiple entries, proving key/value pairing;
- duplicate dictionary key overwrites value;
- list read at first, last, and negative indices;
- list write at positive and negative indices, then read back;
- string indexing of ASCII and multi-byte characters (e.g. Sundanese/Indonesian text with accented or non-ASCII codepoints), including negative index;
- dictionary read/write for string, boolean, and numeric keys;
- boolean/numeric key equivalence (`true` and `1`; `false` and `0`).

Negative:
- list read/write out of range;
- list wrong-type/non-integral index (native `INDEX_ERROR`); string wrong-type/non-integral index (`TYPE_ERROR`);
- string index out of range;
- missing dictionary key;
- unsupported dictionary key type;
- BUILD_LIST/BUILD_DICT malformed count and stack underflow;
- malformed GET_INDEX/STORE_INDEX stack shape;
- unsupported iteration opcode rejected at vm_support stage before execution;
- failure paths prove execution stops at the failing instruction and no later instruction executes;
- `list_index_error_stops` places `tulis 777` after an out-of-range read;
- `list_store_bad_type`, `list_store_error_stops`, and `dictionary_store_bad_key` cover invalid STORE_INDEX inputs and stop-on-error behavior.

## Differential parity rules

- Compare observable results, mutation behavior, and runtime error categories against native execution for the overlapping supported subset. The automated source-level differential harness covers ten positive cases and fifteen negative/error cases.
- Do not compare internal representations or raw instruction indices across VM formats.
- SOK symbolic instruction indices and native bytecode byte offsets are different coordinate systems.
- If exact native parity is not achievable for an edge case, document the difference and keep that case outside the S3B2 admitted subset. Do not force parity by weakening either implementation.

## Audit findings and limits

- Exact-head GitHub Actions for implementation commit `9df512dde0475abb40399d95990240e5563232f6` passed 13/13: ten CPython/Ubuntu matrix jobs, two package-smoke jobs, and one C11 test job. The follow-up documentation-only head `824d5a5afab85c66391c05bcd8658f321dc12331` independently passed both workflows: 13 SOK/package jobs and one Native Runtime C11 job.
- The completed C11 job also passed strict C11 warnings, parser/statement/compiler differential tests, staged native install/CLI/uninstall, ASan/UBSan, and the SOK-owned VM suite.
- `test_vm_source_pipeline.sh` passed ten identical successful snippets through the native CLI and compared output line-for-line. It also passed fifteen identical error snippets through native CLI and compared the native diagnostic category (`index error`, `type error`, or `key error`) against the expected SOK `error_code`. The native CLI currently exposes these categories as stable diagnostic text, not a machine-readable enum; the harness therefore normalizes the text category rather than reading a native structured result.
- Dictionary duplicate-key value replacement is covered. Retention of the original insertion position is not directly observable in the current S3B2 fixture set because dictionary iteration is intentionally excluded; do not claim that property is experimentally verified for the SOK VM yet.
- The native C implementation has explicit allocation-failure return paths. The current SOK VM fixtures do not inject allocation failures or establish equivalent structured OOM behavior. OOM parity remains unverified and must not be claimed.
- String indexing covers a multi-byte accented character (`café[3]`), negative indexing, and supplementary-plane Unicode (`"A😀B"[1]`), including native-vs-SOK output comparison. Malformed UTF-8 behavior is not separately tested.

## Exit criteria

- All included operations are implemented in SOK code with no native opcode-dispatch fallback.
- Positive and negative fixtures pass on the exact PR head.
- The ten positive and fifteen negative source-level native-vs-SOK differential cases are automated. Error-category parity is covered at the CLI diagnostic boundary, with native text normalized to the same three categories as SOK's structured error codes. This does not prove parity for error offsets, exact messages, allocation failures, or every malformed input.
- Existing S3A/S3B1 behavior remains green; reuse existing CI coverage rather than duplicating tests without reason.
- Capability gate and docs describe only the actually implemented subset.
- CI passes on the exact PR head before merge.
- Unverified dictionary-order, OOM behavior, exact diagnostic offsets/messages, and malformed UTF-8 behavior remain explicitly outside the parity claim.

## Compatibility boundary

- Experimental VM milestone only.
- No change to Python reference interpreter stability or v0.1.0 scope.
- No change to SOK 1.0 compatibility matrix, frozen Gate B1 subset, or self-hosting acceptance criteria.
- No SOKBC v2 opcode numbering/serialization change is authorized by this contract.
