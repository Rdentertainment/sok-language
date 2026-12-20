# SOK Native Runtime Contract

**Status:** experimental C11 implementation contract and capability boundary.  
**Reference implementation:** Python interpreter and Python bytecode VM.  
**Native entry point:** `sok run [--stdlib DIR] <file.sok>` (build from `runtime/native`).

The native runtime is a real standalone execution path and does not require Python at runtime. It is not yet feature-equivalent to the Python reference implementation and is not self-hosting.

## Implemented pipeline

The native execution pipeline currently contains:
1. UTF-8 byte-oriented source lexer with token offsets and line/column locations.
2. Recursive-descent parser and owned AST.
3. AST-to-bytecode compiler targeting the native version-1 in-memory bytecode representation.
4. Bytecode validation before execution.
5. Stack-based native VM and standalone command-line runner.
6. Native disk module loader connected to the VM import callback.

The native language path supports literals, variable declarations and assignment, arithmetic/comparison/logical expressions, output, `mun` / `lain` conditionals, `salila` loops, `keur` iteration over lists and strings, functions, positional arguments, closures, `balikeun`, list/dictionary literals, indexing, indexed assignment, implemented native built-ins, and local `paké` imports.

## Native module loader

The native CLI resolves a module name as a sibling `.sok` file relative to the source file currently performing the import. Module names are restricted to ASCII identifiers. The entry-point source directory is the canonical project root; canonicalized module paths must remain inside that root, including after symlink resolution.

A successfully executed module is cached by canonical path. An active-loading stack detects circular imports. Each module executes in its own lexical environment whose parent is the shared global environment. Module-local bindings are exported into the importing environment while preserving binding identity and mutability. Conflicting local names reject the import atomically rather than partially overwriting the destination.

This is local source-module loading, not package management. The native CLI accepts an optional `--stdlib DIR` search root. It checks the importing source file's directory first, then the configured standard-library root. Standard-library modules may import sibling modules from that same root. The standard-library root is canonicalized and every resolved standard-library file must remain inside it after symlink resolution. Project modules remain confined to the entry-point project root. The option is explicit; there is no ambient global search path. The repository's initial pure-SOK library lives in `stdlib/`; `matematika.sok` imports shared aggregation logic from `dasar.sok`. The CLI still has no package registry, dependency resolver, automatic installation, or manifest/version model. Module code executes when imported. Imported module functions retain their owning bytecode image so calls can safely cross between separately compiled module programs.

## Initial standard library

The repository currently ships an experimental pure-SOK `stdlib/` source directory:
- `dasar.sok`: collection aggregation helpers.
- `matematika.sok`: basic mathematical helpers built on SOK functions and core built-ins.
- `teks.sok`: text joining helpers with explicit separators and value conversion.
- `koleksi.sok`: list copying, reversal, and concatenation helpers.

Use `sok run --stdlib stdlib examples/stdlib_demo.sok` from the repository root. The directory is source code, not a separately installed or versioned package. The native runtime does not silently discover it; callers must pass the path explicitly.

## Runtime values and objects

Values are tagged as null, boolean, binary64 number, or managed object. Implemented heap objects include owned byte strings (embedded NUL supported), mutable ordered lists, mutable dictionaries, lexical environments and native closure records.

Lists store arbitrary tagged values. Native dictionaries currently accept **string keys only** and use byte-exact key comparison. This is narrower than the Python reference runtime, which permits broader hashable dictionary keys.

Numeric values use C `double`; Python arbitrary-precision integer semantics are not reproduced. Native string length/index operations use UTF-8 code points in the implemented paths, but complete Unicode normalization, identifier-category validation and Unicode case mapping are not implemented.

## Memory management

The non-moving mark-and-sweep collector traces managed objects. The runtime owns a linked list of heap objects and an explicit root stack. Native callers must register every managed value that must survive a collection.

Graph traversal uses an intrusive gray worklist stored temporarily in each object, avoiding recursive C-stack traversal and auxiliary worklist allocation. Lists mark their elements; dictionaries mark occupied keys and values; environments mark parents and bindings; closures mark captured lexical environments. Mark bits terminate cycles, including self-referential and cross-referenced collections.

Collection is explicit; allocation does not yet trigger collection automatically. Deep-graph stress coverage includes a 20,000-edge nested-list test. Additional adversarial stress testing, configurable heap limits and allocation-failure testing remain hardening work.

## Lexical environments and closures

Native environments form parent-linked lexical scopes. Definitions write to the current scope, lookup searches the current scope and parents, and assignment updates the nearest existing mutable binding without implicitly creating a name.

A native closure retains its defining lexical environment by reference. Function calls use native call-frame state, parameter binding and bounded call depth. Closure and frame lifetime behavior must continue to be tested under GC and error unwinding.

## Bytecode and compatibility

The native bytecode representation is an in-memory implementation format, not a frozen serialized ABI. Do not persist or exchange bytecode across runtime versions unless a separately versioned serialization contract is introduced.

The validator checks supported instruction forms and structural references before execution. Malformed-program testing must continue to cover operand types, stack effects, branch targets, function prototype ranges, argument counts and collection bounds.

The Python interpreter remains the semantic reference. Known native differences include:
- Numeric values use binary64/C `double`, not Python arbitrary-precision integers.
- Dictionary keys are string-only.
- Dictionary values currently have abbreviated CLI display.
- Some built-ins have narrower Unicode, formatting, empty-separator or error semantics than Python.
- UTF-8 handling is implemented for supported paths but is not a claim of complete Unicode language conformance.

Consult `NATIVE_VM_COMPATIBILITY.md` and the README for the current feature inventory. Update those documents whenever implementation behavior changes.

## Safety and acceptance gates

- Compile as strict ISO C11 with warnings treated as errors.
- Run AddressSanitizer and UndefinedBehaviorSanitizer in CI.
- Check allocation-size arithmetic, capacity growth, stack bounds and call depth.
- Root all managed values across any operation that can collect.
- Reject unsupported bytecode and language features explicitly; never silently skip them.
- Preserve useful source locations and distinguish compile-time from runtime failures.
- Use differential tests against the Python reference before claiming semantic parity.

## Non-goals of the current milestone

The current native runtime does not provide self-hosting, a frozen portable bytecode file format, full Python semantic compatibility, complete Unicode conformance, a package manager, or direct AI/robotics/hardware control. Those require separate designs, implementations and tests.
