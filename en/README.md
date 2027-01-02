# SOK Programming Language

**SOK** (*Sunda Objektif Kreatif*) is an early-release programming language whose keywords and everyday syntax are inspired by Sundanese (basa Sunda loma). Source files use the `.sok` extension.

 > **Project status:** version `0.1.0`. The Python reference interpreter is the stable implementation for this release; the bytecode compiler/VM and native C11 runtime remain experimental. This release defines an initial, limited language contract and is not SOK 1.0.

## Choose an implementation

| Implementation | Current role | Important boundary |
|---|---|---|
| Python reference interpreter | Defines the current language semantics and has the broadest feature set | Requires Python 3.10 or newer |
| Python bytecode compiler and VM | Experimental execution path | Supports a subset; unsupported syntax fails explicitly |
| Native C11 runtime | Standalone experimental runtime and CLI | Not fully equivalent to Python; see [native compatibility](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md) |
| Native standalone bytecode VM | Executes serialized `.sokbc` files | Does not compile source files |

For learning the language, start with the Python reference interpreter. Use the native runtime when you specifically need its standalone execution path and accept its documented limitations.

## Install and run with Python

Requires Python 3.10 or newer.

```sh
git clone https://github.com/Rdentertainment/sok-language.git
cd sok-language
python -m pip install -e .
sok examples/hello.sok
```

Start the interactive shell with `sok` or `python -m sok`. Format a source file with `sok format examples/hello.sok`. Start the language server with `sok lsp` or `sok-lsp`.

Run the test suite from a source checkout:

```sh
python -m unittest discover -s tests -v
```

The command above installs the project in editable mode from a checkout. It is not a published wheel or a versioned binary distribution.

## First program

```sok
tulis "Halo dunya!"

tetep ngaran = "SOK"
robah jumlah = 2
jumlah = jumlah + 3

mun jumlah >= 5 {
    tulis ngaran
    tulis "Wilujeng!"
} lain {
    tulis "Can cukup"
}

fungsi tambah(a, b) {
    balikeun a + b
}

tulis tambah(10, 20)
```

## Language basics

### Keywords

| Keyword | Meaning |
|---|---|
| `tulis` | Write a value to standard output |
| `tetep` | Declare an immutable binding |
| `robah` | Declare a mutable binding |
| `mun` / `lain` | Conditional / else branch |
| `salila` | Repeat while a condition is true |
| `keur` / `dina` | Iterate over a collection |
| `fungsi` / `balikeun` | Declare a function / return a value |
| `leres` / `salah` / `kosong` | True / false / null |
| `jeung` / `atawa` / `teu` | Logical AND / OR / NOT |
| `paké` | Import a local source module |

### Bindings and values

`tetep` prevents rebinding a name. `robah` declares a name that can be reassigned.

```sok
tetep ngaran = "SOK"
robah angka = 10
angka = angka + 5
tulis angka
```

The Python reference implementation supports numbers, strings, booleans, null, lists, and dictionaries. Lists and dictionaries are mutable even when stored in a `tetep` binding.

### Operators

- Arithmetic: `+`, `-`, `*`, `/`, `%`
- Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`
- Logical: `jeung`, `atawa`, `teu`; `!` is also supported as a NOT alias.
- Collections: list literals `[a, b]`, dictionary literals `{"key": value}`, and indexing `data[index]`.

`jeung` and `atawa` short-circuit and return boolean values based on truthiness.

### Conditions and loops

```sok
robah angka = 0
salila angka < 3 {
    tulis angka
    angka = angka + 1
}

tetep buah = ["Apel", "Jeruk", "Mangga"]
keur item dina buah {
    tulis item
}
```

The reference interpreter's `keur` loop supports lists and strings. The iteration variable is immutable and scoped to the loop body.

### Functions

```sok
fungsi tambah(a, b) {
    balikeun a + b
}

tulis tambah(2, 3)
```

Functions accept positional arguments. Returning without an expression produces `kosong`.

### Built-ins

The reference interpreter provides these built-ins:

| Function | Purpose |
|---|---|
| `panjang(value)` | Length of a string, list, or dictionary |
| `konci(dictionary)` / `nilai(dictionary)` | Dictionary keys / values |
| `jinis(value)` | SOK type name |
| `asupkeun(list, value)` / `cabut(list, index)` | Append / remove a list item |
| `gedekeun(text)` / `leutikkeun(text)` | Uppercase / lowercase |
| `potong(text, separator)` | Split text |
| `mutlak(number)`, `buleudkeun(number)` | Absolute value / round |
| `handap(number)` / `luhur(number)` | Floor / ceiling |
| `pangluhurna(list)` / `panghandapna(list)` | Maximum / minimum of a non-empty numeric list |
| `rapihkeun(text)`, `ganti(text, old, new)`, `aya(text, part)` | Trim / replace / substring test |
| `kana_teks(value)` / `kana_angka(text)` | Convert to text / parse numeric text |

Invalid argument counts and types raise SOK runtime errors. Exact error wording is not a stable API.

## Modules

A `paké` statement imports a sibling `.sok` source file relative to the importing file.

```sok
# matematika.sok
fungsi tambah(a, b) {
    balikeun a + b
}

# main.sok
paké matematika
tulis tambah(10, 20)
```

The Python reference loader and native loader cache successfully loaded modules, reject circular imports, and reject conflicting exported names. The native loader accepts ASCII module identifiers and confines canonicalized module paths to the project root. Native standard-library lookup is opt-in with `--stdlib DIR`. This is a local module loader, not a package manager: there is no registry, dependency solver, manifest, or version resolution.

## Native C11 runtime

The native runtime builds separately and does not require Python to execute a compiled native binary. From the repository root:

```sh
make -C runtime/native clean test
make -C runtime/native
./runtime/native/build/sok run examples/hello.sok
```

Install the native executables:

```sh
make -C runtime/native install PREFIX=/usr/local
```

On Termux, use a separate prefix so the native `sok` executable cannot overwrite the Python CLI: `native_prefix="$HOME/.local/sok-native"; make -C runtime/native install PREFIX="$native_prefix"`. Prepend `"$native_prefix/bin"` to `PATH` only when you want the native CLI. Uninstall with the same prefix: `make -C runtime/native uninstall PREFIX="$native_prefix"`.

The native runtime supports a documented subset including variables, expressions, conditions, loops, functions, closures, lists, dictionaries, indexing, built-ins, and local modules. It is **not** feature-equivalent to the Python reference. Native numbers use C `double`, native dictionaries accept string keys only, and Unicode and selected built-in behaviors differ. Read [Native Runtime Specification](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md) and [Native VM Compatibility Inventory](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md) before relying on native-specific behavior.

**Installation warning:** the Python package and native runtime both install an executable named `sok`. Installing the native runtime with the same prefix/bin directory as Python overwrites the Python CLI; native uninstall then removes that `sok` path. Keep the Python CLI as the default, or install native tools under a separate prefix such as `make -C runtime/native install PREFIX="$HOME/.local/sok-native"`. Add `"$HOME/.local/sok-native/bin"` to the front of `PATH` only when you intend to use the native CLI. The `sok-vm` and `sok-compile-vm` names do not conflict.

### Bytecode tools

The native build provides `sok-vm` for executing serialized `.sokbc` bytecode images. It does not compile source. `sok-compile-vm` is an experimental compiler-bootstrap path that runs a SOK-written compiler driver inside the standalone VM. This is **not full self-hosting**: native runtime services and a descriptor bridge remain part of the toolchain.

## Support and stability labels

- **Reference-supported:** behavior implemented by the Python interpreter and described by the language specification.
- **Experimental:** bytecode VM, native runtime, pure-SOK standard-library modules, and compiler bootstrap components.
- **Not provided:** full Python/native semantic parity, a package registry, an automatically installed versioned standard library, or a self-hosting compiler.

## Full language reference

Use the [English language reference](language-reference.md) for the detailed grammar-level behavior, values, operators and precedence, scope, collections, built-ins, modules, errors, REPL, formatter, LSP, and execution-target boundaries.

## Implementation and stability

The [English implementation matrix](implementation-matrix.md) compares feature support and stability boundaries across execution targets.

The [proposed SOK 1.0 compatibility contract](v1-compatibility-contract.md) defines a candidate stable-target scope and explicitly separates experimental execution paths. It is a proposal, not an accepted release promise.

## Command-line reference

See the [English CLI reference](cli-reference.md) for Python and native commands, formatting, bytecode, LSP, installation, and exit behavior.

## Grammar and implementation audit

See the [English grammar, opcode, and built-in evidence audit](grammar-opcode-builtin-audit.md) for the feature-level inventory and test evidence.

## Further reading

- [Full language reference](language-reference.md)
- [Root language specification](https://github.com/Rdentertainment/sok-language/blob/main/SPECIFICATION.md)
- [Native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Native VM compatibility inventory](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_VM_COMPATIBILITY.md)
- [Compiler component boundaries](https://github.com/Rdentertainment/sok-language/blob/main/compiler/README.md)
- [Bootstrap plan](https://github.com/Rdentertainment/sok-language/blob/main/SELF_HOSTING_BOOTSTRAP.md)
- [Release readiness and known gates](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
