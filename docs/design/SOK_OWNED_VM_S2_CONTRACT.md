# SOK-Owned VM-S2: Scope and Execution Contract

Status: proposed implementation gate. VM-S1 is merged; this document does not claim VM-S2 is implemented.

## Goal

Extend the SOK-written descriptor interpreter from scalar/stack execution to lexical bindings, nested scopes, boolean conversion, unary operations, conditional control flow, and scalar binary operations. The native C11 VM remains the independent execution oracle.

## Supported instruction set

VM-S2 retains VM-S1 instructions:

- `HALT`, `CONST`, `POP`, `DUP`, `PRINT`

It adds:

- `LOAD`: resolve a string variable name from the nearest lexical scope.
- `DEFINE`: pop a value and create a binding in the current scope. Operand `b` is the mutability flag.
- `STORE`: pop a value and assign the nearest existing mutable binding.
- `ENTER_SCOPE`, `EXIT_SCOPE`: create and leave lexical child scopes. Exiting the root scope is an error.
- `TO_BOOL`, `NOT`, `NEG`: use the native VM's truthiness and numeric conversion rules.
- `JUMP`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`: absolute instruction-index control flow. Conditional jumps pop their condition.
- `BINARY`: arithmetic, equality, and ordered comparison for the explicitly tested scalar operand types.

No list/dictionary construction, indexing, iteration, function calls, imports, bytecode decoding, or generic host escape hatch is included.

## Semantic requirements

1. Names are resolved from innermost to outermost scope.
2. A definition may not shadow a binding already present in the same scope; an outer-scope name may be shadowed in a child scope.
3. Assignment updates the nearest binding and rejects immutable or missing names.
4. Scope exit restores the parent scope without mutating the parent binding table.
5. Truthiness matches the native VM: null is false; booleans retain their value; numeric zero is false; nonzero numbers and objects are true.
6. Unary negation accepts numbers and booleans; boolean false/true map to integer 0/-1 after negation.
7. Conditional branches pop their condition. Jump targets must be within the instruction sequence. Runtime execution must remain bounded by the instruction count/step limit selected by implementation.
8. Numeric arithmetic rejects division/modulo by zero and non-finite results. Division produces floating-point output. Modulo follows the native VM's non-negative-with-divisor-sign remainder rule.
9. Equality covers null, booleans, numbers, strings, and object identity. Ordered comparison is limited to numbers and strings.
10. The SOK implementation must not call native VM opcode execution. The native VM is used only as a test oracle.

## Validation and safety

- Validate descriptor version, required tables, record shape, operand types, constant references, and opcode-specific reserved operands before execution.
- Validate all branch targets before execution.
- Bound constants, instructions, stack depth, and execution steps. The implementation must not rely on a branch-free linear stack-depth calculation once control flow exists.
- Reject unsupported opcodes explicitly.
- Return deterministic error records with the failing instruction index; do not silently coerce unsupported values.

## Required differential tests

- Variable define/load/store, including nested shadowing and outer-scope assignment.
- Duplicate local definition, missing name, immutable assignment, and root-scope exit rejection.
- Truthiness for null, false/true, zero/nonzero numbers, and object values.
- `NOT`, `TO_BOOL`, and `NEG` on supported values and invalid types.
- Forward/backward jumps, both conditional jump polarities, invalid targets, and a loop bounded by the execution-step limit.
- Arithmetic `+`, `-`, `*`, `/`, `%`; equality `==` and `!=`; comparisons `<`, `<=`, `>`, `>=`.
- Error parity for divide-by-zero, modulo-by-zero, type errors, and stack underflow.
- Exact stdout parity against the native VM for every valid fixture.

## Merge gate

VM-S2 is not complete until its SOK-written interpreter passes the new differential fixtures, all existing VM-S1 fixtures, strict C11/native-runtime CI, and the SOK test workflow. Do not merge on a partial opcode subset while describing the full VM-S2 scope as complete.
