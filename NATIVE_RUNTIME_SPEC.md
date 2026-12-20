# SOK Native Runtime Contract

**Status:** implementation contract; implementation boundaries are stated explicitly.
**Target:** SOK 0.5 native runtime, initially C11.

## Runtime values and objects
Values are tagged as null, boolean, binary64 number, or managed object. Implemented heap objects are owned byte strings (embedded NUL supported), mutable ordered lists, mutable dictionaries, lexical environments, and native closure records. Lists store arbitrary tagged values. Native dictionaries currently accept **string keys only**, compare keys by byte length and contents, and use an open-addressed hash table with linear probing. This restriction is deliberate; non-string key semantics are not yet part of the native API.

## Memory management
The non-moving mark-and-sweep collector traces string, list, and dictionary objects. The runtime owns a linked list of heap objects and an explicit root stack. Native callers must register every managed value that must survive a collection. Graph traversal uses an intrusive gray worklist stored temporarily in each object, so collection requires no auxiliary allocation and does not recurse through the C call stack.

List marking follows each element. Dictionary marking follows both every occupied key and its value. Environment marking follows its parent environment and private bindings dictionary. Closure marking follows its captured lexical environment. Mark bits terminate cycles, including list/dictionary cross-references and self-referential dictionaries. List and dictionary backing storage is released when its owning object is swept. Collection is explicit; allocation does not yet trigger collection automatically. A 20,000-edge nested-list stress test verifies that deep graphs remain traceable without recursive stack growth.

Deep graph traversal is iterative and uses an intrusive worklist, avoiding C call-stack exhaustion and worklist-allocation failure. Additional adversarial stress testing and configurable heap limits remain future hardening work.

## Lexical environments
Native environments form parent-linked lexical scopes. `sok_environment_define` writes to the current scope, `sok_environment_get` searches the current scope then parents, and `sok_environment_assign` updates the nearest existing binding without implicitly creating a name. Binding names use byte-exact string-key semantics. A child environment keeps its parent and bindings alive through GC tracing.

## Native closures
A native closure stores an opaque function/prototype ID and a strong reference to its defining lexical environment. The environment is shared rather than copied, so reads observe subsequent assignments to captured bindings. Closure tracing marks the captured environment, which in turn retains its parent chain, binding dictionaries, names, and values. The current API exposes closure identity and its captured environment; it does not execute functions, encode bytecode, or implement stack-slot upvalue closing. A future VM may add optimized upvalue cells without changing the observable shared-binding semantics.

## Native VM contract
The future VM requires checked operand and call-frame stacks, source maps, structured errors, validated bytecode, and explicit roots for stacks, frames, globals, module caches, and temporaries. The existing Python bytecode prototype is not a serialized native bytecode ABI.

## Safety and acceptance gates
Use strict ISO C11 warnings and sanitizers. Check allocation-size arithmetic and capacity growth. Before claiming native VM readiness, add closure/frame lifetime tests, bytecode validation, differential conformance, malformed-bytecode tests, stress tests, and cross-platform CI.

The Python interpreter remains the semantic reference. This implementation does not yet provide a native VM, standalone native executable, self-hosting compiler, or direct hardware/AI control.

## Implementation sequence
1. Tagged values and owned strings: implemented.
2. Explicit roots and string mark/sweep: implemented.
3. Mutable list API and object-graph tracing: initial implementation added.
4. String-key dictionary objects and key/value graph tracing: initial implementation added.
5. Iterative GC worklist and deep-graph stress test: implemented.
6. Parent-linked native lexical environments with define/get/assign: implemented.
7. Native closures retaining shared lexical environments: implemented.
8. Native VM schema, validator, diagnostics, execution, and conformance: planned; see `NATIVE_VM_COMPATIBILITY.md`.
