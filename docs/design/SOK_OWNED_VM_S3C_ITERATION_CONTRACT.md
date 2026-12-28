# SOK-Owned VM-S3C: Iteration Contract

Status: Initial S3C implementation and source-pipeline admission are present on `feat/sok-owned-vm-s3c-iteration`. Follow-up verifier work tracks iterator depth on each control-flow edge, rejects iterator underflow and inconsistent iterator-depth joins, and has fixtures for underflow, depth mismatch, operand-stack imbalance, invalid binding operands, out-of-region exhaustion targets, and loop-binding scope. Native differential error coverage also asserts that unsupported dictionary iteration does not execute subsequent output. These additions require exact-head CI before acceptance. This remains experimental and is not a completed milestone. Base includes VM-S3B2 merge PR #314 (merge commit `5170b3ec8ebaa4dc94e66a38bf744fa6bebcdd60`).

## Goal

Implement the already-compiled `ITER_START` and `ITER_NEXT` operations in `runtime/vm.sok`, then admit them through `runtime/vm_source_pipeline.sok`. Execution must remain entirely in the SOK-written VM. Native VM behavior is the reference for the overlapping supported subset, not an execution fallback.

The compiler already lowers a source `keur` statement to:

```
compile iterable
ITER_START 0, 0
loop:
ITER_NEXT <binding-name>, <exit-target>
compile body
EXIT_SCOPE
JUMP loop
exit:
```

The verifier already models iterator depth, the `ITER_NEXT` exit edge, and the per-item scope increment. Reuse and validate that behavior; do not rewrite the verifier without a demonstrated defect.

## Native behavior observed

In `runtime/native/src/sok_vm.c`:

- `ITER_START` pops one iterable and requires the current frame's operand stack to return to its frame base.
- Only list and string objects are accepted. Other values produce a type error.
- The iterator retains the iterable and begins at index zero.
- `ITER_NEXT` operates on the most recently started iterator (LIFO), and requires the operand stack to equal the current call-frame base.
- For a list, the current list length is read on each `ITER_NEXT`; iteration is index-based and therefore observes the current length, not a frozen initial length.
- For a string, length is counted by UTF-8 codepoint width; each yielded item is one Unicode codepoint string.
- If exhausted, the iterator is removed and execution branches to operand `b`.
- If an item exists, operand `a` names the loop binding. The VM creates a child lexical environment, defines the binding there, increments the iterator index, and continues.
- Iterators are nested LIFO. Native call frames record iterator depth so function calls do not consume or leak a caller's active iterators.

## Included scope

1. `ITER_START` for lists and strings.
2. `ITER_NEXT` with named loop binding and verified exit target.
3. Correct iterator stack behavior for nested loops.
4. Fresh per-iteration child scope and loop-variable visibility consistent with compiler-emitted `EXIT_SCOPE`.
5. Unicode-codepoint iteration for strings.
6. Function calls while a caller loop is active, with iterator depth isolated per call frame.
7. Structured errors for unsupported iterable types, malformed iterator state, stack imbalance, and allocation/resource failure where representable by the SOK VM.
8. Source pipeline capability gate admission only after all implementation and tests pass.

## Explicit exclusions

- Dictionary iteration: native VM does not currently accept dictionaries in `ITER_START`.
- Iterator mutation guarantees beyond observed native behavior; list length is re-read each step, but mutation scenarios need dedicated evidence before being promised.
- Generator/yield semantics, custom iterator protocols, iterator methods, comprehensions, break/continue language additions, and iterator serialization.
- Changes to SOKBC v2 opcode numbering or encoding.
- Native opcode-dispatch fallback.
- Changes to the stable Python reference interpreter, v0.1.0 compatibility matrix, frozen Gate B1, or self-hosting acceptance criteria.

## Required semantics and invariants

### Iterator lifecycle

- `ITER_START` consumes exactly one stack value and creates one active iterator.
- Only list and string are accepted, matching native.
- `ITER_NEXT` uses the top iterator; it must not accidentally consume a caller's iterator from another call frame.
- Exhaustion removes exactly the active iterator and jumps to `b`.
- A successful yield binds one item under name `a` in a new child lexical scope; the compiler-emitted `EXIT_SCOPE` removes that scope after the body.
- Nested iterators must unwind in strict LIFO order.
- Error exits must not continue executing later source instructions.

### Lists

- Yield elements in index order, starting at zero.
- Re-read current length at each `ITER_NEXT` to match the native implementation.
- Do not claim behavior for mutation-during-iteration until fixtures compare it against native.
- Preserve list element values and identity/reference semantics as far as the SOK runtime permits.

### Strings

- Yield one Unicode codepoint per iteration, not one UTF-8 byte.
- Cover ASCII, multi-byte BMP characters, supplementary-plane characters, and empty strings.
- Malformed UTF-8 is outside the parity claim unless both runtimes expose and test the same invariant/error behavior.

### Scope and calls

- Each successful `ITER_NEXT` creates the loop binding in a child environment.
- The body scope is exited by the compiler's following `EXIT_SCOPE`; do not also pop it during `ITER_NEXT` unless native behavior requires it.
- Nested loops must preserve outer loop bindings while inner scopes are entered/exited.
- Calls made inside a loop must preserve the caller's iterator stack depth; function-local iteration must be cleaned up when the function returns.
- Validate malformed descriptors where `ITER_NEXT` appears without an active iterator or attempts to branch outside the current program/function region.

### Operand and control-flow safety

- `ITER_START` requires one operand and has net stack effect -1.
- `ITER_NEXT` requires an active iterator and a balanced frame operand stack; it has no operand-stack result.
- `ITER_NEXT` has two control-flow successors: normal fallthrough on a yielded item, and branch to operand `b` on exhaustion.
- The verifier's iterator-depth join rules must be preserved: fallthrough retains iterator depth; exhaustion edge decrements it.
- Branch targets must remain inside the current main/function region.
- Reuse existing verifier behavior unless tests expose a concrete gap. Add only narrowly scoped fixes with negative fixtures.

## Acceptance fixtures

### Positive
- Iterate an empty list (zero body executions).
- Iterate a list with at least three distinct values and verify order.
- Iterate ASCII and multi-byte Unicode strings.
- Iterate a supplementary-plane codepoint such as `😀`.
- Iterate an empty string (zero body executions).
- Function-local loop inside a called function, including early return from the loop, proving iterator cleanup on return.
- Nested list loops, proving LIFO iterator behavior and outer binding preservation.
- Function call inside a loop, proving caller iterator preservation.
- Loop variable scope does not leak after the loop; source-pipeline semantic rejection is covered. Native diagnostic parity is not separately asserted.
- Preserve all existing S3A/S3B1/S3B2 fixtures.

### Negative
- Scalar, dictionary, and other unsupported iterable types return the native-equivalent type error.
- `ITER_NEXT` without `ITER_START` (verifier rejects iterator underflow).
- Iterator-depth mismatch at a control-flow join (verifier rejects inconsistent depth).
- Non-empty operand stack at `HALT` after malformed iterator setup (verifier rejects invalid control flow).
- Iterator/operand-stack imbalance.
- Invalid loop binding operand (expected `INVALID_OPERAND`).
- Invalid or out-of-region exhaustion target (expected `INVALID_CONTROL_FLOW`).
- Error paths prove no subsequent instruction executes.
- Malformed nested/function iterator state is rejected without corrupting caller state.

### Differential parity
- Run identical source snippets through the SOK-owned source pipeline and native CLI.
- Compare successful output and mutation behavior for the overlapping list/string subset.
- Compare stable error categories where native CLI exposes text rather than a structured enum; document this normalization.
- Do not compare raw instruction indices between symbolic SOK IR and native byte offsets.
- If parity cannot be demonstrated, narrow the admitted subset and document the difference instead of forcing parity.

## Exit criteria

- SOK-owned VM implements both opcodes without native dispatch fallback.
- Source pipeline admits iteration only after implementation and tests are complete.
- Positive, negative, nested-loop, function-call, and Unicode fixtures pass on the exact PR head.
- Differential cases cover both successful outputs and supported error categories.
- Existing S3A/S3B behavior remains green using existing CI coverage.
- CI passes on the exact PR head before merge.
- Docs and capability gate state clearly that dictionaries are not iterable in this VM milestone.

## Compatibility boundary

- VM-S3C is experimental.
- No change to Python reference interpreter stability or v0.1.0 scope.
- No change to SOK 1.0 compatibility matrix, frozen Gate B1 subset, or self-hosting acceptance criteria.
- No SOKBC v2 opcode numbering/serialization change is authorized by this contract.
