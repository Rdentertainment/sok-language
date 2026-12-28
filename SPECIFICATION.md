# SOK Language Specification — Draft 0.1

This document defines the initial language contract. It is a draft and may evolve before SOK 1.0.

## 1. Identity

- Name: SOK (Sunda Objektif Kreatif)
- Source extension: `.sok`
- Reference implementation: Python interpreter
- Keyword language: everyday Sundanese (basa Sunda loma)

## 2. Keywords

| Keyword | Meaning |
|---|---|
| `tulis` | Write a value to standard output |
| `tetep` | Declare an immutable binding |
| `robah` | Declare a mutable binding |
| `mun` | Start an if condition |
| `lain` | Else branch |
| `salila` | Repeat a block while a condition is true |
| `keur` | Iterate over each item in a collection |
| `dina` | Introduces the collection in a `keur` loop |
| `fungsi` | Declare a function |
| `balikeun` | Return a value from a function |
| `leres` | Boolean true |
| `salah` | Boolean false |
| `kosong` | Null value |
| `jeung` | Logical AND (short-circuit) |
| `atawa` | Logical OR (short-circuit) |
| `teu` | Logical NOT |
| `paké` | Import a local `.sok` module |

## 3. Variables

```sok
tetep ngaran = "SOK"
robah angka = 10
angka = angka + 5
tulis angka
```

A `tetep` binding cannot be reassigned. A `robah` binding can be reassigned.

Identifiers begin with an ASCII letter, underscore (`_`), or `é`. Later characters may also include ASCII digits. Other Unicode letters and non-ASCII digits are not accepted in identifiers in this version. Keywords are reserved and cannot be used as ordinary identifiers.

## 4. Types

The runtime supports numbers, strings, booleans, null, mutable lists, and mutable dictionaries. List and dictionary values may contain values of different types. Integer and floating-point values use Python numeric representation in the reference interpreter.

String literals may use either single or double quotes and may span physical lines. A backslash followed by `n`, `t`, or `r` produces a newline, tab, or carriage return. For any other character following a backslash, the backslash is discarded and that character is included literally; this includes escaped quote characters and a backslash. A backslash at the end of the source before a closing quote is an unterminated string error.

## 5. Expressions and operators

Arithmetic: `+`, `-`, `*`, `/`, `%`  
Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`  
Logical: `jeung` (AND), `atawa` (OR), and unary `teu` (NOT). The symbolic unary operator `!` remains supported as an alias for `teu`. Precedence from lowest to highest is `atawa`, `jeung`, equality, comparison, addition/subtraction, multiplication/division/remainder, then unary operators. `jeung` and `atawa` short-circuit and always return boolean values based on truthiness.  
Collections: list literals `[a, b]`, dictionary literals `{"key": value}`, and indexing `data[index]`.

### Logical expressions

```sok
tetep bisa_asup = leres jeung teu salah
tetep kudu_pilih = salah atawa bisa_asup
mun kudu_pilih {
    tulis "Hayu!"
}
```

`jeung` binds more tightly than `atawa`. The right operand of `jeung` is skipped when the left operand is false; the right operand of `atawa` is skipped when the left operand is true. Both operators convert truthy/falsy operands to a boolean result.

## 6. Conditions

```sok
tetep angka = 12
mun angka > 10 {
    tulis "gedé"
} lain {
    tulis "leutik atawa sarua"
}
```

Conditions use truthiness in the initial interpreter.

## 7. Loops

The `salila` statement repeats its block while the condition is truthy. The condition is checked before each iteration. Each iteration has its own block scope, while assignments to visible outer mutable bindings update those bindings.

```sok
robah angka = 0
salila angka < 3 {
    tulis angka
    angka = angka + 1
}
```

## 8. Iteration

The `keur` statement visits each element of a list in order. It can also visit each character of a string.

```sok
tetep buah = ["Apel", "Jeruk", "Mangga"]
keur item dina buah {
    tulis item
}
```

The iteration variable is immutable and exists only inside that iteration's block. Each iteration receives its own block scope. Only lists and strings are iterable in this version; other values raise a runtime error. An empty collection runs zero iterations.

## 9. Lists

```sok
tetep angka = [10, 20, 30]
tulis angka[0]

robah data = [1, 2, 3]
data[1] = 99
tulis data[1]
```

Lists are ordered, zero-indexed, and mutable, including when the variable binding itself is declared with `tetep`. `tetep` prevents rebinding the variable; it does not make nested objects immutable. Indexing also supports strings for reading individual characters. Out-of-range and invalid index operations raise runtime errors.

## 10. Dictionaries

```sok
tetep jalma = {
    "ngaran": "Ridwan",
    "umur": 24
}
tulis jalma["ngaran"]

robah profil = {"kota": "Bandung"}
profil["kota"] = "Garut"
```

Dictionaries store key-value pairs. Keys must be hashable values; strings and numbers are suitable common keys. Reading a missing key raises a runtime error. Assigning an existing key replaces its value, and assigning a new key adds it. If a literal repeats a key, the last value wins. Dictionary values are mutable even when their variable binding uses `tetep`.

## 11. Built-in functions

The interpreter provides the following built-ins as immutable global names. All functions validate argument count and types; invalid calls raise a SOK runtime error.

| Function | Behavior |
|---|---|
| `panjang(value)` | Length of a string, list, or dictionary |
| `konci(dictionary)` | Dictionary keys in insertion order |
| `nilai(dictionary)` | Dictionary values in insertion order |
| `jinis(value)` | Type name: `angka`, `teks`, `boolean`, `kosong`, `list`, `kamus`, or `fungsi` |
| `asupkeun(list, value)` | Append a value; returns `kosong` |
| `cabut(list, index)` | Remove and return an item at a zero-based index |
| `gedekeun(text)` / `leutikkeun(text)` | Convert text to uppercase / lowercase |
| `potong(text, separator)` | Split text into a list; separator cannot be empty |
| `mutlak(number)` | Absolute value |
| `buleudkeun(number)` | Round to the nearest integer; halves round away from zero |
| `handap(number)` / `luhur(number)` | Round down to floor / up to ceiling |
| `pangluhurna(list)` / `panghandapna(list)` | Maximum / minimum of a non-empty list of numbers |
| `rapihkeun(text)` | Remove whitespace at the start and end |
| `ganti(text, old, new)` | Replace all occurrences of one text with another |
| `aya(text, part)` | Return whether `part` occurs inside `text` |
| `kana_teks(value)` | Convert a number, text, boolean, or null to text |
| `kana_angka(text)` | Parse integer text exactly (without floating-point precision loss); otherwise parse a decimal number, returning an integer when its parsed value is integral |

Numeric functions reject booleans even though Python represents booleans as a numeric subtype. The list-extreme functions accept only non-empty lists containing numbers. `kana_teks` renders booleans as `leres` or `salah`, and null as `kosong`. `kana_angka` rejects invalid text and non-finite values.

Core utilities remain available as built-in functions. The repository also provides an initial pure-SOK standard-library source directory for the native CLI, including `matematika.sok` and `dasar.sok`; it must be selected explicitly with `sok run --stdlib DIR file.sok`. This source library is experimental and is not yet an automatically installed, versioned package. Native and Python implementations may differ at documented compatibility boundaries; see `NATIVE_RUNTIME_SPEC.md`.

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

## 12. Functions

```sok
fungsi tambah(a, b) {
    balikeun a + b
}
tulis tambah(2, 3)
```

Functions accept positional arguments. Returning without an expression produces `kosong`.

## 13. Comments

A `#` begins a comment anywhere outside a quoted string. The comment continues to the end of that line; a comment-only line is ignored.

## 14. Blocks and statement endings

Braces delimit blocks. At the top level and inside blocks, one or more newlines separate adjacent statements; two adjacent statements without a newline are a syntax error. A block may contain a single statement on the same line as its braces. Within grouped expressions and collection/call/index delimiters, newlines may continue after an opening delimiter, after a comma or dictionary colon, after a binary/unary expression operator, and before the matching closing delimiter. Semicolons are not required.

## 15. Interactive shell (REPL)

Run `sok` or `python -m sok` without a source-file argument to start an interactive session. Each submission runs in the same interpreter environment, so variables and functions remain available between submissions. Open parentheses, brackets, braces, and quoted strings can continue across lines. Multiline expressions are supported in parenthesized expressions, list and dictionary literals, function parameter and call argument lists, and index expressions; line breaks are accepted after opening delimiters, around commas and dictionary colons, after binary or unary expression operators, and before closing delimiters. Enter `keluar` or `exit` on an empty prompt to leave the shell. EOF exits the shell; an unfinished multiline submission is reported as an input error.

## 16. Modules

The `paké` statement imports a module from a sibling `.sok` file relative to the source file that contains the import. The module name is one identifier (for example, `paké matematika` loads `matematika.sok`). All declarations made at the module's top level are made available in the importing scope; there is no namespace alias syntax in this initial version.

A module is evaluated once per interpreter/loader instance and cached by its resolved file path. Re-importing it reuses the cached module and is idempotent when exported names do not conflict. Exported bindings are shared, including mutable bindings. If an imported name conflicts with an existing local name, the import fails rather than silently overwriting it. Circular imports are rejected.

For the Python reference interpreter, the resolved path must remain inside the directory containing the entry-point source file; symlinks resolving outside that directory are rejected. The native CLI applies the same project-root confinement after canonicalizing paths. Native module names currently accept ASCII identifiers only. In both implementations, native module lookup is relative to the importing source file; the native project root remains the entry-point directory. In the REPL, Python module lookup starts from the current working directory.

```sok
# matematika.sok
fungsi tambah(a, b) {
    balikeun a + b
}

# main.sok
paké matematika
tulis tambah(10, 20)
```

The native loader is an experimental local module loader, not a package manager. The native CLI accepts `sok run --stdlib DIR file.sok` to add an explicit standard-library root after the importing file's directory in the search order. The configured directory is canonicalized, and resolved files must remain inside the project root or the standard-library root. Standard-library modules can import sibling modules from that root. There is no implicit global search path. The loader does not provide a package registry, manifest, dependency resolution, or package versions.

## 17. Errors

Lexical, syntax, and runtime errors report a one-based source line and column. Lexical locations point to the unexpected character or the opening quote of an unterminated string. Syntax locations point to the token where parsing could not continue. Runtime locations point to the innermost AST node associated with the failing operation; for compound expressions this currently may be the final token consumed while parsing that node. Runtime diagnostics include the source line and a caret indicator beneath the reported column. Error wording is not a stable API.

## 18. Conformance tests

The language-level conformance suite lives in `tests/conformance/`. It executes complete SOK programs through the reference interpreter and checks their observable output and selected error behavior against this specification. These tests complement unit tests: they validate documented language behavior as a whole rather than individual implementation methods.

Run all tests, including conformance tests, with:

```sh
python -m unittest discover -s tests -v
```

A behavior is not considered covered merely because a parser or interpreter unit test passes; the conformance suite should exercise the corresponding construct in a complete program. Coverage will expand as the grammar and standard library become more stable.

## 19. Compatibility

Until version 1.0, breaking changes are allowed and must be recorded in the changelog. The specification takes precedence over examples when they disagree.

## 20. Source formatter

The reference CLI provides `sok format file.sok` to normalize indentation according to curly-brace nesting, remove trailing whitespace outside multiline strings, and ensure a final newline. The formatter preserves comments and string contents. `--check` verifies formatting without writing, while `--stdout` prints the formatted result. The initial formatter is intentionally conservative: it does not rewrite operators, expressions, or statement layout.

## 21. Language server

The reference package provides an initial Language Server Protocol (LSP) server through `sok lsp` and the `sok-lsp` console command. It uses standard input/output JSON-RPC framing and supports document open/change/close notifications, lexical and syntax diagnostics, keyword and built-in completion, and hover descriptions. The initial implementation uses full-document synchronization. It does not yet provide semantic symbol completion, rename, go-to-definition, formatting, or code actions.

## 22. Experimental bytecode VM subset

The package includes an experimental stack-based bytecode compiler and virtual machine, invoked with `sok bytecode file.sok`. This execution path is separate from the reference interpreter. The current VM supports literals, variable declarations and assignment, output, unary and binary operators, short-circuit logical operators, `mun`/`lain` branches, `salila` and `keur` loops, list and dictionary literals, nested indexing, list/dictionary indexed assignment, built-in calls, user-defined functions, positional parameters, `balikeun`, recursion, and lexical closures.

The compiler emits an in-memory bytecode program with an explicit format version (currently version 1). The VM validates this version before execution. The `sok bytecode --disassemble file.sok` command prints instruction offsets, opcodes, operands, and the format version without executing the program. Runtime failures raised while executing a compiled program include the originating source line, column, and caret indicator when source metadata is available.

The bytecode VM is tested against the reference interpreter with differential conformance programs covering arithmetic, control flow, collections, built-ins, functions, recursion, and closures. Unsupported VM syntax remains a compile-time error.

## 23. Experimental native C11 runtime

The native C11 runtime has an independent lexer, parser, bytecode compiler, validator, and stack VM. Build and test it with `make -C runtime/native clean test`; build the CLI with `make -C runtime/native`. Run a program with `runtime/native/build/sok run file.sok`.

The native CLI supports the documented native subset, including local `paké` module loading. It remains experimental and is not feature-equivalent to the Python reference interpreter. Native numeric values use C `double`, native dictionaries accept string, numeric, and boolean scalar keys, while object keys remain unsupported, and Unicode, built-in, display, and error semantics have known differences. See `NATIVE_RUNTIME_SPEC.md` and `NATIVE_VM_COMPATIBILITY.md` for implementation boundaries.
