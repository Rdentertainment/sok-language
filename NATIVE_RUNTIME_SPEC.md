# SOK Native Runtime Contract

**Status:** implementation contract; completed features are identified separately from planned features.  
**Target:** SOK 0.5 native runtime, initially C11.  
**Compatibility rule:** the Python reference interpreter remains the semantic oracle until the native runtime passes the shared conformance suite.

## 1. Goals and non-goals

The native runtime must execute the documented SOK language subset predictably, report source-aware errors, and run on supported desktop/server platforms without requiring Python at runtime.

This document defines value semantics, object lifetime, VM state, calls, errors, and the boundary between compiler and runtime. It does not claim that SOK is currently native, self-hosted, or able to control hardware directly. Hardware and AI integrations require explicit host APIs or external bridges.

## 2. Runtime value model

Use a tagged value representation. Every runtime value carries a tag and exactly one payload:

- `SOK_NULL`: no payload.
- `SOK_BOOL`: boolean.
- `SOK_NUMBER`: numeric value; the initial native implementation uses IEEE-754 binary64.
- `SOK_OBJECT`: pointer to a heap object with a validated object-kind header.

Heap object kinds planned for the runtime:

- UTF-8 string (byte length plus owned byte buffer; embedded NUL is valid).
- List (ordered growable array of values).
- Dictionary (hash table with defined equality/hash behavior).
- Function (name, parameter metadata, code range, captured environment).
- Closure environment (parent link plus bindings).

Booleans are not numbers. Null, booleans, and numbers are immediate values and are never heap-freed. Strings, lists, dictionaries, functions, and environments are managed heap objects.

The C representation is private to the runtime. Public embedding APIs must use opaque handles or documented constructors/accessors rather than exposing internal struct layout.

**Implemented today:** tagged null/bool/number/object values and owned string objects. Other object kinds remain planned.

## 3. Memory management and ownership

The first collector is a non-moving, explicit mark-and-sweep collector. It currently manages string objects; graph traversal for lists, dictionaries, functions, and environments must be added when those object kinds exist.

The current implementation provides:

- A runtime-owned linked list of allocated objects and an object count.
- An explicit C root stack through `sok_root_push` and `sok_root_pop`.
- `sok_gc_collect`, which marks objects referenced by registered roots and sweeps unmarked objects.
- A full collection is requested explicitly; allocation does not yet trigger collection automatically.
- Root-stack capacity growth is checked for integer overflow and allocation failure.

Native code must push every managed value it needs to keep alive before a collection can run, then pop the corresponding roots when those values are no longer needed. Root scopes must be balanced. A value not registered as a root may be reclaimed by collection.

As new object kinds are added, marking must recursively traverse list elements, dictionary keys and values, function closure references, and environment parent/binding references. Active VM stacks, call frames, globals, module caches, temporary values, and host-registered values must be represented in the root set before automatic collection is enabled.

All managed allocations must go through runtime allocation helpers. Raw `malloc/free` for managed objects is prohibited. Generational or incremental collection is deferred until profiling justifies it.

## 4. Environments, bindings, and closures

A binding contains a value and a mutability flag. Assignment searches the current lexical environment and its parents. Assignment to an immutable binding is a runtime error.

A closure retains its lexical environment by a traced object reference. Returning from a function must not invalidate captured bindings. Each block/iteration scope follows the same observable lifetime and mutability rules as the reference interpreter.

Function calls initially use positional arguments only. Arity is checked before entering the function. Parameters are mutable local bindings, matching the reference interpreter. A function that reaches its end without `balikeun` returns `kosong`.

## 5. VM state and execution

The VM state consists of:

- Operand stack with checked capacity growth.
- Call-frame stack containing return instruction pointer, code/function identity, frame base, and lexical environment.
- Current instruction pointer and current source-map location.
- Global environment and module cache.
- Runtime error state and host output callback.

Every stack read/write and jump target is bounds-checked in debug builds; malformed bytecode must fail as a controlled bytecode error, never as memory corruption. Stack underflow, invalid opcodes, invalid constants, invalid call targets, and invalid jump targets are explicit errors.

The existing version-1 bytecode is an in-memory Python prototype, not a stable serialized binary ABI. Native bytecode must have an explicit encoding specification and version before files are persisted or exchanged. Do not reinterpret Python tuple instructions as a native binary format.

## 6. Core operation semantics

Native operations must match the reference interpreter and differential tests for:

- Arithmetic and comparison, including type errors and division/remainder edge cases.
- Truthiness and short-circuit behavior of `jeung` and `atawa`.
- Indexing and indexed mutation for lists and dictionaries; string indexing returns a character string.
- Ordered list iteration and string character iteration.
- Built-in function arity/type validation and error messages at the semantic level.
- Function calls, recursion, closures, and mutable captured bindings.

Dictionary equality and hashing must be consistent: equal keys must hash equally. Unsupported key types must produce a SOK runtime error rather than a native crash.

## 7. Errors and source maps

Runtime errors are structured data internally: error category, message, source identifier, line, and column. The CLI formats these as readable diagnostics with a source line and caret. The embedding API receives the structured error and does not need to parse terminal text.

Compiler-emitted source maps associate each executable instruction with a source span. Generated instructions without a direct source node may inherit the nearest meaningful source span, but diagnostics must never invent a line or column.

Native faults such as allocation failure, stack overflow, and malformed bytecode must be converted to controlled runtime/host errors where recovery is safe. Undefined behavior, segmentation faults, and silent fallback are unacceptable.

## 8. Module boundary

The native VM must eventually support the same `paké nama_modul` behavior as the reference interpreter:

- Resolve module files relative to the importing source file.
- Enforce the project root boundary after canonical path resolution, including symlinks.
- Cache by canonical path and make repeated imports idempotent.
- Detect circular imports and report the import chain.
- Reject conflicting exported names.
- Preserve module lexical environments for functions declared in modules.

Module loading is a host/runtime service with an injectable resolver for tests and embedding. The VM must not hard-code network access.

## 9. C API and embedding

Keep the initial API small and opaque:

- Create/destroy a runtime.
- Construct/read tagged values through documented functions.
- Register/unregister temporary managed-value roots.
- Request a full garbage-collection cycle and inspect object counts for diagnostics/tests.
- Compile or load a validated program through a separate compiler interface.
- Execute a program with an output callback and execution limits.
- Read structured runtime errors.

No arbitrary native function pointer should be callable from SOK source by default. Host functions must be explicitly registered with declared arity and value-conversion rules.

## 10. Portability, safety, and limits

Target ISO C11. Isolate platform-specific file/path handling behind a small portability layer. Check integer overflow before allocation-size calculations and capacity growth. Enforce configurable limits for operand stack, call depth, source size, collection size, and execution steps.

The runtime must not assume that UTF-8 byte length equals character count. String indexing and iteration must follow the language's documented character model; the native implementation must be tested against the Python reference before claiming parity.

## 11. Required acceptance gates

Do not call the native runtime usable until all gates pass:

1. C compiler warnings enabled at a strict level; sanitizer builds pass where available.
2. Unit tests cover value tags, object allocation, GC roots, cyclic structures, dictionary behavior, and frame/closure lifetime.
3. The shared interpreter/VM conformance corpus runs unchanged against the native runtime or through a documented adapter.
4. Error tests validate category and source location, not merely process exit.
5. Stress tests cover recursion limits, large collections, repeated module imports, and GC during nested calls.
6. Cross-platform CI builds and runs the native test suite.
7. Benchmarks compare equivalent workloads and disclose compiler flags, hardware, and methodology.

The current string-only collector does not satisfy these acceptance gates.

## 12. Implementation sequence

1. Freeze the semantic contract and identify any mismatch with the reference interpreter.
2. Implement tagged values and object allocation/destruction. **Initial C11 value and string layer implemented.**
3. Implement explicit root tracking and a string-only mark/sweep collector. **Initial implementation and unit tests added; collection is manual.**
4. Add list/dictionary objects and recursive object-graph marking.
5. Add environments, bindings, closures, and call frames.
6. Implement a validated instruction representation and execution loop.
7. Add source maps, errors, built-ins, and module loading.
8. Run differential conformance and sanitizer suites.
9. Benchmark only after correctness gates pass.

The Python interpreter remains the reference implementation until the native runtime has demonstrated semantic parity.
