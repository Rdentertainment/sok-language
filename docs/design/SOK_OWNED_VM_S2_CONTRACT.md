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
7. Conditional branches pop their condition. Jump targets must be valid instruction indices in the descriptor. Runtime execution must be bounded by a fixed instruction-step budget.
8. Numeric arithmetic rejects division/modulo by zero and non-finite results. Division produces floating-point output. Modulo follows the native VM's non-negative-with-divisor-sign remainder rule.
9. Equality covers null, booleans, numbers, strings, and object identity. Ordered comparison is limited to numbers and strings.
10. The SOK implementation must not call native VM opcode execution. The native VM is used only as a test oracle.

## Resource limits

- Descriptor constants: at most 65,536.
- Descriptor instructions: at most 65,536.
- Runtime stack entries: at most 65,536.
- Runtime scope depth: at most 65,536.
- Runtime instruction steps: at most 1,048,576 per invocation. Count every dispatched instruction, including repeated instructions reached by backward branches; fail deterministically before dispatching a step beyond the budget.
- These limits are VM-S2 implementation limits, not a change to the stable Python v0.1.0 contract.

The native C11 VM currently exposes a stack limit but no equivalent instruction-step budget. Therefore, valid finite control-flow fixtures must be compared against the native oracle. The deliberately non-terminating/backward-loop fixture must test only the SOK-owned VM's deterministic step-limit failure; it must never be passed to the native oracle. This distinction prevents a test from hanging the CI job.

## Implementation progress (2026-12-25)

- VM-S1 is merged and remains unchanged.
- VM-S2A is implemented and passed SOK Tests plus Native Runtime CI: lexical bindings, nested scopes, stack checks, and differential outer-scope mutation.
- VM-S2B implemented absolute unconditional/conditional jumps, runtime truthiness, branch-target validation, and a 1,048,576-dispatch execution budget. SOK Tests and Native Runtime CI passed on commit `81169bc`.
- VM-S2C adds `TO_BOOL`, `NOT`, and `NEG` for scalar values, with differential fixtures for null, booleans, zero/nonzero numbers, strings, and invalid operand types. Exact-head CI passed on `513ee827`.
- VM-S2D currently implements scalar `+`, `-`, `*`, `/`, `%`, `==`, `!=`, numeric ordering, string concatenation, and string ordering in SOK source. Fixtures cover representative arithmetic, both-sign modulo examples, string ordering in both directions, modulo-by-zero rejection, underflow, and type errors. Exact-head SOK Tests and Native Runtime CI both passed on `fa397d9` (Native Runtime run `51764457353`; SOK Tests run `51764457342`). This is still a partial slice: mixed-sign modulo cases, all four string ordering operators, overflow/non-finite arithmetic-result rejection, divide-by-zero parity, object-identity equality, and exhaustive numeric edge cases have not all been verified. The SOK implementation currently lacks an explicit non-finite result guard required by Semantic requirement 8; this must be fixed before VM-S2 can pass its merge gate.
- Collections, functions, imports, and SOKBC decoding remain outside the implemented subset.
- This progress note does not change the stable Python v0.1.0 contract.

## Validation and safety

- Validate descriptor version, required tables, record shape, operand types, constant references, and opcode-specific reserved operands before execution.
- Validate every branch target before execution; do not permit an out-of-range target or a target equal to the instruction count.
- Do not use a single linear stack-depth simulation as proof of stack safety after control flow is introduced. Check underflow and overflow at each runtime stack operation.
- Validate scope underflow/exit-root behavior at runtime.
- Bound constants, instructions, stack depth, scope depth, and execution steps using the limits above.
- Reject unsupported opcodes explicitly.
- Return deterministic error records with the failing instruction index; do not silently coerce unsupported values.

## Required differential tests

- Variable define/load/store, including nested shadowing and outer-scope assignment.
- Duplicate local definition, missing name, immutable assignment, and root-scope exit rejection.
- Truthiness for null, false/true, zero/nonzero numbers, and object values.
- `NOT`, `TO_BOOL`, and `NEG` on supported values and invalid types.
- Forward/backward jumps, both conditional jump polarities, invalid targets, and finite loops.
- A non-terminating loop that proves the SOK-owned step budget; this is a SOK-only test and must not run in the native oracle.
- Arithmetic `+`, `-`, `*`, `/`, `%`; equality `==` and `!=`; comparisons `<`, `<=`, `>`, `>=`.
- Error parity for divide-by-zero, modulo-by-zero, type errors, and stack underflow.
- Exact stdout parity against the native VM for every valid finite fixture.

## Merge gate

VM-S2 is not complete until its SOK-written interpreter passes the new differential fixtures, all existing VM-S1 fixtures, strict C11/native-runtime CI, and the SOK test workflow. The SOK-only execution-budget test must also pass without invoking the native oracle. Do not merge on a partial opcode subset while describing the full VM-S2 scope as complete.
