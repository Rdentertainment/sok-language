# SOK compiler components

This directory contains compiler components implemented in SOK itself.

## Current components

- `lexer.sok`: first bounded SOK-written tokenizer. It returns structured token records and an error value.
- `parser.sok`: recursive-descent expression and statement parser. It supports literals, operators, calls, indexing, list/dictionary literals, declarations, output, return, variable and indexed assignment, function declarations with parameters, conditionals, while/for loops, and nested blocks. AST nodes use named dictionary fields.
- `semantic.sok`: initial semantic analyzer for lexical name lookup, duplicate declarations, immutable bindings, mutable function parameters, immutable loop variables, and `balikeun` placement. It returns structured diagnostics as data.
- `bytecode.sok`: initial symbolic bytecode generator for literals, variables, unary/binary operators, short-circuit boolean operators, collections, indexing, calls, declarations, assignments, output, expression statements, returns, `mun` branches, `salila` loops, and `keur ... dina` iteration.

Run the smoke fixtures from the repository root:

```sh
make -C runtime/native
runtime/native/build/sok run --stdlib compiler examples/self_hosting_lexer.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_parser.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_statements.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_semantic.sok
runtime/native/build/sok run --stdlib compiler examples/self_hosting_bytecode.sok
```

The native CLI test suite runs the compiler-component fixtures through `make -C runtime/native test`.

## Multi-generation compiler fixed-point test

The native test suite runs `tools/test_compiler_module_bootstrap.sh` as a six-stage bootstrap check. Stage 1 creates trusted native-host seed artifacts; stages 2–6 are five successive SOK-built generations. Each generation builds the complete compiler source inventory:

- Stage 2 imports only stage-1 seed modules.
- Stage 3 imports only stage-2 module artifacts.
- Stage 4 imports only stage-3 module artifacts.
- Stage 5 uses the stage-4 bootstrapped compiler and imports only stage-4 module artifacts.
- Stage 6 uses the stage-5 bootstrapped compiler and imports only stage-5 module artifacts, requiring the compiler produced by the previous generation to rebuild the complete compiler source tree again.

Every top-level `.sok` compiler source, including `compile_native.sok`, must be present in the explicit inventory and is rebuilt at every generation. The test compares each module artifact across generations and writes a deterministic provenance manifest containing the source commit, source hashes across stages 1–6, SOKBC format version, SHA-256 identity of the exact native runtime executable, and runtime boundary. CI retains the manifest as an artifact.

The test executes the Stage 6 compiler against a normal source fixture, then runs the result in a fresh VM process. It runs the frozen differential suites through the Stage 6 driver: 15 positive and five negative compiler fixtures, 18 lexer fixtures, 13 expression-parser fixtures, and 10 statement-parser fixtures. Stage 2–6 rebuild all nine compiler source files and compare every corresponding bytecode artifact. The native VM/codec execute and serialize the SOK-produced compiler descriptor; bytecode-only loading prevents C-host source compilation from being used after the trusted Stage 1 seed. Gate B1 was accepted as PASS on 2026-12-23 for this owner-approved bounded compiler subset. The manifest reports `self_hosting: true` for the SOK-written compiler only; the native VM/runtime remains C11 and the result does not claim full SOK language parity.

## Parser boundaries

- `parse(source)` still parses one expression. `parse_program(source)` parses a program containing declarations, output, return, variable and indexed assignment, expression statements, imports, functions, conditionals, loops, and brace-delimited nested blocks.
- Indexed assignment is implemented in the SOK parser and symbolic bytecode generator; its coverage is bounded by the statement-parser and compiler differential fixtures.
- AST dictionary schema is an initial SOK-native representation, not yet identical to the Python reference Node dataclass.
- Native-runtime CI compares the expression AST from `parse(source)` and the statement/block AST from `parse_program(source)` against the Python reference parser. The statement suite covers imports, declarations, output, returns, assignments, indexed assignments, conditionals, loops, functions, nested blocks, and source locations. This is fixture-based coverage of the listed constructs, not proof of complete grammar or semantic parity.
- Syntax errors are returned as data (`error.message`, `error.line`, `error.column`).
- Differential tests remain bounded to their explicit fixtures; unsupported syntax, error-message wording, and full semantic equivalence are not implied.

## Semantic analyzer boundaries

- The analyzer consumes the dictionary-shaped AST returned by `parse_program(source)`.
- It checks lexical bindings and selected static errors; it does not infer expression types, validate call arity, or prove that every control-flow path returns.
- Imported compiler symbols are resolved through `module_interfaces.sok`. The generated interface table is derived from top-level `fungsi` declarations in compiler modules; regenerate it with `python tools/generate_compiler_interfaces.py` and validate it with `python tools/generate_compiler_interfaces.py --check`. This removes the hand-maintained function-name list, but module discovery is still bounded to the compiler modules listed by the generator; it is not yet general dynamic export discovery for arbitrary project modules.
- Its scope rules follow the current interpreter for top-level declarations, function parameters, branch/loop bodies, and immutable iteration variables.
- It is an initial bootstrap stage, not yet a replacement for runtime checks or the Python reference semantics.

## Bytecode generator boundaries

- `compile(ast)` consumes the dictionary AST and returns a version-1 symbolic instruction list plus a constant pool. Import statements emit `IMPORT` with the module name as a string operand; the verifier checks that operand and native lowering interns it into the constant pool.
- Conditional and loop instructions now follow the native VM contract: `JUMP_IF_FALSE` consumes its condition; `ITER_START` initializes iteration; `ITER_NEXT` binds the next item and stores its exit target in operand `b`.
- `ENTER_SCOPE` / `EXIT_SCOPE` preserve lexical scope boundaries for branches and loop bodies.
- Function declarations emit `MAKE_FUNCTION` and prototype metadata with parameter names and contiguous instruction ranges. Function bodies are emitted after the main program's `HALT`.
- Every emitted symbolic instruction carries the originating AST node's line and column. Instructions emitted after recursive expression traversal may inherit the last visited child node's location; the terminal `HALT` remains at 0, 0.
- The generator does not automatically run semantic analysis; callers should analyze the AST before code generation.

## Lexer boundaries

- Identifier classification supports ASCII letters, digits, underscore, and the character `é` needed for the reserved keyword `paké`. It does not yet implement Unicode XID_Start/XID_Continue.
- Number conversion uses the current `kana_angka` builtin, so it inherits the runtime's numeric representation and range.
- Token errors are returned as data rather than thrown exceptions.
- This lexer is a first bootstrap component, not yet a drop-in replacement for either existing lexer. Differential coverage and broader Unicode/error parity are required before claiming compatibility.

The bootstrap architecture and acceptance gates are defined in [SELF_HOSTING_BOOTSTRAP.md](../SELF_HOSTING_BOOTSTRAP.md).


## Symbolic bytecode verifier boundaries

- `verifier.sok` validates version 1, supported symbolic opcodes, constant-pool references, exact operand types and shapes, name operands, and control-flow regions. Its optional `prototypes` table carries function names, parameter names, and instruction ranges; each function is analyzed independently, and jumps cannot cross region boundaries.
- A reachable-instruction worklist propagates operand-stack depth, lexical-scope depth, and active-iterator depth through conditional/unconditional branches and loop edges. It rejects stack underflow, inconsistent merge states, unbalanced scope exits, invalid iterator transitions, and terminal states with live stack/scope/iterator state.
- The analysis covers the version-1 symbolic IR main entry point and each emitted function prototype region. Serialized native bytecode validation remains future work.
- The verifier consumes the symbolic IR returned by `compile(ast)`; it does not yet validate a serialized native bytecode image.


## Native ABI lowering boundaries

- `native.sok` lowers verified symbolic IR into the native C ABI's structured descriptor: numeric opcode IDs, typed constants, interned string references, and prototype constant indices.
- The descriptor is still an in-memory SOK dictionary/list structure. It includes one `source_map` record per instruction and copies line/column coordinates from the symbolic instruction. The regular `lower(program)` entry point leaves source text null; `lower_with_source(program, source_lines)` fills it during descriptor construction. Instructions emitted after recursive expression traversal may inherit the last visited child node's location; terminal `HALT` uses 0, 0.
- The native C runtime now has a version-2 byte-buffer encoder/decoder documented in `runtime/native/BYTECODE_FORMAT.md`. The decoder creates a validated, deep-copied bytecode image.
- `compiler/compile_native.sok` runs the source-aware SOK-written end-to-end pipeline using source text and a 1-based source-line table injected by the native CLI. The pipeline passes that table into `lower_with_source`, which fills each source-map entry's `source_line` during lowering. `sok compile-native --compiler compiler input.sok output.sokbc` converts its descriptor into `SokBytecodeProgram`, validates/encodes it with the native C codec, and writes SOKBC v2. The resulting file can be executed in a separate process with `sok run-bytecode output.sokbc`.
- When bytecode execution fails at an instruction with a complete source-map entry, `sok run-bytecode` reports the source line and column, prints the original source line, and places a caret below the recorded column. Bytecode without source text retains the instruction-offset-only diagnostic.
- The CLI bridge is C orchestration around SOK-written parsing, semantic analysis, symbolic code generation, verification, and lowering. The CLI and binary codec are still native C; this is not yet a fully self-hosted compiler or a replacement for the Python development toolchain.
- The current pipeline supports only syntax and runtime operations implemented by all SOK compiler stages and the native VM. Imported module names are emitted into bytecode and `run-bytecode` resolves them at runtime from the bytecode file's directory or an optional `--stdlib` directory. Imported module exports are not yet resolved by the SOK semantic analyzer, and imported modules are not bundled into the bytecode output.


## Native compilation CLI

From the repository root after building the native runtime:

```sh
make -C runtime/native
runtime/native/build/sok compile-native --compiler compiler tests/fixtures/cli_smoke.sok build/cli_smoke.sokbc
runtime/native/build/sok run-bytecode build/cli_smoke.sokbc
# For bytecode that imports standard-library modules:
runtime/native/build/sok run-bytecode --stdlib stdlib build/cli_smoke.sokbc
```

The compiler directory must contain `compile_native.sok` and the SOK-written compiler modules. The source is parsed and compiled by `pipeline.sok`; C only hosts that pipeline, converts its validated descriptor to the native ABI structure, and invokes the SOKBC v2 encoder.


## Compiler module bootstrap smoke test

The native runtime test suite compiles each SOK-written compiler module to a separate SOKBC v2 file and executes each result in a fresh VM process. The test covers `lexer`, `parser`, `semantic`, `verifier`, `bytecode`, `native`, `pipeline`, and the generated `module_interfaces` module. Imported source modules are resolved through the configured compiler directory.

This is a module-level compile-and-execute gate. It does not prove self-hosting by itself; the separate six-stage Gate B1 bootstrap described above is the accepted evidence.

## End-to-end compiler pipeline differential coverage

- `tests/test_sok_written_compiler.py` compiles complete source programs through the SOK-written `compile_native.sok` entry point using the native runtime only as the execution host and SOKBC encoder.
- Each generated bytecode artifact is executed in a separate VM process and its output is compared with the Python reference interpreter.
- The fixtures cover arithmetic and precedence, mutable bindings, short-circuit logic, branches, loops, iteration, indexed collection mutation, functions, recursion, closures, and dictionary built-ins.
- This verifies the listed end-to-end fixtures across the SOK-written parser, semantic analyzer, symbolic bytecode generator, verifier, and native ABI lowering. It is evidence for the frozen self-hosted compiler subset, not complete semantic parity; unsupported constructs and untested runtime behavior remain outside the evidence.


## Owner-approved frozen conformance boundary

On 2026-12-23, the project owner approved the exact bounded bootstrap compiler subset and fixture inventory in Section 6 of the English and Basa Sunda compatibility-contract editions. The owner separately approved the SOK 1.0 compatibility contract and support matrix. Gate B1 passed on 2026-12-23; the manifest reports `self_hosting: true` for this bounded compiler subset. Neither approval authorizes a stable release: the normative specification audit and final release-candidate gates remain open.
