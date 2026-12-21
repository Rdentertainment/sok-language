# SOK compiler components

This directory contains compiler components implemented in SOK itself.

## Current components

- `lexer.sok`: first bounded SOK-written tokenizer. It returns structured token records and an error value.
- `parser.sok`: recursive-descent expression and statement parser. It supports literals, operators, calls, indexing, list/dictionary literals, declarations, output, return, assignment, function declarations with parameters, conditionals, while/for loops, and nested blocks. AST nodes use named dictionary fields.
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

## Parser boundaries

- `parse(source)` still parses one expression. `parse_program(source)` parses a program containing declarations, output, return, simple variable assignment, expression statements, and brace-delimited nested blocks.
- Indexed assignment is not yet implemented.
- AST dictionary schema is an initial SOK-native representation, not yet identical to the Python reference Node dataclass.
- Syntax errors are returned as data (`error.message`, `error.line`, `error.column`).
- Differential AST tests against the Python parser are still required.

## Semantic analyzer boundaries

- The analyzer consumes the dictionary-shaped AST returned by `parse_program(source)`.
- It checks lexical bindings and selected static errors; it does not infer expression types, validate call arity, resolve imported module exports, or prove that every control-flow path returns.
- Its scope rules follow the current interpreter for top-level declarations, function parameters, branch/loop bodies, and immutable iteration variables.
- It is an initial bootstrap stage, not yet a replacement for runtime checks or the Python reference semantics.

## Bytecode generator boundaries\n\n- `compile(ast)` consumes the current dictionary AST and returns a version-1 symbolic instruction list plus a constant pool.\n- The output uses mnemonic op names and string operands; it is an intermediate representation, not yet the native `SokBytecodeProgram` binary/table layout.\n- Control-flow statements, function prototypes/closures, imports, source maps, and native serialization are not implemented in this first pass. Unsupported statement kinds return a structured failure instead of emitting partial output as a successful program.\n- The generator does not yet run the semantic analyzer automatically; callers should analyze the AST before code generation.\n\n## Lexer boundaries

- Identifier classification supports ASCII letters, digits, underscore, and the character `é` needed for the reserved keyword `paké`. It does not yet implement Unicode XID_Start/XID_Continue.
- Number conversion uses the current `kana_angka` builtin, so it inherits the runtime's numeric representation and range.
- Token errors are returned as data rather than thrown exceptions.
- This lexer is a first bootstrap component, not yet a drop-in replacement for either existing lexer. Differential coverage and broader Unicode/error parity are required before claiming compatibility.

The bootstrap architecture and acceptance gates are defined in [SELF_HOSTING_BOOTSTRAP.md](../SELF_HOSTING_BOOTSTRAP.md).
