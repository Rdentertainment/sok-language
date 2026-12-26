# SOK-Owned VM-S2: Scope and Execution Contract

Status: experimental VM-S2 implementation under review. VM-S1 is merged. The phase-aware error-taxonomy audit and current fixture review are documented; VM-S2 remains experimental and PR #310 stays draft pending owner review and an explicit decision on the documented architecture boundaries.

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
- An unrecognized string operator supplied to `BINARY` is a runtime type error (`TYPE_ERROR` in the SOK-owned result; `SOK_VM_TYPE_ERROR` in native execution), not a malformed operand record.

No list/dictionary construction, indexing, iteration, function calls, imports, bytecode decoding, or generic host escape hatch is included.

## Semantic requirements

1. Names are resolved from innermost to outermost scope.
2. A definition may not shadow a binding already present in the same scope; an outer-scope name may be shadowed in a child scope.
3. Assignment updates the nearest binding and rejects immutable or missing names.
4. Scope exit restores the parent scope without mutating the parent binding table.
5. Truthiness matches the native VM: null is false; booleans retain their value; numeric zero is false; nonzero numbers and objects are true.
6. Unary negation accepts numbers and booleans; boolean false/true map to integer 0/-1 after negation.
7. Conditional branches pop their condition. Jump targets must be valid instruction indices in the descriptor. Runtime execution must be bounded by a fixed instruction-step budget. HALT requires an empty operand stack under the native bytecode validator's control-flow contract.
8. Numeric division and modulo reject a zero divisor. Division produces floating-point output. Modulo follows the native VM's divisor-sign remainder rule. SOK uses bounded divisor-scale doubling/halving in `modulo_presisi`, avoiding quotient-rounding loss (`10000000000000000 % 3`) and handling subnormal divisors without an unbounded scaling loop. Finite-result preflight guards are implemented for `+`, `-`, `*`, and `/`; non-finite modulo operands are explicitly rejected, and infinite divisors follow native sign/error behavior in the covered cases. These behaviors have passed the current exact-head CI fixtures. The binary64 boundary matrix and targeted runtime error-category comparisons are recorded in the VM-S2 audit. Full one-to-one error parity is intentionally not claimed across distinct descriptor and serialized-bytecode validation phases.
### Built-in resolution boundary

The native VM exposes built-ins through `LOAD` fallback, while the SOK-owned VM-S2 currently resolves only lexical bindings. Native-only built-in names are outside this VM-S2 subset; missing-name differential fixtures must use names that are not native built-ins. This is an explicit scope boundary, not a parity claim.

9. Equality covers null, booleans, numbers, strings, and object identity. Ordered comparison supports numbers (including mixed boolean/number normalization) and strings. Numeric ordered comparison normalizes the relation to -1/0/1 before applying `<`, `<=`, `>`, or `>=`; this deliberately matches the native VM's current NaN behavior, where unordered comparisons normalize to equality (so `<`/`>` are false and `<=`/`>=` are true). The `binary_nan_order` fixture serializes the same descriptor and checks all four operators against the native VM.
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
- VM-S2D implements scalar `+`, `-`, `*`, `/`, `%`, `==`, `!=`, numeric ordering (including mixed boolean/number comparisons), string concatenation, string equality, and string ordering in SOK source. Differential fixtures cover same-string `==`, distinct-string `==`/`!=`, string ordering, mixed boolean/number ordering, mixed-sign and fractional modulo, large-value modulo (`10000000000000000 % 3`), and a generated minimum-subnormal divisor (`2^-1074`) multiplied by three. The modulo implementation uses bounded divisor-scale doubling/halving; it avoids both quotient precision loss and an infinite scaling factor for subnormal divisors.
- VM-S2D arithmetic now preflights finite bounds for `+`, `-`, and `*`, rejects non-finite inputs/results, and checks division/modulo for zero divisors. The maximum finite binary64 value is read through the approved byte-level binary64 primitive, not a fragile decimal exponent literal. Fixtures construct infinity, maximum-finite, and NaN bit patterns through that same primitive and check rejection for infinite modulo operands, NaN modulo, and addition overflow. Exact-head SOK Tests run `51789092890` and Native Runtime run `51789092881` both passed on commit `e28e7225d1410a4674f313d2e726f1ac15579147`; subsequent exact-head runs `51791646943` and `51791646803` also passed after the native-only object-identity oracle was added.
- Object equality is covered on the SOK side for same-reference and distinct list/dictionary values. To close the prior serializer limitation without adding object constants or changing SOKBC v2, a separate native-only oracle descriptor constructs lists and dictionaries with existing `BUILD_LIST`/`BUILD_DICT` opcodes, then checks same-reference equality and distinct-object inequality. The SOK serializer emits this descriptor; the native VM executes it. The exact-head harness fix is commit `9602c736962d42f2fc651516956468e2081cd0cb`. Native Runtime run `51791646803` and SOK Tests run `51791646943` both passed on that exact head. The native-only identity oracle therefore passes; it does not imply collection construction is implemented in the SOK-owned VM.
- Exact-head validation after adding the string equality differential cases passed: SOK Tests run `51818066724` (all 12 jobs, both package-smoke environments and Python 3.10–3.14) and Native Runtime run `51818066711` (strict C11, parser/statement/compiler differential checks, staged install/uninstall, ASan/UBSan) both succeeded on commit `760cf73fe8411ec1302c76cf680bdede5346aba7`.
- Exact-head validation after the binary64 boundary fixture correction passed on `1c81e8d5e2378adae5d9debc11c61ba63e9f63a2`: SOK Tests run `51821490599` passed all 12 jobs and Native Runtime run `51821490564` passed `c11-tests`. The correction only moved the maximum-finite fixture value declaration before its first use; no VM implementation or prior VM-S2A/S2B/S2C code was changed.
- The binary64 boundary matrix now covers signed-zero equality and ordering, minimum-subnormal ordering, maximum-finite multiplication by 0.5, exact cancellation of maximum-finite values, minimum-subnormal division by 2 (rounding to zero), and minimum-subnormal multiplication by 1. The fixture generates the exact bit patterns through the approved byte-level binary64 primitive. Exact-head CI passed on commit `1c81e8d5e2378adae5d9debc11c61ba63e9f63a2`: SOK Tests run `51821490599` (all 12 jobs, including package-smoke on Ubuntu 22.04/24.04 and Python 3.10–3.14) and Native Runtime run `51821490564` (strict C11/runtime tests).
- Collections, functions, imports, and SOKBC decoding remain outside the implemented subset.
- This progress note does not change the stable Python v0.1.0 contract.

## Validation and safety

- Validate descriptor version, required tables, record shape, operand types, constant references, and opcode-specific reserved operands before execution.
- Validate every branch target before execution; do not permit an out-of-range target or a target equal to the instruction count.
- Perform worklist-based static control-flow stack-depth analysis before execution. Every reachable instruction must receive one consistent stack depth; reject reachable underflow, mismatched join depths, invalid fallthrough, and HALT with a non-empty stack before dispatch. Retain runtime checks as defense in depth.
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
- Arithmetic `+`, `-`, `*`, `/`, `%`; equality `==` and `!=`; comparisons `<`, `<=`, `>`, `>=`, including mixed boolean/number operands and string operands.
- Error parity for divide-by-zero, modulo-by-zero, type errors, and stack underflow.
- Exact stdout parity against the native VM for every valid finite fixture.

## Merge gate

VM-S2's current implementation and documented fixture gates have passed on exact head `cf8ed59a10a9de5ea771b2c051276febd0f74891`: SOK Tests run `51942943000` (12/12 jobs) and Native Runtime run `51942942970` (`c11-tests`) both succeeded. The phase-aware audit distinguishes targeted runtime parity from the native validator's static control-flow checks; the SOK-owned descriptor VM does not claim identical validation phases or full one-to-one taxonomy parity. VM-S2 remains experimental. Do not merge on CI success alone: PR #310 stays Draft until the owner reviews and explicitly accepts the documented subset and boundaries.


## Exact-head validation and NaN ordered-comparison follow-up (2026-12-26)

- The NaN ordered-comparison audit found a real semantic mismatch: native VM comparison normalizes the result of `left < right ? -1 : left > right ? 1 : 0`, so NaN is treated as comparison result zero for all four ordered operators. The SOK-owned VM initially used direct comparisons, for which NaN `<=` and `>=` are false.
- SOK source now normalizes numeric comparison to -1/0/1 before evaluating the operator. This preserves native behavior, including the native VM's current NaN semantics rather than imposing IEEE unordered-comparison semantics.
- Added `binary_nan_order` as a valid SOK-owned descriptor fixture. It tests `<`, `<=`, `>`, and `>=` with a NaN value created from exact binary64 bytes; the descriptor is serialized and executed by the native VM for stdout parity.
- Fixture placement and NaN initialization order were corrected after CI exposed two test-fixture issues. These were fixture-order problems, not VM implementation failures.
- Exact-head commit `ebd3a090a0b1639c78f260b133fb824967e42c81`: Native Runtime run `51826722076` passed its complete `c11-tests` job, including strict C11, parser/statement/compiler differential checks, staged installation/uninstallation, and ASan/UBSan. SOK Tests run `51826722037` passed all 12 jobs, including package-smoke on Ubuntu 22.04/24.04 and Python 3.10–3.14.
- The phase-aware error-taxonomy audit is recorded in `docs/design/VM_S2_ERROR_TAXONOMY_AUDIT.md`. Current evidence includes 30 ordinary SOK rejection fixtures, a SOK-only `stack_growth_loop` static `STACK_MISMATCH` fixture, a SOK-only `scope_limit` runtime guard fixture, six equivalent native runtime-error family/offset pairs, and native validator fixtures for stack underflow, stack mismatch, invalid target, and invalid control flow. This is targeted evidence, not one-to-one parity for every native failure class.
- PR #310 remains draft and unmerged. Passing these exact-head workflows closes the NaN ordered-comparison differential fixture, not the full VM-S2 merge gate.


## HALT residual-stack validation correction (2026-12-26)

- The first follow-up incorrectly treated the native VM dispatcher's immediate HALT as the complete acceptance contract.
- Audit of `runtime/native/src/sok_bytecode.c` found that native bytecode validation rejects HALT unless the operand stack depth is zero (`SOK_BC_INVALID_CONTROL_FLOW`). Therefore a descriptor leaving a value on the stack cannot be serialized into valid native bytecode and cannot serve as a native differential fixture.
- Restored the SOK-owned VM's empty-stack check at HALT and removed the invalid residual-stack fixture from the native differential harness.
- This preserves the full native acceptance contract; it does not change VM-S2 scope or close the broader error-taxonomy audit.


## Unsupported BINARY operator correction and exact-head CI (2026-12-26)

- Unknown string operators in a well-formed `BINARY` descriptor now return SOK-owned `TYPE_ERROR`, matching the native runtime category `SOK_VM_TYPE_ERROR`.
- The SOK descriptor fixture asserts `binary_unknown_operator` fails at instruction 2. A native C test asserts the equivalent bytecode is validator-valid and fails at native instruction offset 2 with `SOK_VM_TYPE_ERROR`.
- Exact-head PR commit `7e022164cec838eba463d6d7d6ff25166e080e1d`: SOK Tests run `51853716584` passed all 12 jobs; Native Runtime run `51853716629` passed `c11-tests`. The native harness reported 30 negative rejection fixtures and 2 SOK-only resource-limit cases.
- This closes only the unsupported-operator category mismatch. It does not establish complete native-vs-SOK error taxonomy or validation-phase parity. Native-only built-ins remain outside this SOK-owned subset. Stack/scope capacity guards are covered by SOK-only bounded fixtures and are not native differential cases.
- VM-S2 remains experimental; PR #310 stays draft and unmerged until the remaining parity audit and owner review are complete.


## Byte-buffer and function truthiness follow-up (2026-12-26)

- The native VM treats every SOK_VALUE_OBJECT as truthy. The SOK-owned VM previously covered strings, lists, and dictionaries but omitted byte buffers and function values in both unary truthiness operations and conditional jumps.
- Both SOK truthiness paths now include byte and fungsi, matching the native object rule.
- The SOK-only object_truthiness fixture verifies TO_BOOL, NOT, JUMP_IF_FALSE, and JUMP_IF_TRUE for byte-buffer and function values. It is not a native differential fixture because SOKBC v2 cannot represent these object constants.
- Exact-head commit 08dae7585b6edca0254f3448e6f841b13bf09495: SOK Tests run 51879449362 passed all 12 jobs; Native Runtime run 51879449359 passed the complete c11-tests job, including strict C11, parser/statement/compiler differential checks, staged install/uninstall, and ASan/UBSan.
- This closes the identified byte/function truthiness omission only. It does not establish complete native-vs-SOK error-taxonomy parity or make VM-S2 stable; VM-S2 remains experimental and PR #310 remains draft pending review of the documented phase and scope boundaries.


## Current exact-head gate disposition (2026-12-26)

- PR #310 head `cf8ed59a10a9de5ea771b2c051276febd0f74891` passed SOK Tests run `51942943000` (all 12 jobs: Ubuntu 22.04/24.04 package smoke and Python 3.10–3.14) and Native Runtime run `51942942970` (`c11-tests`). Both runs completed successfully on this same commit.
- The validator review confirmed existing native C fixtures for `SOK_BC_STACK_UNDERFLOW`, `SOK_BC_STACK_MISMATCH`, `SOK_BC_INVALID_TARGET`, and `SOK_BC_INVALID_CONTROL_FLOW` in `runtime/native/tests/test_bytecode.c`. No duplicate validator fixtures were added.
- The SOK-owned descriptor validator checks its own format and instruction-level constraints but does not perform native-equivalent static stack-depth dataflow across control-flow joins. This is an explicit current subset boundary, not an untested native validator enum.
- Keep PR #310 Draft and unmerged pending explicit owner review. This experimental VM work does not change the stable Python v0.1.0 compatibility contract.


## Static control-flow stack validation decision (2026-12-26)

- Owner decision: pursue behavioral validation parity with the native bytecode validator; do not force identical internal representations.
- VM-S2 now runs a SOK-written worklist analysis over reachable descriptor instructions before execution. It propagates operand-stack depth over fallthrough and branch edges, rejects underflow, rejects inconsistent depths at joins, rejects reachable fallthrough beyond the instruction table, and requires an empty stack at HALT.
- Runtime stack checks remain in place as defense in depth. The SOK descriptor format remains distinct from serialized SOKBC; branch targets are interpreted as descriptor instruction indices.
- New SOK-only negative fixtures prove pre-execution rejection of an underflow on an untaken branch and a stack-depth mismatch at a join. Native C validator already has corresponding direct fixtures for stack underflow and mismatched joins.
- Exact-head CI is required before claiming parity implementation passes. This change does not claim full error-taxonomy identity for unrelated descriptor/native validation classes, nor does it change the stable Python v0.1.0 contract.


## Current VM-S2 validation status (2026-12-27)

- On exact PR head `af0f921decd7080aecacf9731888e9b37f24a69f`, SOK Tests run `51979610780` completed successfully with all 12 jobs, and Native Runtime run `51979610799` completed successfully with `c11-tests` including strict C11, differential compiler checks, staged install/uninstall, and ASan/UBSan.
- The SOK-owned VM-S2 static worklist analysis is now implemented and covered by the untaken-branch underflow and mismatched-join fixtures. The current implementation passes both required workflows on the same exact head.
- The current SOK-only special fixtures are `stack_growth_loop` (rejected statically as `STACK_MISMATCH`) and `scope_limit` (runtime `SCOPE_LIMIT`). The former is not a runtime stack-capacity test.
- VM-S2 remains experimental. PR #310 remains Draft and unmerged pending owner review; passing CI does not authorize merge or expand the stable Python v0.1.0 contract.
