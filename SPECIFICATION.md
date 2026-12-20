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
| `fungsi` | Declare a function |
| `balikeun` | Return a value from a function |
| `leres` | Boolean true |
| `salah` | Boolean false |
| `kosong` | Null value |

## 3. Variables

```sok
tetep ngaran = "SOK"
robah angka = 10
angka = angka + 5
tulis angka
```

A `tetep` binding cannot be reassigned. A `robah` binding can be reassigned.

## 4. Types

The initial runtime supports numbers, strings, booleans, and null. Integer and floating-point values use Python numeric representation in the reference interpreter.

## 5. Expressions and operators

Arithmetic: `+`, `-`, `*`, `/`, `%`  
Comparison: `==`, `!=`, `<`, `<=`, `>`, `>=`  
Unary: `-`, `!`

Operator precedence follows conventional arithmetic and comparison rules. Parentheses group expressions.

## 6. Conditions

```sok
mun angka > 10 {
    tulis "gedé"
} lain {
    tulis "leutik atawa sarua"
}
```

Conditions use truthiness in the initial interpreter.

## 7. Functions

```sok
fungsi tambah(a, b) {
    balikeun a + b
}
tulis tambah(2, 3)
```

Functions accept positional arguments. Returning without an expression is planned to produce `kosong`.

## 8. Comments

A line beginning with `#` is a comment.

## 9. Blocks and statement endings

Braces delimit blocks. Newlines are not significant to the parser; statements are separated by their grammar and braces. Semicolons are not required.

## 10. Errors

The interpreter should report source location and a useful message for lexical, syntax, and runtime errors. Error wording is not yet a stable API.

## 11. Compatibility

Until version 1.0, breaking changes are allowed and must be recorded in the changelog. The specification takes precedence over examples when they disagree.
