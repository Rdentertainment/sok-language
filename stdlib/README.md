# SOK Standard Library (experimental)

This directory contains pure-SOK source modules for the native C11 runtime.

## Modules

- `dasar.sok`: shared collection helpers, currently `jumlahkeun(list)`.
- `matematika.sok`: `tambah`, `kuadrat`, `kubik`, and `rata_rata`.
- `teks.sok`: `gabungkeun(list, pamisah)` joins values after converting each value with `kana_teks`.
- `koleksi.sok`: `salin_daptar`, `balikkeun_daptar`, and `gabungkeun_daptar` for list operations.
- `angka.sok`: `genap`, `ganjil`, `faktorial`, `prima`, and `barisan_fibonacci`.

### Number utility contracts

- `genap(angka)` and `ganjil(angka)` return booleans based on the remainder after division by two.
- `faktorial(angka)` expects a non-negative integer. A negative input returns `kosong`; zero returns 1.
- `prima(angka)` tests whether an integer is prime. Values less than or equal to 1 return `salah`.
- `barisan_fibonacci(jumlah)` returns a list containing the first `jumlah` Fibonacci values, starting with 0. A non-positive count returns an empty list.

These helpers are pure SOK code and rely on native-supported arithmetic, modulo, loops, lists, and built-ins. Inputs are expected to be integers where stated; the helpers do not perform strict integer-type validation.

## Use

From the repository root, build the native runtime and run:

```sh
make -C runtime/native
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

The standard library is explicitly selected with `--stdlib`; it is not auto-discovered or installed system-wide.
Modules are experimental and do not yet carry a stable semantic-version compatibility guarantee.
