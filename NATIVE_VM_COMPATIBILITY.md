# Native VM Compatibility Inventory

**Status:** compatibility inventory for the implemented ISO C11 native VM; this document records the Python bytecode instruction semantics used as a reference, not the native `.sokbc` file format.
**Reference:** `src/sok/bytecode.py`; Python bytecode format version 1.
**Native serialized format:** version 2; see `runtime/native/BYTECODE_FORMAT.md`.
**Target:** ISO C11 native VM.

## Compatibility rule

The Python VM is the semantic reference. Its instruction tuples and Python object layouts are not a serialized ABI. Native code uses explicitly tagged constants and validated C structures; it must never interpret Python runtime memory. The native serialized `.sokbc` container is a separate version-2 format documented in `runtime/native/BYTECODE_FORMAT.md`. Unsupported instructions must be rejected, not skipped.

## Version 1 opcode inventory

Stack effects are relative to the operand stack; frame, scope, iterator and call-state changes are noted separately.

| Opcode | Operands | Stack effect | State / behavior |
|---|---|---:|---|
| HALT | — | 0 | Stop execution |
| CONST | literal | +1 | Push constant |
| LOAD | name | +1 | Resolve binding or builtin |
| DEFINE | name, mutable | -1 | Define in current scope |
| STORE | name | -1 | Assign nearest mutable binding |
| MAKE_FUNCTION | name, params, start, end | +1 | Capture lexical frame |
| PRINT | — | -1 | Output top value |
| POP | — | -1 | Discard top |
| ENTER_SCOPE | — | 0 | Push lexical scope |
| EXIT_SCOPE | — | 0 | Pop lexical scope |
| DUP | — | +1 | Duplicate top |
| TO_BOOL | — | 0 | Replace top with truthiness |
| NOT | — | 0 | Replace top with logical negation |
| NEG | — | 0 | Replace top with numeric negation |
| JUMP_IF_FALSE | absolute target | -1 | Pop condition; branch if false |
| JUMP_IF_TRUE | absolute target | -1 | Pop condition; branch if true |
| JUMP | absolute target | 0 | Unconditional branch |
| BINARY | operator | -1 | Pop two, push result |
| BUILD_LIST | count n | 1-n | Consume n values, push list |
| BUILD_DICT | pair count n | 1-2n | Consume 2n values, push dictionary |
| GET_INDEX | — | -1 | Pop target/index, push item |
| STORE_INDEX | — | -3 | Pop target/index/value; mutate |
| ITER_START | — | 0 | Pop iterable into iterator state |
| ITER_NEXT | name, end target | 0 | Push immutable loop scope or branch on exhaustion |
| CALL | argument count n | -n | Consume callee and n args; push return value |
| RETURN | — | -1 | Pop result and unwind current call frame |

All instructions require validation of operand types, stack depth, target ranges and counts. `CALL n` consumes n arguments plus callee, then eventually pushes one result. `ITER_NEXT` also changes iterator and lexical-scope state. `RETURN` is invalid at top level.

## Constants and operands

Version 1 currently embeds host-language values in tuples: null, booleans, numbers and strings; names and operators are strings; jump offsets/counts/function ranges are integers; parameter names are Python lists. The native representation defines tagged constant kinds, string encoding and lengths, integer widths, floating-point semantics, maximum counts and bounds. The native version-2 serialized container specifies little-endian integer fields and IEEE-754 binary64 numeric payloads; see `runtime/native/BYTECODE_FORMAT.md`.

The native VM stores numeric values as IEEE-754 binary64. Integers through `2^53` are exact; above that, adjacent integers may collapse to the same value (for example, native `9007199254740992 == 9007199254740993` is true). Arithmetic, comparisons and numeric dictionary keys inherit this limitation. This differs from the Python reference interpreter's arbitrary-precision integers; do not use the native runtime for exact large-integer or financial arithmetic.

## Function and closure semantics

Python `VMFunction` contains name, parameter names, instruction start/end offsets and captured `Frame`. `Frame.capture()` retains references to lexical scope dictionaries, preserving shared mutation. A call creates a child frame with the captured frame as parent. Native closures now retain an environment and opaque function ID; the native VM must define a validated prototype table and the meaning/range of that ID.

Call frames must preserve caller instruction position, operand-stack base, lexical environment and iterator depth. Return and error unwinding must release temporary frame/iterator state deterministically.

## Required native VM state

1. Bounded operand stack and checked stack pointer.
2. Call-frame stack: prototype/function ID, instruction pointer, return address, operand base and environment/closure.
3. Validated program and prototype table, parameter metadata and instruction ranges.
4. Global environment and explicit builtin registry.
5. Iterator state with cleanup on exhaustion, return and runtime error.
6. Structured error state with instruction offset and optional source location.
7. GC roots for operand values, frames, closures/environments, globals, constants, iterators and temporary allocations.

Every push/pop, index, branch target, argument count, prototype range and allocation-size calculation must be checked. The current GC is non-moving, but all managed values still require ownership validation and correct rooting.

## Source maps and errors

The Python compiler emits one source-map entry per instruction: null or (line, column, source line). Native code needs an equivalent explicit record. Errors should distinguish invalid version/format, opcode, operand, jump target, constant/prototype index, stack underflow, invalid call signature and runtime type/operation failures. Preserve the failing instruction offset and source location when available.

## Semantic compatibility matrix

Native behavior must be compared against both Python VM and reference interpreter for:
- arithmetic, comparison, booleans, truthiness, short-circuiting and numeric edge cases;
- lexical lookup, shadowing, immutable/mutable bindings and assignment;
- function arguments, recursion, closures and shared captured mutation;
- collection construction, indexing, mutation and builtin behavior;
- loop scope, iteration order and iterator cleanup;
- output order and error/source diagnostics.

Do not substitute C coercion for Python/SOK semantics. Specify operator and builtin type/error behavior explicitly.

## Implementation gates

1. **Schema + validator:** define C instruction, constant, prototype and source-map structures; validate every reference and control-flow target.
2. **VM state + primitives:** bounded operand stack, instruction pointer, HALT, CONST, POP, DUP and structured errors.
3. **Bindings + branches:** environments, LOAD/DEFINE/STORE, scopes and conditional/unconditional jumps.
4. **Functions + closures:** prototype dispatch, arguments, call frames, RETURN, recursion and captured environments.
5. **Collections + builtins:** native list/dictionary operations and explicit builtin dispatch. The native VM's `konci(dictionary)` and `nilai(dictionary)` now follow insertion order for supported string and numeric/boolean scalar keys; broader hashable-key compatibility remains a separate gap.
6. **Iteration:** iterator state and deterministic cleanup.
7. **Conformance + hardening:** differential tests, malformed-program tests, fuzzing and sanitizers.
8. **Executable path:** only after validated in-memory VM is stable.

## Non-goals for the first native VM

- Loading Python pickle or Python object memory.
- Declaring a stable on-disk bytecode ABI before schema/version validation.
- Replacing the Python reference interpreter before conformance.
- Automatic GC during partially completed allocations before temporary-root rules exist.
- Self-hosting or direct AI/robotics control as part of the initial VM milestone.
