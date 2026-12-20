# SOK Native Runtime Contract

**Status:** implementation contract; implementation boundaries are stated explicitly.
**Target:** SOK 0.5 native runtime, initially C11.

## Runtime values and objects
Values are tagged as null, boolean, binary64 number, or managed object. Implemented heap objects are owned UTF-8 byte strings (embedded NUL supported) and mutable ordered lists. Lists store arbitrary tagged values and can reference other lists or strings.

Dictionaries, functions, and closure environments remain planned. Booleans are not numbers. Immediate values are not heap allocated.

## Memory management
The non-moving mark-and-sweep collector currently traces string and list objects. The runtime owns a linked list of heap objects and an explicit root stack. Native callers must register every managed value that must survive a collection.

List marking follows each element recursively. The mark bit terminates cycles, including self-referential lists. List backing arrays are released when their owning list is swept. Collection is explicit; allocation does not yet trigger collection automatically.

The current recursive graph traversal is suitable for this initial implementation but deep adversarial graphs may exhaust the C call stack. An iterative mark worklist and configurable graph-depth/stress tests are required before production use.

## Native VM contract
The future VM requires checked operand and call-frame stacks, source maps, structured errors, validated bytecode, and explicit roots for stacks, frames, globals, module caches, and temporaries. The existing Python bytecode prototype is not a serialized native bytecode ABI.

## Safety and acceptance gates
Use strict ISO C11 warnings and sanitizers. Check allocation-size arithmetic and capacity growth. Before claiming native runtime readiness, add dictionary graph tracing, closure/frame lifetime tests, differential conformance, malformed-bytecode tests, stress tests, and cross-platform CI.

The Python interpreter remains the semantic reference. This implementation does not yet provide a native VM, standalone native executable, self-hosting compiler, or direct hardware/AI control.

## Implementation sequence
1. Tagged values and owned strings: implemented.
2. Explicit roots and string mark/sweep: implemented.
3. Mutable list API and recursive graph tracing: initial implementation added.
4. Dictionary objects and key/value graph tracing: planned.
5. Environments, closures, native VM, diagnostics, and conformance: planned.
