# SOK Implementation and Stability Matrix

**Baseline:** repository state after the 2026-12-23 Gate B1 acceptance and SOKBC v2 provenance correction.  
**Language contract:** the Python reference interpreter and root `SPECIFICATION.md`.  
**Release status:** pre-1.0; no feature in this matrix is a v1.0 stability promise.

This matrix distinguishes language semantics from execution-target capabilities. "Reference-supported" means implemented by the Python interpreter and described by the current specification. It does not mean the language contract is frozen. "Experimental" means the target exists but its feature coverage or compatibility is not a stable guarantee.

## Execution-target overview

| Target | Status | Role |
|---|---|---|
| Python reference interpreter | **Reference-supported; pre-1.0** | Semantic authority and broadest language implementation |
| Python bytecode compiler and VM | **Experimental subset** | Compiles and runs supported source constructs through an in-memory stack VM |
| Native C11 runtime | **Experimental subset** | Standalone source execution through its own lexer, parser, compiler, validator, and VM |
| Native serialized bytecode VM (`sok-vm`) | **Experimental** | Executes validated `.sokbc` images; does not compile source |
| SOK compiler bootstrap (`sok-compile-vm`) | **Self-hosting within the owner-approved frozen Gate B1 subset; experimental outside it** | Six isolated rebuild stages rebuild the complete nine-file SOK-written compiler source tree; native C11 VM/codec, CLI orchestration, and descriptor adaptation remain trusted host services |

## Feature matrix

| Feature area | Python reference interpreter | Python bytecode VM | Native C11 runtime |
|---|---|---|---|
| Source lexer and parser | Reference implementation for the specified language | Uses the Python-hosted compiler; unsupported constructs fail during compilation | Independent native lexer/parser; only its documented subset is implemented |
| Literals and core values | Numbers, strings, booleans, `kosong`, lists, dictionaries, functions | Supports literals and the listed collection/function forms | Supports literals, tagged values, lists, dictionaries, and functions within native limits |
| Numeric semantics | Python integer and floating-point representation | Python-hosted VM values; differential-tested for the documented subset | C `double` / binary64; not Python arbitrary-precision integer semantics |
| Strings and Unicode | Python string behavior in the reference implementation | Uses Python-hosted runtime values for supported operations | UTF-8 support for implemented paths; not complete Unicode conformance |
| Bindings and scope | Immutable `tetep`, mutable `robah`, lexical block scope | Declarations, assignment, scopes, and lexical closures are supported | Parent-linked lexical environments, mutable/immutable bindings, and closures are implemented |
| Conditions and loops | `mun`/`lain`, `salila`, and `keur` over lists/strings | `mun`/`lain`, `salila`, and `keur` are in the supported subset | `mun`/`lain`, `salila`, and `keur` over lists/strings are documented |
| Functions and closures | Positional parameters, return, recursion, lexical closures | User functions, positional parameters, return, recursion, and lexical closures | Functions, positional arguments, return, recursion/closures in the implemented native path |
| Lists and indexing | Mutable ordered lists; zero-based indexing and indexed assignment | List literals, nested indexing, and indexed assignment | Mutable lists, indexing, and indexed assignment |
| Dictionaries | Mutable mappings with hashable keys | Dictionary literals, nested indexing, and indexed assignment | Mutable dictionaries with string, numeric, and boolean scalar keys; object keys remain unsupported |
| Built-ins | Full built-in set listed in the language reference | Built-in call instructions exist; do not assume parity for every built-in edge case | Includes `nilai`; `konci`/`nilai` preserve native insertion order for supported keys; selected built-in behavior differs |
| Local source modules | `paké`, caching, cycle detection, collision rejection, and project-root confinement | Module loading is not part of the documented bytecode subset | Local `paké` loader, cache, cycle detection, collision rejection, and project/stdlib root confinement |
| Standard library | Core utilities are built-ins; pure-SOK modules are not a stable Python package | No stable separately installed standard-library package is declared | Experimental repository `stdlib/`; load explicitly with `--stdlib DIR` |
| Interactive REPL | Supported by `sok` and `python -m sok` | Not provided as a bytecode-VM REPL | Not declared as a native runtime feature |
| Formatter | `sok format`, `--check`, and `--stdout` | Not provided by the bytecode VM | Not provided by the native VM |
| Language server | Initial LSP: diagnostics, keyword/builtin completion, hover | Not provided by the bytecode VM | Not provided by the native VM |
| Serialized bytecode | Python VM format v1 is in-memory, not the native `.sokbc` ABI | In-memory format v1 | Native `.sokbc` container format v2; `sok-vm` runs images without source compilation |
| Conformance evidence | Language-level conformance suite is authoritative | Differential tests cover documented arithmetic, control flow, collections, built-ins, functions, recursion, and closures | Native conformance and differential tests cover selected behaviors; full parity is not established |

## Compatibility boundaries that matter

1. **Python is the semantic authority.** When a target differs, the Python reference behavior and `SPECIFICATION.md` define the current language contract.
2. **The native runtime is not a drop-in equivalent.** It uses binary64 numbers, supports string/numeric/boolean dictionary keys but not object keys, and has incomplete Unicode and selected built-in compatibility.
3. **The bytecode versions are separate.** Python bytecode in-memory format v1 and native serialized `.sokbc` format v2 are different formats.
4. **Module loading is target-specific.** The Python reference loader and native loader have documented local-file behavior. The Python bytecode VM's documented feature subset does not claim source-module loading.
5. **The pure-SOK standard library is experimental.** It is repository source code for the native CLI, selected explicitly with `--stdlib`; it is not automatically installed or versioned.
6. **Gate B1 passed for a bounded compiler subset on 2026-12-23.** The SOK-written compiler rebuilds its complete nine-file source tree through the accepted six-stage bootstrap and frozen differential corpus. This is a scoped self-hosting claim for the compiler only: the native C11 VM, codec, CLI orchestration, and descriptor adaptation remain trusted host services. It does not establish full language parity or a self-hosted runtime.

## Stability vocabulary

- **Reference-supported (pre-1.0):** behavior implemented by the Python interpreter and described in `SPECIFICATION.md`; breaking changes remain possible.
- **Experimental:** implementation exists, but coverage, compatibility, or distribution is not guaranteed as a stable contract.
- **Not provided / not documented:** no supported capability is claimed for that target in the current release scope.
- **Planned:** not used in this matrix unless a concrete plan is recorded elsewhere.

There is currently no frozen SOK 1.0 feature set. A feature may be called stable only after its semantics, target support, tests, compatibility policy, and release documentation have been accepted together.

## Further reading

- [English language reference](language-reference.md)
- [English standard-library reference](standard-library.md)
- [Native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Native VM compatibility inventory](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Release readiness gates](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
