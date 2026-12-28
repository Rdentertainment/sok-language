# SOK Standard Library Reference

**Status:** experimental pure-SOK source modules for the native C11 runtime.  
**Location:** repository directory `stdlib/`.  
**Loading:** explicit; not installed or discovered automatically.

These modules are repository source files, not part of a stable, versioned standard-library API. The functions below describe the current source implementations. They rely on the native runtime's supported subset and should not be assumed to work identically in every execution target.

## Load the modules

From the repository root:

```sh
make -C runtime/native
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

An importing program can use `paké module_name`. The native CLI searches the importing file's directory first and then the explicitly supplied standard-library directory.

## Modules and functions

### `dasar.sok`

Shared collection helper used by other modules.

| Function | Contract |
|---|---|
| `jumlahkeun(values)` | Add the values visited in a list and return the total. The implementation starts from numeric zero and does not perform strict element-type validation. |

### `matematika.sok`

Imports `dasar`.

| Function | Contract |
|---|---|
| `tambah(a, b)` | Return `a + b`. |
| `kuadrat(number)` | Return the number multiplied by itself. |
| `kubik(number)` | Return the number multiplied by itself three times. |
| `rata_rata(values)` | Return `kosong` for an empty list; otherwise return `jumlahkeun(values) / panjang(values)`. |

### `teks.sok`

| Function | Contract |
|---|---|
| `gabungkeun(values, separator)` | Convert each item with `kana_teks` and join the resulting text with the supplied separator. An empty list produces an empty string. |

### `koleksi.sok`

| Function | Contract |
|---|---|
| `salin_daptar(values)` | Return a new list containing the iterated items in their original order. |
| `balikkeun_daptar(values)` | Return a new list with the items in reverse order. |
| `gabungkeun_daptar(first, second)` | Return a new list containing the items of the first list followed by the items of the second list. |

These helpers create new outer lists. They do not recursively clone nested values.

### `angka.sok`

| Function | Contract |
|---|---|
| `genap(number)` | Return whether `number % 2 == 0`. |
| `ganjil(number)` | Return whether `number % 2 != 0`. |
| `faktorial(number)` | Return the product from 1 through the input. Negative input returns `kosong`; zero returns 1. |
| `prima(number)` | Test primality by checking divisors while `divisor * divisor <= number`. Values at or below 1 return `salah`. |
| `barisan_fibonacci(count)` | Return the first `count` Fibonacci values beginning with 0. Non-positive counts return an empty list. |

The number helpers expect integer-like inputs where the algorithm requires them but do not enforce strict integer types. Do not rely on implicit validation, overflow protection, or a stable error contract.

## Stability and limitations

- The modules are experimental and have no semantic-version compatibility guarantee.
- They are not automatically installed with the native executables.
- Select the source directory explicitly with `--stdlib DIR`.
- The native runtime currently uses C `double` numbers and accepts string, numeric, and boolean dictionary keys; object keys remain unsupported. See the [native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md).
- The standard library is not a package manager and provides no registry, manifest, dependency solver, or version resolution.
- Test module behavior with the exact runtime and version used by your application.

## Further reading

- [English getting-started guide](README.md)
- [English language reference](language-reference.md)
- [Sundaland-independent native runtime contract](https://github.com/Rdentertainment/sok-language/blob/main/NATIVE_RUNTIME_SPEC.md)
- [Standard-library source overview](https://github.com/Rdentertainment/sok-language/blob/main/stdlib/README.md)
