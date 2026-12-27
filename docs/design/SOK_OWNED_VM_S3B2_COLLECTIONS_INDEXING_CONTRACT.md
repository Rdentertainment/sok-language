# SOK-owned VM-S3B2: Collections and Indexing Contract

Status: Implementation and exact-head CI passed on PR #314 head `67941129de336699f93519e70e80827a1be138c7` (13/13). Additional STORE_INDEX negative fixtures are now added on a newer head and require a fresh exact-head CI run before acceptance. This remains experimental and unmerged. Base: VM-S3B1 merge commit `5e81debbab8f57c26afcfadf90a6aba960454de0`.

## Goal

Extend the SOK-written VM and source pipeline with a bounded, native-parity subset for list/dictionary construction and indexing. Execution must remain inside `runtime/vm.sok`; the native VM is a behavioral reference, never an execution fallback.

Pipeline remains:

`source -> parser -> semantic analyzer -> symbolic compiler -> verifier -> SOK VM capability gate -> SOK-written VM`

## Included scope

1. List construction (`BUILD_LIST`): pop N values and preserve source order. Initial implementation added.
2. Dictionary construction (`BUILD_DICT`): pop key/value pairs and preserve source insertion order. Initial implementation added.
3. Index reads (`GET_INDEX`): list, dictionary, and string. Initial implementation added.
4. Index writes (`STORE_INDEX`): list and dictionary. Initial implementation added.
5. Negative list/string indices, with normalization equivalent to `length + index`.
6. String indexing by UTF-8 Unicode codepoint, returning a one-character SOK string—not by byte offset.
7. Structured error behavior and operand-stack integrity for all supported operations.

Iteration (`ITER_START`, `ITER_NEXT`), slicing, comprehensions, collection methods, and collection iteration protocols are explicitly excluded. Keep these for a separately designed S3C phase.

## Required semantics

### Lists
- Construction preserves left-to-right source order.
- Read and write accept integral numeric indices only.
- Negative indices normalize relative to list length.
- Native parity: invalid, non-integral, non-numeric, negative-out-of-range, or positive-out-of-range list index returns `INDEX_ERROR` (the native `normalize_index` path uses one error category).
- STORE_INDEX consumes target, index, and value operands and pushes no result, matching native dispatch order/effect.

### Dictionaries
- Construction consumes key/value pairs in source order.
- Supported keys are strings, booleans, and numbers only.
- String keys compare by exact string content.
- Boolean and numeric keys use native numeric equality (`true == 1`, `false == 0`).
- A later duplicate key overwrites the earlier value without changing the key's original insertion position.
- Unsupported key types produce `TYPE_ERROR`.
- Missing-key reads produce `KEY_ERROR`.
- STORE_INDEX inserts or replaces a key and pushes no result.

### Strings
- GET_INDEX accepts integral numeric indices only.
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
- empty dictionary and dictionary with multiple entries, proving key/value pairing and order;
- duplicate dictionary key overwrites value while retaining original key position;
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
- failure paths prove execution stops at the failing instruction and no later instruction executes.
- `list_index_error_stops` now places a `tulis 777` after an out-of-range read; the expected structured `INDEX_ERROR` must remain the result, proving the later instruction is not executed.
- `list_store_bad_type` checks a non-numeric list write index; `list_store_error_stops` places a later `tulis 777` after an out-of-range write; `dictionary_store_bad_key` checks rejection of a collection key type outside the supported key set.

## Differential parity rules

- Compare observable results, structured error code/stage, and mutation behavior against native VM for the overlapping supported subset.
- Do not compare internal representations or raw instruction indices across VM formats.
- SOK symbolic instruction indices and native bytecode byte offsets are different coordinate systems.
- If exact native parity is not achievable for an edge case, document the difference and keep that case outside the S3B2 admitted subset. Do not force parity by weakening either implementation.

## Exit criteria

- All included operations are implemented in SOK code with no native opcode-dispatch fallback.
- Every positive and negative fixture above is present and passes.
- Native-vs-SOK differential tests cover the shared semantics, including Unicode codepoint indexing and dictionary key equivalence.
- Existing S3A/S3B1 behavior remains green; reuse existing CI coverage rather than duplicating tests without reason.
- Capability gate and docs describe only the actually implemented subset.
- CI passes on the exact PR head before merge.

## Compatibility boundary

- Experimental VM milestone only.
- No change to Python reference interpreter stability or v0.1.0 scope.
- No change to SOK 1.0 compatibility matrix, frozen Gate B1 subset, or self-hosting acceptance criteria.
- No SOKBC v2 opcode numbering/serialization change is authorized by this contract.
