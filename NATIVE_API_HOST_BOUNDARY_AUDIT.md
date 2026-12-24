# Native API and Host-Boundary Audit

Date: 2026-12-24  
Baseline: `main` commit `6e6638b2bd761dba54510e2be5df58ba69f1c495`.

Status: source inventory plus approved migration-boundary decision. No ABI or runtime behavior changes until implementation PRs are reviewed and merged; release contract and Gate B1 remain unchanged.

## Classification rule

A C API is not a host service merely because it is declared in a C header. Classify by responsibility:
- **Language implementation:** SOK semantics, compiler, validation, VM, module policy and diagnostics; ultimately move to SOK.
- **Host/platform service:** OS/process boundary such as binary file access, path metadata/canonicalization, console writes, process status and (if necessary) raw allocation.
- **Bootstrap adapter:** temporary translation between SOK values/descriptors and native C structures.
- **Build/test tooling:** compiler, Make, shell/Python test helpers and package tooling; distinguish these from runtime requirements.

## Public native API inventory

| Header / API family | Representative functions | Classification | Migration destination |
|---|---|---|---|
| `sok_lexer.h` | `sok_lex`, token names, token-array destroy | Language implementation | SOK lexer |
| `sok_parser.h` | `sok_parse`, AST destroy/kind names | Language implementation | SOK parser |
| `sok_compiler.h` | `sok_compile_native`, native program access/destroy | Language implementation | SOK compiler pipeline |
| `sok_bytecode.h` validator | `sok_bytecode_validate` | Language/format semantics | SOK verifier |
| `sok_bytecode.h` image API | image new/retain/release/program access | Runtime memory/ownership | SOK image/value model |
| `sok_bytecode.h` codec | `sok_bytecode_encode/decode` | Format implementation | SOKBC codec in SOK |
| `sok_value.h` values/collections | scalar constructors, strings, lists, dictionaries | Language runtime | SOK value and collection model |
| `sok_value.h` environments | bindings, mutability, lexical parent, imports | Language semantics/runtime | SOK environment/binding model |
| `sok_value.h` closures/GC | closure API, roots, collection | Runtime implementation | SOK closures and memory manager |
| `sok_vm.h` execution | `sok_vm_execute*` | Language execution semantics | SOK VM |
| `sok_vm.h` callbacks | output/import callbacks | Host integration boundary | Keep narrow callback ABI; policy moves to SOK |
| `sok_vm_loader.h` source environment | bind source text/lines | Language runtime convenience | SOK runtime/module layer |
| `sok_vm_loader.h` file execution | `sok_vm_run_bytecode_file*` | Mixed OS I/O + module policy + VM orchestration | Split host file/path calls from SOK module loader |
| `sok_compiler_descriptor.h` | descriptor-to-native-bytecode conversion | Bootstrap adapter | Remove after SOK can construct/serialize its own bytecode |

These are native C interfaces. They do not imply equivalent operations are exposed as SOK builtins.

## Native source-module inventory

| Source | Current responsibility | Classification | Intended migration |
|---|---|---|---|
| `sok_lexer.c` | Tokenization, number/string escapes, token storage | Language implementation | Entire lexer logic |
| `sok_parser.c` | Grammar, AST construction, parse errors | Language implementation | Entire parser logic |
| `sok_compiler.c` | AST-to-bytecode compilation | Language implementation | Compiler passes/code generation |
| `sok_compiler_descriptor.c` | Traverses SOK descriptor values and allocates C tables | Bootstrap adapter + data conversion | Replace with SOK-owned bytecode data |
| `sok_bytecode.c` | Opcode/operand/prototype/source-map validation and image ownership | Format semantics + memory ownership | SOK validator/image model |
| `sok_bytecode_io.c` | v2 encoding/decoding, endian packing, bounds checks | Format implementation | Entire codec algorithm |
| `sok_value.c` | Values, collections, environments, closures, roots, GC | Language runtime | SOK runtime/memory manager |
| `sok_vm.c` | Opcode dispatch, stack, scopes, calls, arithmetic, indexing, imports | Language execution semantics | Entire VM |
| `sok_vm_loader.c` | File reading, decoding, module cache/execution/import | Mixed host I/O + language policy | Host file service; SOK module policy/cache |
| `sok_main.c` | CLI, source read, compile, formatting, module/path policy, process status | Mixed host/process services + tool policy | SOK CLI/orchestration; thin platform shim |
| `sok_vm_main.c`, `sok_compile_vm_main.c` | Executable entry/setup | Process boundary + tool policy | Thin entry shim |

## Host services observed

| Capability | Current C mechanisms | Boundary treatment |
|---|---|---|
| Binary file I/O | `fopen`, `fread`, `fwrite`, `fclose`, `fseek`, `ftell` | Narrow binary-safe open/read/write/close API |
| Path and working directory | `realpath`, path strings, cwd helpers | Host path primitives; SOK owns module search/confinement policy |
| File metadata | `stat`, `S_ISREG`, `S_ISDIR` | Host metadata query; SOK decides policy |
| Console output | `stdout/stderr`, `printf/fprintf/fwrite` | Exact byte-slice write; SOK formats diagnostics |
| Process status | `main` return | Minimal exit-status boundary |
| Memory allocation | `malloc/calloc/realloc/free` | Optional raw allocator; SOK owns object layout/GC policy |
| Decimal parsing locale | GNU `newlocale/strtod_l/freelocale` | Current C detail; replace with specified SOK parser or explicitly documented platform primitive |

The host ABI must not expose high-level operations such as compile source, validate bytecode, load a SOK module, or serialize SOKBC. Those are migration targets, not host services.

## C-side policy that must move to SOK

The current CLI/module code performs more than OS calls:
- chooses source vs precompiled execution paths;
- invokes lex/parse/compile;
- formats values and diagnostics;
- validates module identifiers;
- searches local and standard-library module roots;
- prefers `.sokbc` and optionally falls back to `.sok`;
- enforces canonicalized project/stdlib roots;
- detects cyclic imports and caches module environments;
- merges imported bindings and reports conflicts;
- selects process exit codes.

The OS-facing operations used to implement these rules can remain in a narrow host adapter. The rules themselves should not.

## Approved minimal host capability for the first codec milestone

For the first codec milestone, only the following narrow capability is approved:

1. A dedicated raw byte-buffer object with bounded append, indexed read, explicit length and clone; maximum 64 MiB.
2. Whole-file bounded binary read and atomic-replacement write; maximum 64 MiB.
3. Stable structured error categories, including allocation failure and I/O errors.

This does **not** approve the broader path, directory, console, process, or generic allocator API listed elsewhere in this audit. Those capabilities require separate scoped designs when a later SOK-owned CLI/module-loader milestone needs them.

Avoid a generic C-function escape hatch and avoid a C function that accepts a compiler descriptor and returns SOKBC bytes. Either would preserve the dependency being removed.

## Migration order

1. Preserve Gate B1 and the C runtime as trusted substrate.
2. Freeze valid golden and malformed/truncated SOKBC v2 fixtures.
3. Implement the now-approved minimal byte-buffer and binary-file host contract in small, separately tested PRs.
4. Implement byte packing, codec validation, encoder and decoder in SOK.
5. Prove byte-for-byte encoder parity, decoder rejection parity and cross-process C↔SOK compatibility.
6. Move module policy and CLI orchestration to SOK.
7. Implement SOK values, collections, environments, closures, GC and VM incrementally.
8. Remove C implementation modules only after equivalent conformance and clean-environment bootstrap proof.

## Explicit non-claims

- Native runtime is not self-hosted.
- This audit does not expand Gate B1 or imply Gate B2 passed.
- A SOK wrapper around C logic does not count as a SOK implementation.
- OS syscall/platform ABI is an acceptable host boundary.
- Stable Python v0.1.0 guarantees remain separate from experimental native migration.
