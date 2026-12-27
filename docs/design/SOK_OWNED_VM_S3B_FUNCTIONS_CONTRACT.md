# SOK-owned VM-S3B: Function Execution Design Contract

Status: implementation in progress on `feat/sok-owned-vm-s3b-functions`. VM-S3B1 runtime and source-pipeline support have been added; exact-head CI and semantic test validation are still pending.

## Starting point

VM-S3A is merged. Its source pipeline accepts only the VM-S2 scalar/control-flow opcode subset and rejects function prototypes and all other unsupported instructions before dispatch.

The current source compiler already emits function prototypes and the symbolic operations `MAKE_FUNCTION`, `CALL`, and `RETURN`. The native VM implements closures, captured environments, call frames, argument binding, return-value restoration, and call-depth protection. VM-S3B brings a deliberately bounded part of that capability into SOK-owned VM code; it must not delegate execution to the native VM.

## Goal

Add function execution to the SOK-written VM while retaining the existing source-to-VM pipeline:

`source -> parser -> semantic analyzer -> symbolic compiler -> verifier -> SOK VM capability gate -> SOK-written VM`

This is an experimental implementation milestone, not a stable bytecode contract and not self-hosting Gate B1.

## Required semantic contract

The first executable function subset must define and test:

- function declaration and binding in the declaring lexical environment;
- positional arguments with exact arity checking;
- parameter bindings in a fresh call-local environment;
- lexical name lookup through captured parent environments;
- return-value propagation to the caller's operand stack;
- implicit null return at function fallthrough, matching compiler output;
- recursion and nested calls;
- return outside a function rejected by verification;
- call-depth and operand-stack resource limits with structured errors;
- caller instruction pointer, environment, and stack base restored on return;
- no leaked call frames or lexical scopes after successful return or failure.

The implementation must preserve SOK compiler/verifier semantics. It must not invent a second grammar or bypass verification.

## Architecture requirements

- Implement function values, call frames, argument binding, and return dispatch in SOK code.
- Keep the caller's instruction pointer, stack base, lexical environment, and active function/prototype region explicit in each frame.
- Validate prototype indices and instruction-region boundaries before entering a function.
- Ensure a function cannot branch or fall through into another function's instruction region.
- Ensure `HALT` is only valid in the main region and `RETURN` only in a function region.
- Preserve lexical capture semantics; a nested function must resolve outer bindings through its captured environment, not through the caller's dynamic environment.
- Enforce bounded call depth and stack growth before mutating frame/stack state.
- Keep native C as the host process only. No native opcode-dispatch fallback is allowed.

## Scope exclusions for S3B1

Do not include collection/indexing/iteration support, imports, module loading, cross-image function calls, or changes to SOKBC v2. Built-ins are not automatically part of this gate; any built-in-call behavior must be separately specified and tested. The S3A scalar/control-flow subset must remain intact.

## Current implementation checkpoint

The current branch adds SOK-owned function values containing a prototype index and a captured lexical scope chain, mutable positional parameter binding, caller frames, return-value restoration, nested calls, recursion, and a 65,536-frame call-depth bound, matching the native VM limit. The source pipeline now admits the function opcode subset and dispatches it through `runtime/vm.sok`; it does not call the native VM. Runtime error instruction locations are indices in the active VM's instruction representation; SOK descriptor instruction indices must not be compared numerically with native bytecode byte offsets.

The source-pipeline fixture currently covers scalar arithmetic/control flow, zero- and multi-argument calls, mutable parameters, arity rejection, implicit null return, nested calls, recursion, lexical closure capture, call-depth rejection, malformed prototype-index/overlap rejection, return-outside-function rejection, function branch/fallthrough escape rejection, and unsupported collection rejection. These are authored tests, not yet reported as passing: the exact PR head must run them before any completion claim.

## Required test gates

1. zero-argument function returning a scalar;
2. multi-argument function and exact argument order;
3. wrong arity rejected with a stable structured error;
4. implicit null return;
5. nested call and recursion;
6. lexical closure reads a captured outer binding;
7. closure does not read a same-named caller-only binding;
8. return outside a function rejected before execution;
9. malformed prototype index/range rejected before dispatch;
10. function-region branch/fallthrough escape rejected;
11. call-depth limit reached without corrupting caller state;
12. S3A arithmetic, branch, loop, and unsupported collection cases remain unchanged.

Tests must assert exact output, stage, error code, and instruction/prototype location where applicable. Include negative tests proving the VM does not partially execute a rejected program.

## Compatibility and release boundary

- Experimental only; no change to the SOK 1.0 compatibility matrix.
- No change to Python reference interpreter stability or v0.1.0 contract.
- No change to SOKBC v2 serialization or opcode numbering.
- No change to the frozen Gate B1 compiler conformance subset or its evidence.
- Do not claim self-hosting from VM-S3B. Gate B1 remains a separate acceptance gate.

## Exit criteria

- Function execution is implemented in SOK code, not native fallback.
- The S3B1 tests above pass on the exact PR head.
- Existing S3A and VM-S2 tests remain green without being duplicated unnecessarily.
- Function-region control flow, lexical capture, call-frame restoration, and resource limits have explicit negative tests.
- The documented unsupported boundary remains accurate.
