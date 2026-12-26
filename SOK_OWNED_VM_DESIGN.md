# SOK-Owned VM Design

**Status:** design baseline for an experimental SOK-written virtual machine.  
**Scope:** execution of the existing symbolic bytecode descriptor in SOK source.  
**Compatibility:** no change to the stable Python reference-interpreter contract for v0.1.0, the SOKBC v2 wire format, Gate B1 evidence, or the native C11 VM.

## 1. Goal

Move bytecode execution semantics from the native C11 VM into ordinary SOK source, incrementally and with executable parity evidence.

The native C11 VM remains the reference oracle and trusted execution substrate while the SOK-written VM is developed. It is not removed, rewritten, or demoted until the SOK implementation passes the relevant conformance gates.

This is a staged VM migration, not a claim that the runtime or toolchain is already self-hosted.

## 2. Existing components to reuse

The repository already contains:

- `compiler/bytecode.sok`: SOK-written symbolic bytecode generator.
- `compiler/verifier.sok`: structural and control-flow verifier for symbolic bytecode version 1.
- `compiler/sokbc_pipeline.sok`: experimental source-to-SOKBC v2 pipeline.
- `compiler/sokbc_serialize.sok`: SOK-written SOKBC v2 serializer.
- `runtime/native/src/sok_vm.c`: current native C11 execution engine and parity oracle.
- `runtime/native/include/sok_bytecode.h`: canonical native opcode, constant, prototype, and source-map structures.
- `NATIVE_VM_COMPATIBILITY.md`: opcode semantics and documented differences from the Python reference VM.
- Existing source-to-native-VM end-to-end fixtures and native VM tests.

Do not recreate the compiler, verifier, SOKBC encoder, native VM, or existing round-trip/parity fixtures as part of this work.

## 3. Two bytecode representations

Keep these representations distinct:

1. **Symbolic execution descriptor (version 1):** the in-memory SOK dictionary/list structure returned by `compile(ast)` in `compiler/bytecode.sok`. Its instructions use opcode names and symbolic operands.
2. **SOKBC binary container (version 2):** the serialized byte representation produced by `compiler/sokbc_serialize.sok` and consumed by the native decoder.

The first SOK-owned VM milestone accepts the symbolic descriptor. It does not parse raw SOKBC bytes and does not add a second binary format.

The native decoder remains the temporary binary-loading boundary. A later decoder migration may convert SOKBC v2 bytes into the same symbolic execution descriptor, using the existing byte-buffer primitives. That decoder work must preserve the approved raw-byte host boundary and must not add C-side typed packing, endian helpers, or SOKBC record parsing.

## 4. Runtime boundary

The SOK-written VM is ordinary SOK code executed by the existing native runtime during development.

Allowed substrate for the first milestones:

- SOK values, lists, dictionaries, strings, numbers, and booleans.
- Existing SOK control flow, functions, recursion, and collection operations.
- Existing bounded byte-buffer primitives when a later binary-decoder milestone needs them.
- Existing host file capability only when explicitly enabled by the caller.

The VM implementation must not call a C function that executes an opcode on its behalf. Opcode dispatch, stack effects, lexical lookup, branch handling, function dispatch, and iteration semantics belong to SOK source.

The C11 VM remains available only as an independent execution oracle and for the temporary native executable path.

## 5. Execution state and descriptor contract

The initial `run(program)` entry point receives the symbolic descriptor returned by `compile(ast)`:

- `version`: symbolic bytecode version 1.
- `constants`: ordered constant values.
- `instructions`: ordered records with `op`, `a`, `b`, and optional source coordinates.
- `prototypes`: function metadata with name, parameter names, start, and end instruction offsets.

The VM owns an explicit state record containing at least:

- operand `stack`;
- instruction pointer `ip`;
- lexical `scopes` and binding mutability metadata;
- active iterator state;
- call-frame state when function support is enabled;
- execution status and deterministic error information.

The VM must validate the descriptor before execution. It must reject unknown opcodes, invalid operand shapes, out-of-range constants and targets, invalid prototype references, and malformed stack/control-flow behavior. It must not silently skip unsupported instructions.

## 6. Incremental implementation gates

### VM-S1 — Descriptor validation and scalar execution

**Status: PASS (merged 2026-12-25, PR #309).**

Implemented in `runtime/vm.sok`:

- descriptor shape/version checks;
- bounded stack-depth validation;
- `HALT`, `CONST`, `POP`, `DUP`, and `PRINT`;
- deterministic error records with instruction offsets.

Evidence on merge commit `7b82cfc48d0d4fccf3579932474e9f8c143e18c4`:

- one valid scalar/stack descriptor exercises all five supported opcodes and is serialized by the existing SOKBC v2 serializer;
- the resulting bytes execute in a fresh native VM process and output is compared exactly;
- eight malformed/unsupported descriptor cases are rejected;
- Native Runtime workflow run 51749304519 passed, including strict C11, staged installation, ASan, and UBSan;
- SOK tests workflow run 51749304490 passed.

This is an experimental descriptor-level VM slice. It does not load SOKBC bytes directly and does not replace the C VM or decoder. The five-opcode list is the complete supported VM-S1 subset, not the complete 27-opcode VM.

### VM-S2 — Bindings, scopes, and branches

**Status: NOT STARTED.** Do not mark any VM-S2 opcode as implemented until the SOK source and differential fixtures are merged.

Add:

- `LOAD`, `DEFINE`, `STORE`;
- `ENTER_SCOPE`, `EXIT_SCOPE`;
- `TO_BOOL`, `NOT`, `NEG`;
- `JUMP`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`;
- arithmetic/comparison `BINARY` operations supported by the current compiler.

Before implementation, specify the VM-owned environment representation and binding mutability contract. It must support lexical parent lookup, nearest mutable assignment, immutable binding rejection, shadowing, and scope underflow/cleanup without calling C opcode helpers. Branch targets are absolute instruction indices and conditional branches consume their condition.

Exit evidence: arithmetic, mutable-variable, shadowing, conditional, and loop fixtures produce the same output and error outcome as the native VM. Include malformed names, invalid target, stack underflow, immutable STORE, and unbalanced scope cases.

### VM-S3 — Collections and iteration

Add:

- `BUILD_LIST`, `BUILD_DICT`;
- `GET_INDEX`, `STORE_INDEX`;
- `ITER_START`, `ITER_NEXT`.

Exit evidence: list iteration, dictionary indexing/mutation, and collection error fixtures match the native VM for the explicitly supported key/value domain.

### VM-S4 — Functions and closures

Add:

- `MAKE_FUNCTION`, `CALL`, `RETURN`;
- prototype validation and instruction-region boundaries;
- argument binding, recursion, lexical capture, and shared captured mutation;
- deterministic cleanup of call and iterator state on return and error.

Exit evidence: function, recursion, closure, arity, return, and failure-path fixtures match the native VM.

### VM-S5 — Imports and runtime parity

Add `IMPORT` only after the module execution contract is specified for the SOK-written VM. Reuse the existing module behavior and fixtures; do not create a second incompatible module system.

Run the full differential corpus against the native C11 VM and the Python semantic reference where their documented semantics overlap.

Exit evidence: all supported opcode fixtures, negative cases, source locations, and documented compatibility differences are accounted for.

### VM-S6 — Binary loading and native-substrate reduction

Only after VM-S1 through VM-S5 are stable:

- connect the SOK-written SOKBC v2 decoder to the symbolic descriptor;
- compare valid and malformed shared fixtures against the native C decoder;
- test cross-process interoperability;
- identify which native facilities remain trusted substrate and which can be replaced independently.

Do not remove the native decoder, VM, or CLI merely because the SOK source implementation exists. Each replacement requires parity, malformed-input, resource-limit, and failure-path evidence.

## 7. Opcode inventory

The target instruction inventory is the existing 27-opcode SOKBC v2 instruction set:

`HALT`, `CONST`, `LOAD`, `DEFINE`, `STORE`, `MAKE_FUNCTION`, `PRINT`, `POP`, `ENTER_SCOPE`, `EXIT_SCOPE`, `DUP`, `TO_BOOL`, `NOT`, `NEG`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`, `JUMP`, `BINARY`, `BUILD_LIST`, `BUILD_DICT`, `GET_INDEX`, `STORE_INDEX`, `ITER_START`, `ITER_NEXT`, `CALL`, `RETURN`, and `IMPORT`.

The list is a target inventory, not a claim that the SOK-written VM implements these instructions today. Each gate must explicitly mark its supported subset.

## 8. Compatibility and safety rules

- The Python reference interpreter remains the stable semantic reference for v0.1.0.
- The native C11 VM remains experimental and is the execution oracle for this migration.
- Preserve documented numeric limitations; native binary64 behavior is not arbitrary-precision integer behavior.
- Do not broaden dictionary key semantics beyond the tested contract.
- Keep file I/O capability disabled unless explicitly granted by the caller.
- Preserve the 64 MiB per-byte-buffer limit and atomic file replacement behavior.
- No generic C-call escape hatch, native pointer exposure, or C-side opcode execution.
- No changes to the SOKBC v2 wire format as part of VM implementation.
- Do not repeat Gate B1 or reimplement existing compiler/serializer work.
- Keep the stable v0.1.0 compatibility contract unchanged.

## 9. Immediate next implementation task

Implement VM-S2 in a separate reviewable slice, starting with the lexical environment model and the binding/scope opcodes. Reuse the existing symbolic descriptor, SOKBC v2 serializer, native VM oracle, and existing compiler fixtures; do not duplicate them.

The next PR must include executable valid and negative SOK VM fixtures plus native-oracle comparisons for each newly supported opcode family. Keep VM-S2 separate from VM-S3; do not add collection, iterator, function, import, or binary-decoder behavior prematurely. Preserve the Gate B1 compiler inventory: `runtime/vm.sok` remains outside `compiler/`, and experimental runtime files must not be added to the nine-module bootstrap source inventory.

After VM-S2 passes its exact-head CI, update this document with the merged commit and test evidence before starting VM-S3.
