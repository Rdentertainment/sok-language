# SOK Language Reference

**Edition:** English  
**Language contract:** current Python reference interpreter  
**Project version:** `0.1.0` (Python reference contract; not SOK 1.0)

This reference describes the language behavior defined by the repository's current `SPECIFICATION.md`. The Python interpreter is the semantic reference. The Python bytecode VM and native C11 runtime are separate experimental execution targets and must not be assumed to have identical behavior.

## 1. Source files and program structure

SOK source files use the `.sok` extension. A program consists of statements and expressions. Braces delimit blocks. Semicolons are not required, and newlines are not significant to the parser; the grammar and braces determine statement boundaries.

A comment begins with `#` and continues to the end of its line.

```sok
# A small complete program
tetep greeting = "Halo dunya!"
tulis greeting
```

Identifiers are names used for bindings, parameters, and module names. They begin with an ASCII letter, underscore (`_`), or `é`; later characters may also include ASCII digits. Other Unicode letters and non-ASCII digits are not accepted in this version. Keywords are reserved and cannot be used as ordinary identifiers.

## 2. Keywords

| Keyword | Meaning |
|---|---|
| `tulis` | Write a value to standard output |
| `tetep` | Declare an immutable binding |
| `robah` | Declare a mutable binding |
| `mun` / `lain` | Start a conditional / provide its alternative branch |
| `salila` | Repeat while a condition is truthy |
| `keur` / `dina` | Iterate over a collection |
| `fungsi` / `balikeun` | Declare a function / return a value |
| `leres` / `salah` / `kosong` | Boolean true / false / null |
| `jeung` / `atawa` / `teu` | Logical AND / OR / NOT |
| `paké` | Import a local source module |

The symbolic unary operator `!` is also accepted as an alias for `teu`.

## 3. Values and types

The Python reference interpreter supports:

- **Numbers:** integer and floating-point values using Python numeric representation.
- **Strings:** text values written with quoted string literals.
- **Booleans:** `leres` and `salah`.
- **Null:** `kosong`.
- **Lists:** ordered, zero-indexed, mutable sequences.
- **Dictionaries:** mutable key-value mappings.
- **Functions:** user-defined callable values.

Lists and dictionaries may contain values of different types. A `tetep` binding prevents reassignment of the binding; it does not make a list or dictionary stored in that binding immutable.

```sok
tetep enabled = leres
tetep items = ["apel", 12, salah]
robah profile = {"city": "Garut"}
profile["city"] = "Bandung"
tulis items[0]
tulis profile["city"]
```

Dictionary keys must be hashable. Strings and numbers are common supported choices. Reading a missing key raises a runtime error. Assigning an existing key replaces its value; assigning a new key adds it. In a dictionary literal, the last occurrence of a repeated key wins.

## 4. Bindings, assignment, and scope

Use `tetep name = expression` for a binding that cannot be reassigned. Use `robah name = expression` when the binding must be reassigned.

```sok
tetep language = "SOK"
robah count = 1
count = count + 1
tulis count
```

Assignment updates an existing visible mutable binding. It does not turn an immutable binding into a mutable one. Lexical blocks create scopes. A nested scope can read visible outer bindings; assigning to a visible outer binding updates that binding when it is mutable. A new declaration belongs to its current scope.

Each `salila` iteration has its own block scope. Each `keur` iteration also has its own block scope. The loop variable is immutable and exists only in that iteration's body.

## 5. Expressions and operators

| Group | Operators |
|---|---|
| Logical OR | `atawa` |
| Logical AND | `jeung` |
| Equality | `==`, `!=` |
| Comparison | `<`, `<=`, `>`, `>=` |
| Addition and subtraction | `+`, `-` |
| Multiplication, division, remainder | `*`, `/`, `%` |
| Unary | `teu`, `!`, unary `-` |

Precedence from lowest to highest is OR, AND, equality, comparison, addition/subtraction, multiplication/division/remainder, and unary operators. Parentheses can be used to make grouping explicit.

`jeung` and `atawa` short-circuit: the right operand is skipped when the left operand already determines the result. Both operators convert operand truthiness into a boolean result.

```sok
tetep can_continue = leres jeung teu salah
tetep should_stop = salah atawa can_continue
mun should_stop {
    tulis "continue"
}
```

Conditions use truthiness in the reference interpreter. Logical negation returns a boolean.

## 6. Conditional statements

A `mun` statement evaluates its condition and executes the first block when the condition is truthy. An optional `lain` block executes otherwise.

```sok
robah score = 12
mun score >= 10 {
    tulis "lulus"
} lain {
    tulis "can lulus"
}
```

## 7. Loops

### While loop

`salila` checks its condition before every iteration. The body repeats while the condition is truthy.

```sok
robah index = 0
salila index < 3 {
    tulis index
    index = index + 1
}
```

### Collection iteration

`keur item dina collection` iterates in order over a list or over the characters of a string. Other values are not iterable in this version and raise a runtime error. An empty collection executes zero iterations.

```sok
tetep fruits = ["Apel", "Jeruk", "Mangga"]
keur fruit dina fruits {
    tulis fruit
}
```

The iteration variable is immutable and scoped to the current iteration body.

## 8. Lists and indexing

List literals use square brackets. Lists are ordered, zero-indexed, and mutable. Indexing reads an element; indexed assignment changes an existing element.

```sok
tetep values = [10, 20, 30]
tulis values[0]

robah editable = [1, 2, 3]
editable[1] = 99
tulis editable[1]
```

Strings can be indexed for reading individual characters. Out-of-range indexes and invalid index operations raise runtime errors. A list remains mutable even when its binding is declared with `tetep`.

## 9. Dictionaries

Dictionary literals use braces and key-value pairs:

```sok
tetep person = {
    "name": "SOK",
    "age": 1
}
tulis person["name"]

robah settings = {"theme": "dark"}
settings["theme"] = "light"
```

Dictionaries are mutable. Missing-key reads fail at runtime. Existing-key writes replace a value; new-key writes add an entry. Repeated keys in a literal keep the last value. The reference interpreter accepts hashable keys. The native C11 runtime accepts string, numeric, and boolean scalar keys; object keys remain unsupported.

## 10. Functions

Declare a function with `fungsi`. Parameters are positional. Use `balikeun expression` to return a value. Returning without an expression produces `kosong`.

```sok
fungsi tambah(a, b) {
    balikeun a + b
}
tulis tambah(2, 3)
```

Functions are values and can capture their surrounding lexical environment. The reference implementation supports recursion and closures. Calls with an invalid argument count or invalid operation raise a SOK runtime error.

## 11. Built-in functions

The reference interpreter provides the following immutable global names. Argument counts and types are validated.

| Function | Behavior |
|---|---|
| `panjang(value)` | Length of a string, list, or dictionary |
| `konci(dictionary)` | Dictionary keys in insertion order |
| `nilai(dictionary)` | Dictionary values in insertion order |
| `jinis(value)` | Type name: `angka`, `teks`, `boolean`, `kosong`, `list`, `kamus`, or `fungsi` |
| `asupkeun(list, value)` | Append; returns `kosong` |
| `cabut(list, index)` | Remove and return a zero-based item |
| `gedekeun(text)` / `leutikkeun(text)` | Convert text to uppercase / lowercase |
| `potong(text, separator)` | Split text; separator cannot be empty |
| `mutlak(number)` | Absolute value |
| `buleudkeun(number)` | Round to nearest integer; halves round away from zero |
| `handap(number)` / `luhur(number)` | Floor / ceiling |
| `pangluhurna(list)` / `panghandapna(list)` | Maximum / minimum of a non-empty numeric list |
| `rapihkeun(text)` | Remove leading and trailing whitespace |
| `ganti(text, old, new)` | Replace all occurrences |
| `aya(text, part)` | Test whether a substring occurs |
| `kana_teks(value)` | Convert a number, string, boolean, or null to text |
| `kana_angka(text)` | Parse numeric text as an integer when integral, otherwise a decimal |

Numeric functions reject booleans. The list-extreme functions require a non-empty list containing numbers. `kana_teks` renders booleans as `leres` or `salah`, and null as `kosong`. `kana_angka` rejects invalid text and non-finite values.

```sok
tulis mutlak(-8)
tulis buleudkeun(2.5)
tulis handap(3.9)
tulis luhur(3.1)
tulis pangluhurna([3, 9, 2])
tulis panghandapna([3, 9, 2])
tulis rapihkeun("  SOK  ")
tulis ganti("halo dunya", "dunya", "SOK")
tulis aya("halo dunya", "dunya")
tulis kana_teks(24)
tulis kana_angka("3.5")
```

## 12. Local modules

`paké module_name` imports a sibling `.sok` file relative to the source file containing the import. The module name is one identifier. Top-level declarations are made available in the importing scope; this version has no namespace alias syntax.

```sok
# matematika.sok
fungsi tambah(a, b) {
    balikeun a + b
}

# main.sok
paké matematika
tulis tambah(10, 20)
```

A module is evaluated once per interpreter/loader instance and cached by resolved path. Re-importing reuses the cached module. Exported bindings are shared, including mutable bindings. Conflicting imported names fail instead of silently overwriting local names. Circular imports are rejected.

The Python reference loader confines resolved modules to the entry-point source directory; symlinks that resolve outside it are rejected. In the REPL, lookup starts from the current working directory. The native source loader is experimental, restricts module names to ASCII identifiers, and has an explicit `--stdlib DIR` search root. Ordinary native source mode prefers sibling `.sokbc` modules before `.sok`; standalone bytecode VM modes use `.sokbc` only. Module loading is not package management: there is no package registry, manifest, dependency resolver, or version model.

## 13. Errors and source locations

Lexical, syntax, and runtime errors report a one-based source line and column. Lexical locations identify an unexpected character or the opening quote of an unterminated string. Syntax locations identify the token where parsing could not continue. Runtime locations identify the innermost AST node associated with the failing operation; for compound expressions the reported column may be the final token consumed for that node.

Runtime diagnostics include the source line and a caret indicator. Error wording is not a stable API.

## 14. Interactive shell (REPL)

Run `sok` or `python -m sok` without a source-file argument to start the Python reference REPL. Submissions share one interpreter environment, so bindings and functions remain available between submissions. Open parentheses, brackets, braces, and quoted strings can continue across lines.

Enter `keluar` or `exit` on an empty prompt to leave. EOF exits the shell. An unfinished multiline submission at EOF is reported as an input error.

## 15. Formatter and language server

The reference CLI provides:

- `sok format file.sok`: normalize indentation by brace nesting, remove trailing whitespace outside multiline strings, and ensure a final newline.
- `sok format --check file.sok`: check formatting without writing.
- `sok format --stdout file.sok`: print formatted output.
- `sok lsp` or `sok-lsp`: start the initial Language Server Protocol server.

The formatter preserves comments and string contents and does not rewrite operators, expressions, or statement layout. The initial LSP uses standard input/output JSON-RPC framing and full-document synchronization. It supports document open/change/close, lexical and syntax diagnostics, keyword and built-in completion, and hover descriptions. It does not yet provide semantic symbol completion, rename, go-to-definition, formatting, or code actions.

## 16. Execution targets and stability

| Target | Status | Important boundary |
|---|---|---|
| Python reference interpreter | Semantic reference | Broadest implementation; Python 3.10+ |
| Python bytecode compiler/VM | Experimental subset | Unsupported syntax is rejected at compile time |
| Native C11 runtime | Experimental standalone subset | Not feature-equivalent to Python |
| Native `sok-vm` | Experimental bytecode runner | Executes serialized `.sokbc`; does not compile source |
| `sok-compile-vm` | Experimental bootstrap path | Not full self-hosting |

The Python bytecode VM has its own in-memory format version 1. The native serialized `.sokbc` container is format version 2. These are not interchangeable version numbers.

The native runtime uses C `double` numeric values and accepts string, numeric, and boolean dictionary keys. Object keys, complete Unicode behavior, and selected built-ins remain unsupported or different. The repository's pure-SOK `stdlib/` directory is experimental source code; native users must explicitly select it with `sok run --stdlib DIR file.sok`. It is not an automatically installed, versioned library.

SOK is not currently self-hosting. The bootstrap path still relies on native runtime services and a descriptor bridge. Do not interpret the existence of SOK-written compiler components as proof of full self-hosting.

## 17. Compatibility policy and conformance

Before version 1.0, breaking changes are allowed and must be recorded in the changelog. The root `SPECIFICATION.md` takes precedence if an example and the specification disagree.

The repository's complete-program language conformance tests live in `tests/conformance/`. Run the full Python suite from a checkout:

```sh
python -m unittest discover -s tests -v
```

A passing unit test for an individual parser or interpreter method is not, by itself, proof that an entire language feature conforms. Documentation examples must be executed against the implementation named in their documentation before a release claim is made.

## Standard library

The repository's experimental pure-SOK modules are documented separately in the [English standard-library reference](standard-library.md). They are not part of a stable, automatically installed API.

## Implementation and stability

See the [English implementation and stability matrix](implementation-matrix.md) for a feature-by-feature comparison of the Python reference, Python bytecode VM, and native C11 runtime.

## Command-line interface

The [English CLI reference](cli-reference.md) lists supported Python and native commands and their stability boundaries.

## Implementation evidence audit

The [grammar, opcode, and built-in evidence audit](grammar-opcode-builtin-audit.md) records the reference grammar, experimental VM instruction sets, and direct test references.

## Further reading

- [Getting started](README.md)
- [Root language specification](https://github.com/Rdentertainment/sok-language/blob/main/SPECIFICATION.md)
- [Native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Native VM compatibility inventory](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Compiler component boundaries](https://github.com/Rdentertainment/sok-language/blob/main/compiler/README.md)
- [Bootstrap plan](https://github.com/Rdentertainment/sok-language/blob/main/SELF_HOSTING_BOOTSTRAP.md)
- [Release readiness](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
