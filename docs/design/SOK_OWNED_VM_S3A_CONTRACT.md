# SOK-owned VM-S3A: Compiler-to-VM Integration Contract

Status: experimental implementation on `feat/sok-owned-vm-s3`. VM-S2 is merged; VM-S3A is not a stable language or bytecode contract.

## Goal

Connect the existing SOK-written source compiler stages directly to the SOK-written descriptor VM:

`source -> parse_program -> analyze_with_bindings -> compile -> verify -> VM subset check -> runtime/vm.sok:run`

The generated version-1 symbolic instruction program is passed directly to the SOK-owned VM. This path does not serialize SOKBC, invoke the native C opcode dispatcher, or change the stable Python reference interpreter.

## VM-S3A supported source subset

The first integration gate covers source programs that compile exclusively to the VM-S2 instruction subset:

- scalar literals and variable reads;
- `robah` / `tetep` declarations and mutable assignment;
- unary `-` and `teu`;
- scalar arithmetic, equality, and ordered comparisons supported by VM-S2;
- short-circuit `jeung` / `atawa`;
- `tulis` and expression statements;
- `mun` / `lain` branches and `salila` loops, including lexical block scopes.

The gate is defined by emitted opcodes, not by a hand-written parallel grammar. The SOK parser, semantic analyzer, bytecode generator, and symbolic verifier remain the source of truth for the front end.

## Explicitly unsupported in VM-S3A

The source compiler can emit constructs that VM-S2 cannot execute. VM-S3A must reject these before VM dispatch with a structured `UNSUPPORTED_FEATURE` result:

- function prototypes, `MAKE_FUNCTION`, `CALL`, and `RETURN`;
- list/dictionary construction, indexing, indexed assignment, and iteration;
- imports and other opcodes outside the VM-S2 whitelist;
- any future symbolic opcode not explicitly admitted by the VM-S2 capability check.

Do not silently drop instructions, partially execute a program, or fall back to the native VM. A rejected program must leave the VM unstarted.

## Result contract

`compile_source_to_vm(source)` returns a structured record with:

- `ok`: boolean;
- `stage`: `parse`, `semantic`, `compile`, `verify`, `vm_support`, or `run`;
- `error_code`, `error`, and `instruction` for failures;
- `result` containing the SOK-owned VM result when execution is reached;
- `program` containing the verified symbolic IR on success for inspection.

The VM result's own output and error contract is preserved. This wrapper does not redefine runtime semantics.

## Test gates

The native test suite must invoke the SOK source pipeline module while staging the SOK-written VM and compiler modules into one temporary module directory. The VM executes the compiler's symbolic descriptor directly.

Required cases:

- scalar arithmetic;
- declarations plus conditional branch;
- bounded `salila` loop;
- unsupported collection opcode rejected before execution;
- unsupported function prototype rejected before execution;
- semantic error returned at the semantic stage;
- syntax error returned at the parse stage.

The test script validates exact stage, error code, and output sequence. The existing VM-S2 direct descriptor and native differential tests remain intact and are not duplicated.

## Architecture boundary

Native C remains the trusted host for the CLI, process, and existing native runtime. In this S3A path, C may execute the source runner as the host process, but the compiler stages, capability gate, and opcode execution are SOK code. The native VM is not used as a fallback or execution oracle for this source-to-SOK-VM test.

This is an integration milestone, not full self-hosting. It does not replace the six-stage Gate B1 evidence, alter the approved Gate B1 boundary, change SOKBC v2, or modify the stable Python v0.1.0 compatibility matrix.

## Exit criteria

- The VM-S3A source pipeline tests pass on the exact PR head.
- Existing SOK Tests and Native Runtime CI remain green.
- Unsupported features are rejected before execution with stable structured results.
- No changes are made to the frozen Gate B1 inventory or its acceptance evidence.
