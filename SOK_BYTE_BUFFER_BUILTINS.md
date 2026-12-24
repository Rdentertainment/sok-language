# Native byte-buffer builtins (experimental)

Status: experimental native VM API introduced after SOK v0.1.0. These builtins are not part of the stable Python reference-interpreter contract and do not change the v0.1.0 release.

Byte buffers are opaque binary values, not strings. They preserve every byte, including NUL and invalid UTF-8. Each buffer is bounded by 64 MiB. No implicit conversion to or from `teks` is provided.

## Builtins

| Builtin | Signature | Behavior |
|---|---|---|
| `jieun_byte` | `jieun_byte()` | Create a new empty byte buffer. |
| `panjang` | `panjang(buffer)` | Return the exact number of bytes. The existing builtin also supports text, lists, and dictionaries. |
| `baca_byte` | `baca_byte(buffer, index)` | Read one byte at a zero-based index; return an integer from 0 through 255. |
| `tambah_byte` | `tambah_byte(buffer, value)` | Append one integer byte from 0 through 255. Returns `kosong` on success. |
| `salin_byte` | `salin_byte(buffer)` | Return an independent copy. |

`jinis(buffer)` returns the type name `"byte"`.

## Argument and error behavior

- Index and byte arguments must be integer-kind numeric values. Booleans and floating-point values such as `1.0` are rejected.
- Indexes are zero-based and must be non-negative. Negative and out-of-range indexes produce `SOK_VM_INDEX_ERROR`.
- A byte outside 0..255 produces `SOK_VM_ARITHMETIC_ERROR`.
- Wrong value types produce `SOK_VM_TYPE_ERROR`; wrong argument counts produce `SOK_VM_ARITY_ERROR`.
- Allocation failure or exceeding the 64 MiB buffer limit is currently surfaced as `SOK_VM_OUT_OF_MEMORY` by the native VM.
- Native VM errors stop the current execution and report the failing instruction offset; they are not catchable SOK values.

## Example

```sok
tetep data = jieun_byte()
tambah_byte(data, 0)
tambah_byte(data, 128)
tambah_byte(data, 255)

tulis panjang(data)       // 3
tulis baca_byte(data, 0)  // 0
tulis baca_byte(data, 1)  // 128
tulis baca_byte(data, 2)  // 255

tetep salinan = salin_byte(data)
tambah_byte(data, 42)
tulis panjang(salinan)    // 3
tulis panjang(data)       // 4
tulis jinis(data)         // byte
```

## Compatibility boundary

These builtins currently exist in the experimental native C11 VM only. They are not advertised as stable SOK language features until the Python reference interpreter and conformance suite implement the same binary-value contract. The native VM remains experimental and binary64-oriented; this addition does not change SOKBC v2, Gate B1 evidence, or the stable v0.1.0 compatibility matrix.

The host provides byte storage and ownership only. SOKBC v2 encoding/decoding algorithms remain the responsibility of future SOK source modules.
