# SOK Standard Library (experimental)

This directory contains pure-SOK source modules for the native C11 runtime.

## Modules

- `dasar.sok`: shared collection helpers, currently `jumlahkeun(list)`.
- `matematika.sok`: `tambah`, `kuadrat`, `kubik`, and `rata_rata`.
- `teks.sok`: `gabungkeun(list, pamisah)` joins values after converting each value with `kana_teks`.
- `koleksi.sok`: `salin_daptar`, `balikkeun_daptar`, and `gabungkeun_daptar` for list operations.

## Use

From the repository root, build the native runtime and run:

```sh
make -C runtime/native
./runtime/native/build/sok run --stdlib stdlib examples/stdlib_demo.sok
```

The standard library is explicitly selected with `--stdlib`; it is not auto-discovered or installed system-wide.
Modules are experimental and do not yet carry a stable semantic-version compatibility guarantee.
