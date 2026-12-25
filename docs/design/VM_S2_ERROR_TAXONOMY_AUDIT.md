# VM-S2 Error Taxonomy Audit

Status: audit note for draft PR #310. This document records the current native contracts and the remaining parity work; it does not claim that error parity is implemented.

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

The current `gagal(pesen, indeks)` helper returns only:

- `ok`: false
- `error`: human-readable text
- `instruction`: failing instruction index
- `output`: output accumulated before failure

It does not return a stable machine-readable error category. Matching error text is not a reliable parity test.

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

## Required test work before VM-S2 can close this gate

1. Add a stable `error_code` field to SOK-owned VM failure results. Keep `error` as human-readable text; tests must assert `error_code`, not parse message strings.
2. Define stable SOK-level categories that map deliberately to native runtime or validation categories. Keep the SOK-only execution-budget category separate.
3. Add table-driven negative fixtures for stack underflow, stack limit, type error, name error, immutable assignment, duplicate binding, scope error, and arithmetic error. Assert category and instruction index.
4. Where an equivalent native descriptor is valid and executable, assert native category and instruction offset using the native C test API rather than CLI stderr text.
5. Add validator-specific tests for invalid opcode, operand, target, stack underflow, stack mismatch, and invalid control flow. These compare validation results, not runtime dispatch results.
6. Explicitly document phase differences where the SOK descriptor interpreter checks a condition dynamically but the native bytecode validator rejects it statically. Do not label those cases exact phase parity.
7. Run SOK Tests and Native Runtime workflows on the same final PR head. Keep PR #310 draft until the matrix is implemented and both workflows pass.

## Current audit conclusion

- Native error enums and offsets are structured and sufficiently expressive for the VM-S2 subset.
- SOK currently returns only message strings and an instruction index; this is insufficient for stable machine-readable parity.
- The existing negative harness verifies rejection and selected instruction indices, but it does not establish native-vs-SOK error-code parity.
- Static bytecode validation and runtime execution are distinct phases. The SOK descriptor validator is not yet equivalent to native control-flow stack analysis.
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
