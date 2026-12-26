# VM-S2 Error Taxonomy Audit

Status: phase-aware audit note for draft PR #310. The current head has a structured SOK result contract, 30 ordinary SOK rejection fixtures, a SOK-only static stack-growth-loop mismatch fixture, a SOK-only scope-limit runtime fixture, six matched runtime-error families, and native validator fixtures for stack underflow, stack mismatch, invalid target, and invalid control flow. This document distinguishes proven fixture coverage from full semantic parity; it does not claim one-to-one parity across different input formats and validation phases.

## Native error layers

The native VM has two distinct error layers. They must not be collapsed into one string category.

### Bytecode validation

`SokBytecodeValidationCode` currently exposes:

- `SOK_BC_INVALID_ARGUMENT`
- `SOK_BC_UNSUPPORTED_VERSION`
- `SOK_BC_INVALID_TABLE`
- `SOK_BC_INVALID_CONSTANT`
- `SOK_BC_INVALID_OPCODE`
- `SOK_BC_INVALID_OPERAND`
- `SOK_BC_INVALID_TARGET`
- `SOK_BC_INVALID_PROTOTYPE`
- `SOK_BC_INVALID_SOURCE_MAP`
- `SOK_BC_STACK_UNDERFLOW`
- `SOK_BC_STACK_MISMATCH`
- `SOK_BC_INVALID_CONTROL_FLOW`
- `SOK_BC_VALIDATION_OUT_OF_MEMORY`

A validation failure is returned by `sok_vm_execute*` as `SOK_VM_INVALID_BYTECODE`, with the detailed validation code in `SokVMResult.validation_code`.

### Runtime execution

`SokVMExecutionCode` currently exposes the relevant VM-S2 runtime categories:

- `SOK_VM_STACK_LIMIT`
- `SOK_VM_STACK_UNDERFLOW`
- `SOK_VM_TYPE_ERROR`
- `SOK_VM_INVALID_OPCODE`
- `SOK_VM_NAME_ERROR`
- `SOK_VM_IMMUTABLE_ASSIGNMENT`
- `SOK_VM_DUPLICATE_BINDING`
- `SOK_VM_SCOPE_ERROR`
- `SOK_VM_ARITHMETIC_ERROR`
- `SOK_VM_OUT_OF_MEMORY`

The native result also carries `instruction_offset`. The validation code is `SOK_BC_VALID` for runtime failures.

## Current SOK-owned VM result shape

The current `gagal(kode, pesen, indeks)` helper returns a stable machine-readable `error_code` alongside the human-readable `error`, failing `instruction`, `ok`, and accumulated `output`. Successful validation and execution use `error_code=kosong`; failures pass an explicit non-empty code at the call site. The fixture harness asserts both success and failure result shapes.

## Provisional semantic mapping

The following mapping is the intended comparison contract for equivalent, valid SOK-owned VM-S2 operations. It is not a claim that every row is already tested.

| SOK-owned VM condition | Native runtime category | Notes |
| --- | --- | --- |
| Operand stack underflow during execution | `SOK_VM_STACK_UNDERFLOW` | Compare the failing instruction index. |
| Stack capacity exceeded | `SOK_VM_STACK_LIMIT` | Native stack capacity is 65,536. |
| Unsupported operand type for a supported operation | `SOK_VM_TYPE_ERROR` | Include unary and binary operations. |
| Missing lexical binding | `SOK_VM_NAME_ERROR` | Compare nearest-scope lookup behavior. |
| Assignment to immutable binding | `SOK_VM_IMMUTABLE_ASSIGNMENT` | Preserve nearest-binding resolution. |
| Duplicate binding in the current scope | `SOK_VM_DUPLICATE_BINDING` | Outer-scope shadowing remains legal. |
| Exit from the root scope | `SOK_VM_SCOPE_ERROR` | Scope depth is runtime state. |
| Division/modulo by zero or non-finite arithmetic rejected by the VM contract | `SOK_VM_ARITHMETIC_ERROR` | Compare only where the native operation has the same precondition and behavior. |
| Unsupported opcode | `SOK_BC_INVALID_OPCODE` at validation, or `SOK_VM_INVALID_OPCODE` if reached by dispatch | The normal native validator rejects unknown opcodes before dispatch. |
| Invalid branch target | `SOK_BC_INVALID_TARGET` | Native validation rejects before execution. |
| Stack underflow in a statically invalid bytecode path | `SOK_BC_STACK_UNDERFLOW` | Native validation catches this before dispatch; SOK currently detects it at runtime. |
| Inconsistent stack depth at a control-flow join | `SOK_BC_STACK_MISMATCH` | SOK's descriptor validator does not currently perform native-equivalent control-flow dataflow analysis. |
| Non-empty stack at HALT | `SOK_BC_INVALID_CONTROL_FLOW` | The native validator requires zero stack depth at HALT. SOK now enforces this at runtime; exact phase parity is not established. |
| SOK execution-step budget exhausted | No current native equivalent | Must remain explicitly SOK-specific; never run a non-terminating fixture in the native oracle. |

Descriptor-format failures also need separate treatment. The SOK-owned descriptor is a SOK-level data structure, while the native oracle consumes serialized SOKBC v2 with source-map and bytecode validation requirements. Do not assert direct code equality for malformed descriptors that cannot be represented as valid native SOKBC.

## Gate status and remaining work

1. Structured `error_code` result shape: implemented and asserted for success and failure.
2. SOK negative fixture matrix: 30 ordinary rejection fixtures plus two SOK-only resource-limit fixtures; categories and instruction offsets are asserted.
3. Equivalent native runtime evidence: six matching runtime-error families have native C API assertions and SOK descriptor harness counterparts.
4. Native validator evidence: `runtime/native/tests/test_bytecode.c` already covers invalid target (`bad_jump`), stack underflow (`underflow`), stack mismatch at a control-flow join (`mismatched_join`), and cross-function invalid control flow (`cross_function_jump`). These assert `SokBytecodeValidationResult.code` directly.
5. Remaining work is not to duplicate those tests. It is to review the exact SOK/native phase boundaries and determine whether the descriptor VM is intentionally narrower than native bytecode validation. Any genuinely missing validator edge case must be justified by a distinct invariant, not merely another fixture with the same expected enum.
6. Run required workflows on the final PR head after any documentation or code update. Keep PR #310 draft until the owner reviews the documented scope and approves merge.

## Current audit conclusion

- Native error enums and offsets are structured and sufficiently expressive for the VM-S2 subset.
- SOK has an explicit machine-readable `error_code` contract and asserts it in the harness.
- Six equivalent runtime-error families have matched SOK/native category and offset evidence.
- Native validator tests already cover the four audited validator families. This is native validation coverage, not evidence that SOK descriptor validation performs the same static control-flow analysis.
- Static bytecode validation and runtime execution remain distinct phases. SOK descriptor validation and native SOKBC v2 validation accept different input representations and do not promise identical failure phases.
- VM-S2 remains experimental. This audit does not authorize merging PR #310 or changing the stable Python v0.1.0 release contract.


## Structured error-code implementation (2026-12-26)

The SOK-owned VM now returns a stable `error_code` field on both success and failure results. Success uses `error_code: kosong`; failures retain the existing human-readable `error`, `instruction`, and `output` fields and add an explicit code. Call sites pass the code directly; codes are not inferred from message text.

Current SOK-owned codes:

- Descriptor and instruction validation: `INVALID_DESCRIPTOR`, `UNSUPPORTED_VERSION`, `INVALID_TABLE`, `INVALID_PROTOTYPE`, `UNSUPPORTED_FEATURE`, `INVALID_INSTRUCTION`, `INVALID_OPERAND`, `INVALID_OPCODE`, `INVALID_CONSTANT`, `INVALID_TARGET`, `INVALID_CONTROL_FLOW`.
- Runtime: `STACK_LIMIT`, `STACK_UNDERFLOW`, `NAME_ERROR`, `DUPLICATE_BINDING`, `IMMUTABLE_ASSIGNMENT`, `SCOPE_LIMIT`, `SCOPE_ERROR`, `TYPE_ERROR`, `ARITHMETIC_ERROR`, `EXECUTION_LIMIT`.

The native-oracle harness now asserts the SOK error code and failing instruction index for its current negative fixtures. This establishes deterministic SOK error categorization for those cases. It does **not** yet establish one-to-one native error-code parity: native validation and SOK descriptor/runtime failure phases differ, the descriptor format is not serialized SOKBC v2, and SOK's execution budget has no current native equivalent. Do not describe these codes as native ABI/API error codes.

The current fixture matrix covers 22 negative cases. Remaining work before merge: execute exact-head SOK Tests and Native Runtime workflows, inspect any failures, expand coverage for each exposed code family (especially descriptor/table/prototype/stack-limit/scope-limit/control-flow cases), and verify the stable result shape for both success and failure. VM-S2 remains experimental and PR #310 must remain draft until those gates pass.


### Success-result schema assertion

The native-runtime fixture now also prints `error_code` for all eight successful SOK-owned VM execution cases and for the SOK-only object-identity case. The shell harness requires `error_code == kosong` for each success, while the negative matrix continues to require its explicit non-empty category. This tests both sides of the result contract: success has no error code; failure has a stable category.


## Exact-head validation update (2026-12-26)

This section supersedes the earlier "Required test work" and "Current audit conclusion" statements where they describe the structured result field, fixture coverage, or exact-head CI as still pending.

### Structured result contract

The SOK-owned VM result now has a stable shape on both paths:

- Validation success: `ok=true`, `error_code=kosong`, `error=kosong`, `instruction=-1`, `output=[]`.
- Execution success: `ok=true`, `error_code=kosong`, `error=kosong`, `instruction=-1`, `output=<captured output>`.
- Failure: `ok=false`, a non-empty explicit `error_code`, human-readable `error`, the failing `instruction` (or `-1` for descriptor-level failure), and accumulated `output`.

The code is supplied explicitly at failure call sites; it is not derived from human-readable messages. The fixture/harness checks the empty success code and explicit failure categories.

### Current negative fixture coverage

The harness previously covered 29 negative cases: the previous 22 runtime/descriptor cases plus seven additional descriptor validation cases. The unsupported-BINARY-operator correction adds one more negative case, bringing the exact-head total to 30:

| Fixture | Expected SOK code | Expected instruction |
| --- | --- | ---: |
| `invalid_descriptor` | `INVALID_DESCRIPTOR` | -1 |
| `unsupported_version` | `UNSUPPORTED_VERSION` | -1 |
| `invalid_constants_table` | `INVALID_TABLE` | -1 |
| `invalid_prototypes_table` | `INVALID_PROTOTYPE` | -1 |
| `invalid_instruction_record` | `INVALID_INSTRUCTION` | 0 |
| `invalid_opcode_type` | `INVALID_OPCODE` | 0 |
| `missing_halt` | `INVALID_CONTROL_FLOW` | 0 |
| `binary_unknown_operator` | `TYPE_ERROR` | 2 |

The previous 29 cases continue to assert their explicit category and failing instruction index, including the new unknown-operator case. Successful execution fixtures also assert `error_code=kosong`.

### Resource-limit fixture coverage

The current harness has two SOK-only special fixtures in addition to the 30 ordinary negative fixtures:

- `stack_growth_loop`: a backward branch causes the same join instruction to be reached with inconsistent stack depths. Static worklist analysis rejects it as `STACK_MISMATCH` at instruction 0 before runtime dispatch. It is not a runtime stack-capacity test.
- `scope_limit`: repeatedly executes `ENTER_SCOPE` through a backward `JUMP` until scope depth reaches its 65,536-level guard; it asserts `SCOPE_LIMIT`.

Both remain SOK-only because the descriptor harness exercises SOK-owned behavior not represented by an equivalent native runtime fixture. The native oracle has no matching execution-step budget, so non-terminating loops must never be sent to it.

### Exact-head CI evidence

On PR head `00464c82ffe76169fd8e9e9a52ba7465367d4d07`:

- Native Runtime workflow run `51839708912`: `c11-tests` completed successfully. Strict C11 tests, differential parser/AST/compiler checks, bootstrap provenance, staged install/uninstall, AddressSanitizer, and UndefinedBehaviorSanitizer all passed.
- SOK Tests workflow run `51839708838`: all 12 jobs completed successfully, including package smoke tests on Ubuntu 22.04/24.04 and the Python test matrix through Python 3.14.

These results establish that both workflows passed on the same exact PR head. They do not establish full native-vs-SOK error-code parity: the native serialized SOKBC validator and the SOK descriptor interpreter still have different validation/execution phases and input formats. The SOK-only execution-budget error also has no current native equivalent.

### Remaining VM-S2 gate

- Keep VM-S2 experimental and PR #310 draft pending review of the complete diff and the documented phase differences.
- Do not claim direct one-to-one native error-code parity.
- Do not merge without explicit owner approval.
- Do not alter the stable Python v0.1.0 release contract or treat this VM-S2 PR as a v1.0 release.


## Follow-up audit: unsupported BINARY operator (2026-12-26)

- The native bytecode validator checks that the BINARY operator operand references a string constant, but does not restrict the string to a known operator.
- The native runtime dispatch then returns `SOK_VM_TYPE_ERROR` for an unrecognized operator.
- The SOK-owned VM previously returned `INVALID_OPERAND` for the same well-formed descriptor. This was a genuine runtime error-category mismatch.
- The SOK-owned VM now returns `TYPE_ERROR` for an unknown BINARY operator. A negative descriptor fixture asserts `TYPE_ERROR` at instruction 2.
- The native C VM test independently asserts `SOK_VM_TYPE_ERROR`, instruction offset 2, and `SOK_BC_VALID` for the equivalent valid bytecode. This distinguishes runtime dispatch failure from bytecode validation failure.
- Native-only built-ins remain outside the SOK-owned VM-S2 subset: LOAD in the SOK-owned VM resolves lexical scopes only. Missing-name fixtures must avoid names registered as native built-ins.
- This correction closes this specific error-category mismatch only. It does not establish complete native-vs-SOK error taxonomy parity; phase differences and remaining error families stay under the existing merge gate.


## Exact-head validation after unsupported BINARY operator correction (2026-12-26)

PR #310 head `7e022164cec838eba463d6d7d6ff25166e080e1d` has both required workflows completed successfully:

- SOK Tests run `51853716584`: all 12 jobs passed on this exact head, including Ubuntu 22.04/24.04 package smoke and Python 3.10–3.14.
- Native Runtime run `51853716629`: `c11-tests` passed on this exact head. The harness reported 8 scalar native-oracle cases, object-identity oracle coverage, 30 negative rejection cases, and 2 SOK-only resource-limit cases. Strict C11, differential compiler checks, staged installation/uninstallation, and sanitizer stages completed successfully.

The additional negative case is `binary_unknown_operator`. The SOK descriptor VM asserts `TYPE_ERROR` at instruction 2; the native C oracle independently asserts `SOK_VM_TYPE_ERROR`, offset 2, with `SOK_BC_VALID`. This closes that specific runtime-category mismatch.

The exact-head CI result does not close the broader error-taxonomy gate. In particular, SOK descriptor validation versus native serialized-bytecode validation still differs in phase and input format; the native built-in LOAD fallback is intentionally outside the SOK-owned VM-S2 subset; and the SOK-only execution budget has no native equivalent. `STACK_LIMIT` and `SCOPE_LIMIT` are now exercised by two SOK-only backward-loop fixtures; these must not be sent to the native oracle. Keep PR #310 draft and unmerged pending review of these explicit limitations and remaining parity work.


## Object truthiness parity and exact-head CI (2026-12-26)

- A final truthiness review found that the native VM treats every object value as truthy, while the SOK-owned VM's two truthiness paths omitted byte buffers and function values.
- Updated both TO_BOOL/NOT and conditional-jump truthiness in runtime/vm.sok to treat byte and fungsi values as true, matching the native object rule.
- Added the SOK-only object_truthiness fixture for TO_BOOL, NOT, JUMP_IF_FALSE, and JUMP_IF_TRUE. The fixture asserts byte-buffer and function values take the truthy path. It is SOK-only because these object constants are not representable in SOKBC v2.
- Exact-head PR commit 08dae7585b6edca0254f3448e6f841b13bf09495 passed both required workflows:
  - SOK Tests run 51879449362: all 12 jobs passed, including Python 3.10–3.14 and Ubuntu 22.04/24.04 package smoke tests.
  - Native Runtime run 51879449359: c11-tests passed all stages, including strict C11, parser/statement/compiler differential tests, bootstrap provenance, staged install/uninstall, and ASan/UBSan.
- The 30 ordinary negative fixtures, two SOK-only resource-limit fixtures, success-result assertions, and new object-truthiness fixture are covered by the passing exact-head harness.
- This closes the byte/function truthiness omission. It does not close the broader native-versus-SOK validation-phase and error-taxonomy differences documented above. Keep PR #310 draft and unmerged pending owner review and an explicit decision on those remaining contract boundaries.


## Phase-aware parity disposition and latest exact-head CI (2026-12-26)

The remaining audit is now separated into three contracts rather than a false one-to-one error-code comparison:

1. **SOK descriptor contract:** the SOK-owned VM validates descriptor shape/opcode operands and returns its stable SOK-level error codes. Its negative harness asserts the code and instruction index for 30 ordinary rejection fixtures, plus two SOK-only resource-limit fixtures. This proves deterministic SOK-side categorization for those fixtures; it does not prove native parity for all of them.
2. **Native SOKBC validation contract:** serialized SOKBC v2 is validated before dispatch. Static stack underflow, stack-depth mismatch at control-flow joins, invalid targets/opcodes/operands, and HALT stack constraints are reported as `SOK_BC_*` validation results. They must be tested through the native validation API and compared as validation outcomes, not mislabeled as runtime errors. The SOK descriptor interpreter currently detects some corresponding conditions during its own validation or execution phase; phase equality is not claimed.
3. **Equivalent native runtime contract:** where a valid SOKBC v2 program can reach the same runtime condition, compare `SOK_VM_*` plus `instruction_offset` against the SOK-owned runtime category and instruction. The unknown-BINARY-operator case is one such proven pair (`TYPE_ERROR` / `SOK_VM_TYPE_ERROR`, offset 2, native validation `SOK_BC_VALID`). The six runtime categories listed in the follow-up section below now have matching SOK descriptor fixtures and native C API assertions for error family and instruction offset. This is targeted parity evidence for those six cases, not broad parity across every validation/runtime category.

Explicit non-equivalences remain: descriptor-only malformed shapes have no serialized SOKBC counterpart; native `LOAD` may fall back to built-ins while SOK-owned `LOAD` is lexical-only; and the SOK execution-step budget has no native equivalent. Stack/scope guard loop fixtures therefore remain SOK-only.

### Exact-head workflow evidence

After the two documentation follow-ups, PR #310 head `49f3bf7ee25f286947fd844501fe04b00a706575` passed both required workflows:

- SOK Tests run `51889157407`: all 12 jobs succeeded, covering Python 3.10–3.14 and package smoke on Ubuntu 22.04/24.04.
- Native Runtime run `51889157416`: `c11-tests` succeeded, including strict C11, parser/statement/compiler differential checks, bootstrap provenance, staged install/uninstall, and ASan/UBSan.

This exact-head CI confirms build/test integrity, not completion of the remaining equivalent-runtime native error matrix. PR #310 remains Draft and unmerged; VM-S2 remains experimental. Do not merge until the remaining parity scope is either covered with valid native counterparts or explicitly accepted as a documented architectural boundary by the owner.

## Equivalent native runtime error fixtures and exact-head CI (2026-12-26)

Commit `afc97091171885eb00e0f9f45da7ec6c1edaefa6` adds focused C API assertions in `runtime/native/tests/test_vm.c` for valid SOKBC v2 programs that pass native bytecode validation and fail during runtime dispatch:

| Runtime condition | Native result | Instruction offset | Validation result |
|---|---|---:|---|
| Missing lexical name | `SOK_VM_NAME_ERROR` | 0 | `SOK_BC_VALID` |
| Duplicate binding in one scope | `SOK_VM_DUPLICATE_BINDING` | 3 | `SOK_BC_VALID` |
| Assignment to immutable binding | `SOK_VM_IMMUTABLE_ASSIGNMENT` | 3 | `SOK_BC_VALID` |
| Scope exit at root scope | `SOK_VM_SCOPE_ERROR` | 0 | `SOK_BC_VALID` |
| BINARY operand type mismatch | `SOK_VM_TYPE_ERROR` | 2 | `SOK_BC_VALID` |
| Modulo by zero | `SOK_VM_ARITHMETIC_ERROR` | 2 | `SOK_BC_VALID` |

These assertions are in the native C API suite, not in the SOK-owned descriptor harness. The existing SOK harness still reports 30 ordinary rejection fixtures, two SOK-only resource-limit fixtures, and its scalar/object-oracle cases. The new C API cases add native runtime evidence; they do not increase the SOK descriptor fixture count.

### Exact-head workflow evidence

On PR #310 head `afc97091171885eb00e0f9f45da7ec6c1edaefa6`:

- Native Runtime run `51932171668`: `c11-tests` completed successfully. Its log confirms `tests/test_vm.c` was compiled and `./build/test_vm` executed successfully in both the strict C11 build and the AddressSanitizer/UndefinedBehaviorSanitizer build. The workflow's differential parser/statement/compiler checks, bootstrap provenance, staged install/uninstall, and sanitizer stages also completed successfully.
- SOK Tests run `51932171763`: all 12 jobs succeeded, including package smoke on Ubuntu 22.04/24.04 and Python 3.10–3.14.

The SOK descriptor harness independently asserts the corresponding six cases at the same instruction indices and SOK error families: `missing_name` (`NAME_ERROR`, 0), `duplicate_binding` (`DUPLICATE_BINDING`, 3), `immutable_assignment` (`IMMUTABLE_ASSIGNMENT`, 3), `scope_underflow` (`SCOPE_ERROR`, 0), `binary_type_error` (`TYPE_ERROR`, 2), and `binary_modulo_zero` (`ARITHMETIC_ERROR`, 2). Together with the native C API assertions above, the two test suites provide matching error-family/offset evidence for these six equivalent runtime conditions on the same exact CI head. The suites still construct their own fixtures independently; this is not a shared serialized fixture or proof of full taxonomy parity. Keep the remaining phase-aware boundaries explicit; PR #310 stays Draft and unmerged pending owner review.


## Native bytecode validator fixture audit (2026-12-26)

The validator review at PR #310 head f77f5f4529dbd8cf2bf478f275c770c0f8cf9660 found that the requested four native validator categories are already directly tested in runtime/native/tests/test_bytecode.c. No duplicate test was added.

| Validation invariant | Existing fixture | Asserted result | What it proves |
|---|---|---|---|
| Stack underflow | underflow | SOK_BC_STACK_UNDERFLOW | A POP at entry depth zero is rejected by static stack analysis. |
| Stack depth mismatch at a control-flow join | mismatched_join | SOK_BC_STACK_MISMATCH | Two reachable paths reach the same instruction with different stack depths. |
| Invalid branch target | bad_jump | SOK_BC_INVALID_TARGET | A JUMP target outside the instruction table is rejected by operand validation. |
| Invalid cross-region control flow | cross_function_jump | SOK_BC_INVALID_CONTROL_FLOW | A branch from the main region into a prototype region is rejected. |

Implementation evidence in runtime/native/src/sok_bytecode.c:

- sok_bytecode_validate() validates opcode operands and checks branch target bounds before control-flow analysis.
- validate_control_flow() allocates a depth table and work queue, then analyzes the main entry and each prototype entry.
- analyze_entry() propagates stack depth along fallthrough and branch edges; a previously visited target reached with a different depth returns SOK_BC_STACK_MISMATCH.
- propagate_depth() rejects targets outside the instruction table or crossing instruction regions with SOK_BC_INVALID_CONTROL_FLOW.
- The validator reports stack underflow before runtime dispatch when the statically reachable instruction requires more operands than the propagated depth.

The test executable is runtime/native/build/test_bytecode, built by the BYTECODE_TEST_BIN target in runtime/native/Makefile and included in the native test target. The Native Runtime workflow therefore exercises these assertions as part of its C11 suite.

### Phase-aware disposition

These four tests close the question of whether the native validator has direct fixture coverage for the named categories. They do not establish that the SOK-owned descriptor VM has a native-equivalent static validator. In particular:

- SOK descriptor underflow conditions may be detected when an instruction executes, while native SOKBC validation catches statically reachable underflow before dispatch.
- SOK descriptor validation does not currently perform the native control-flow stack-depth worklist analysis, so there is no equivalent SOK-side STACK_MISMATCH validator assertion to claim.
- The native bad_jump fixture checks a serialized-bytecode target outside the instruction table. SOK descriptor INVALID_TARGET checks its own descriptor shape; compare the invariant, not a forced identical input encoding.
- The native cross_function_jump fixture depends on native prototype regions, which are outside the current SOK-owned VM-S2 subset.

No new validator test was added because the four requested native categories already have direct tests. The remaining limitation is a documented architecture/phase boundary, not an untested native enum. Any decision to expand SOK's validator into static control-flow analysis is a separate VM-S2 scope decision and must not be smuggled in as a parity-only patch.

### Exact-head CI status at audit time

This audit note was added after the previous green head. Its documentation-only commit must receive fresh SOK Tests and Native Runtime results on the new exact head before it can be treated as fully validated. PR #310 remains Draft and unmerged pending owner review.


## Static control-flow stack parity follow-up (2026-12-26)

Owner decision: VM-S2 should match the native validator's stack-safety guarantees where the descriptor instruction subset overlaps, without forcing identical internal bytecode representations.

The SOK-owned descriptor VM now performs a worklist-based static analysis before execution. It propagates stack depth from instruction 0 through reachable fallthrough and branch edges. It rejects:
- reachable stack underflow before runtime dispatch, including an underflow on a branch not taken by the current runtime condition;
- inconsistent stack depths at a control-flow join;
- reachable fallthrough beyond the instruction table;
- HALT reached with a non-empty operand stack.

Runtime checks remain as defense in depth. New descriptor fixtures cover an untaken-branch underflow and mismatched stack-depth join. The native validator already has direct C fixtures for SOK_BC_STACK_UNDERFLOW and SOK_BC_STACK_MISMATCH.

This closes the previously identified validation-phase gap for stack-depth analysis in the current VM-S2 descriptor subset. Exact-head SOK Tests and Native Runtime CI both pass on commit `af0f921decd7080aecacf9731888e9b37f24a69f` (runs `51979610780` and `51979610799`). It does not establish one-to-one parity for native-only prototype regions, native-only opcodes, or all unrelated error categories. Descriptor target indices remain descriptor-relative; SOKBC validation remains bytecode-relative.


## Current disposition (2026-12-27)

- The `stack_growth_loop` fixture supersedes the historical `stack_limit` description above: it now fails static analysis with `STACK_MISMATCH` at instruction 0, not the runtime stack-capacity guard.
- `scope_limit` remains the SOK-only runtime resource-limit fixture.
- Exact PR head `af0f921decd7080aecacf9731888e9b37f24a69f` passed SOK Tests run `51979610780` (12/12 jobs) and Native Runtime run `51979610799` (`c11-tests` success).
- The SOK descriptor VM now has worklist-based static stack-depth validation for the overlapping VM-S2 instruction subset. This is behavioral guarantee parity, not identical internal representation or complete error-taxonomy parity.
- PR #310 remains Draft and unmerged pending owner review. Stable Python v0.1.0 compatibility is unchanged.
