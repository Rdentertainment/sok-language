# Grammar, Opcode, and Built-in Evidence Audit

**Audit baseline:** `ebcba81b82ecb439c8a72ace0511101ea8945aa0`  
**Purpose:** record what the current reference grammar defines, what the experimental VMs encode, and where tests provide direct evidence. This is an audit snapshot, not a SOK 1.0 stability promise.

## 1. Source grammar inventory

The authoritative executable grammar is the recursive-descent parser in `src/sok/parser.py`, paired with tokenization in `src/sok/lexer.py`. The language-level contract is described in `SPECIFICATION.md`.

### Lexical forms

| Form | Current reference behavior | Evidence |
|---|---|---|
| Whitespace | Spaces, tabs, and carriage returns are ignored; newline tokens separate statements. | `src/sok/lexer.py`; `tests/test_sok.py` |
| Comments | `#` consumes characters through, but not including, the next newline. | `src/sok/lexer.py`; `SPECIFICATION.md` §13 |
| Identifiers | Start with ASCII letters, underscore, or `é`; continue with those plus ASCII digits. | `test_lexer_identifier_policy_is_ascii_plus_e_acute`, `test_lexer_rejects_non_ascii_digits` |
| Numbers | Decimal integers, or decimal fractions with digits on both sides of the dot. No exponent or leading-dot syntax is tokenized. | `src/sok/lexer.py` |
| Strings | Single- or double-quoted; backslash escapes `n`, `t`, `r`, and otherwise inserts the escaped character. | `src/sok/lexer.py`; `test_lexer_unterminated_string_reports_start_location` |
| Operators/punctuation | `+ - * / % ( ) { } [ ] , = < > ! :`; paired comparisons are `== != <= >=`. | `src/sok/lexer.py` |
| Keywords | `tulis tetep robah mun lain salila keur dina fungsi balikeun leres salah kosong jeung atawa teu paké`. | `src/sok/lexer.py` |

The reference lexer intentionally does not treat arbitrary Unicode letters as identifier characters. Unicode string content is a separate matter; native Unicode behavior has additional limitations documented in `NATIVE_RUNTIME_SPEC.md`.

### Statement and expression forms

The parser implements these statement forms:

- `paké IDENT` — local module import.
- `tulis expression` — output.
- `tetep IDENT = expression` and `robah IDENT = expression` — immutable and mutable bindings.
- `IDENT = expression` — rebinding an existing mutable binding.
- `expression[index] = expression` — indexed assignment; the target must parse as an index expression.
- `mun expression { block }` with optional `lain { block }`.
- `salila expression { block }`.
- `keur IDENT dina expression { block }`.
- `fungsi IDENT ( parameters? ) { block }`.
- `balikeun` with an optional expression.
- An expression statement.

Blocks use braces. Newline tokens separate statements; semicolons are not a statement separator. The parser permits a single statement in a one-line block, but multiple statements in one block require newline separation.

Expression precedence, from lowest to highest:

1. `atawa`
2. `jeung`
3. `== !=`
4. `< <= > >=`
5. `+ -`
6. `* / %`
7. Prefix unary `-`, `!`, and `teu`
8. Calls and indexing, chained left-to-right

Primary expressions are numbers, strings, `leres`, `salah`, `kosong`, identifiers, parenthesized expressions, list literals, and dictionary literals. Calls and indexing may be chained. Dictionary literals allow newline separators and a trailing comma. List literals allow a trailing comma.

Direct parser/lexer evidence is in `tests/test_sok.py`: `test_precedence`, `test_logical_operator_precedence`, `test_parser_rejects_adjacent_top_level_statements`, `test_parser_rejects_adjacent_statements_inside_block`, `test_parser_allows_single_statement_on_one_line_block`, `test_parser_allows_newline_separated_block_statements`, `test_parser_preserves_newline_after_if_without_else`, and `test_parser_accepts_else_on_following_line`. Location diagnostics are covered by the `test_*_reports_exact_location` tests in the same file.

## 2. Reference interpreter contract and test evidence

The reference interpreter is the semantic authority. The following behaviors have explicit unit or language-level conformance coverage:

| Feature family | Evidence |
|---|---|
| Output, declarations, assignment, immutability | `tests/test_sok.py::test_print_string`, `test_variables_and_assignment`, `test_immutable_binding` |
| Conditions and block scope | `test_condition_true`, `test_condition_false`, `test_if_block_has_local_scope` |
| Functions, closures, arity, return | `test_function_and_return`, `test_function_without_return`, `test_function_closure_reads_outer_binding`, `test_function_argument_count`, `test_return_outside_function` |
| `salila` and `keur` | `test_salila_loop_repeats_until_condition_is_false`, `test_salila_loop_can_run_zero_times`, `test_keur_iterates_over_list`, `test_keur_iterates_over_string_characters`, `test_keur_loop_variable_is_immutable`, `test_keur_rejects_non_iterable_value` |
| Lists, strings, dictionaries, indexing and mutation | `test_list_literal_and_index`, `test_nested_list_index`, `test_string_index`, `test_dictionary_literal_and_key_read`, `test_dictionary_key_assignment`, `test_dictionary_duplicate_key_uses_last_value`, `test_dictionary_rejects_unhashable_key` |
| Logical precedence and short-circuit | `test_sundanese_logical_operators`, `test_logical_operator_precedence`, `test_logical_operators_short_circuit`, `test_logical_operators_use_truthiness_and_return_booleans` |
| Error behavior and source positions | `test_unary_type_error_is_language_error`, `test_division_by_zero_is_language_error`, lexer/parser/runtime `test_*_reports_exact_location` |
| REPL persistence and recovery | `test_repl_keeps_variables_between_submissions`, `test_repl_accepts_multiline_blocks`, `test_repl_recovers_after_runtime_error`, `test_repl_eof_with_incomplete_input_reports_error` |
| Module loading and confinement | `tests/conformance/test_language_contract.py::test_imported_module_exports_functions_and_values`, `test_repeated_import_executes_module_only_once`, `test_missing_module_is_a_runtime_error`, `test_circular_module_import_is_rejected`, `test_module_name_collision_is_rejected`, `test_module_symlink_cannot_escape_project_directory` |

## 3. Built-in API inventory

The reference interpreter registers 20 immutable global built-in names. The names below are part of the draft contract. The test references are direct tests in `tests/test_sok.py` unless otherwise stated.

| Built-in | Reference contract | Direct evidence |
|---|---|---|
| `panjang(value)` | Length of text, list, or dictionary | `test_panjang_builtin_for_string_list_and_dictionary` |
| `konci(dictionary)` | Keys in insertion order | `test_konci_builtin_returns_dictionary_keys` |
| `nilai(dictionary)` | Values in insertion order | `test_nilai_builtin_returns_dictionary_values` |
| `jinis(value)` | SOK type-name string | `test_jinis_builtin_reports_runtime_types` |
| `asupkeun(list, value)` | Append; return null | `test_asupkeun_appends_to_mutable_list`, `test_asupkeun_returns_null` |
| `cabut(list, index)` | Remove and return indexed item | `test_cabut_removes_and_returns_item`, `test_cabut_rejects_invalid_index`, `test_cabut_requires_integer_index` |
| `gedekeun(text)`, `leutikkeun(text)` | Uppercase and lowercase | `test_gedekeun_and_leutikkeun_transform_text` |
| `potong(text, separator)` | Split into a list | `test_potong_splits_text_into_list` |
| `mutlak(number)` | Absolute value | `test_math_builtins` |
| `buleudkeun(number)` | Nearest integer, halves away from zero | `test_math_builtins` |
| `handap(number)`, `luhur(number)` | Floor and ceiling | `test_math_builtins` |
| `pangluhurna(list)`, `panghandapna(list)` | Maximum/minimum of non-empty numeric list | `test_list_extreme_builtins` |
| `rapihkeun(text)` | Trim surrounding whitespace | `test_text_standard_builtins` |
| `ganti(text, old, new)` | Replace all occurrences | `test_text_standard_builtins` |
| `aya(text, part)` | Substring membership | `test_text_standard_builtins` |
| `kana_teks(value)` | Convert supported scalar to SOK text | `test_type_conversion_builtins` |
| `kana_angka(text)` | Parse finite numeric text | `test_type_conversion_builtins` |

Argument validation and invalid-input boundaries are tested by `test_builtin_rejects_wrong_argument_count`, `test_panjang_rejects_unsupported_value`, `test_dictionary_builtins_reject_non_dictionary`, `test_string_builtins_reject_non_text`, `test_collection_builtins_reject_wrong_argument_count`, `test_math_builtins_reject_boolean`, `test_extreme_builtins_reject_empty_or_non_numeric_lists`, `test_text_builtins_validate_argument_types`, and `test_conversion_builtins_reject_invalid_values`. Built-in immutability is covered by `test_builtin_names_are_immutable`, `test_new_builtin_names_are_immutable`, and `test_new_standard_library_names_are_immutable`.

The language-level suite also exercises the full documented set in `tests/conformance/test_language_contract.py::test_documented_standard_library_math_text_and_conversion`.

## 4. Experimental Python bytecode VM

The Python-hosted VM declares in-memory format version 1 in `src/sok/bytecode.py`. Its instruction families include:

`CONST`, `LOAD`, `DEFINE`, `STORE`, `MAKE_FUNCTION`, `PRINT`, `POP`, `ENTER_SCOPE`, `EXIT_SCOPE`, `DUP`, `TO_BOOL`, `NOT`, `NEG`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`, `JUMP`, `BINARY`, `BUILD_LIST`, `BUILD_DICT`, `GET_INDEX`, `STORE_INDEX`, `ITER_START`, `ITER_NEXT`, `CALL`, `RETURN`, and `HALT`.

This is an internal in-memory instruction set, not the serialized native `.sokbc` format. Direct tests include `tests/test_bytecode.py` for literals, control flow, collections, functions, closures, recursion, version validation, disassembly, and source locations. Differential coverage is defined in `tests/test_bytecode_conformance.py::PROGRAMS` and `test_supported_programs_match_reference_interpreter`; it is a selected program set, not proof of full semantic parity. In particular, module imports are not listed in that differential program set.

## 5. Experimental native C11 bytecode and runtime

The native serialized bytecode header defines format version 2 and an opcode enum in `runtime/native/include/sok_bytecode.h`: `HALT`, `CONST`, `LOAD`, `DEFINE`, `STORE`, `MAKE_FUNCTION`, `PRINT`, `POP`, `ENTER_SCOPE`, `EXIT_SCOPE`, `DUP`, `TO_BOOL`, `NOT`, `NEG`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`, `JUMP`, `BINARY`, `BUILD_LIST`, `BUILD_DICT`, `GET_INDEX`, `STORE_INDEX`, `ITER_START`, `ITER_NEXT`, `CALL`, `RETURN`, and `IMPORT`.

The native version-2 format is a serialized binary image with constants, instructions, function prototypes, and source-map tables. Codec and validator coverage is in `runtime/native/tests/test_bytecode.c`; VM/compiler/lexer/parser coverage is in the corresponding C test files. The native runtime CI additionally builds with strict C11 warnings and AddressSanitizer/UndefinedBehaviorSanitizer. The native staged-install CLI smoke test was added in PR #165.

The native VM now exposes `nilai(dictionary)` and has direct C VM coverage plus a Python/native differential smoke case (PR #167). Its values follow the same hash-table iteration sequence as native `konci`; native dictionary iteration order remains unspecified and does not promise Python insertion order. The built-in's availability gap is closed, but its ordering semantics remain a documented parity boundary. The native runtime also differs in numeric representation, dictionary key types, Unicode, display, and diagnostics. Native test coverage must be read from the C test suite; Python reference tests do not establish native conformance.

## 6. Release implications

- The Python reference interpreter remains the semantic authority.
- The Python bytecode VM and native C11 runtime remain experimental.
- Python in-memory bytecode v1 and native serialized bytecode v2 are distinct, incompatible formats.
- A source-level feature in the reference interpreter is not automatically available in either VM.
- Presence of an opcode or built-in dispatch case is implementation evidence, not sufficient conformance evidence.
- The current grammar, built-in inventory, and differential tests do not justify freezing a stable 1.0 contract yet.

**Audit result: the inventory is documented, but the v1.0 contract gate remains open.** The next required work is to close verified parity gaps or explicitly scope them out, expand target-specific differential tests, and review unresolved grammar/API ambiguities before freezing compatibility guarantees.

## Further reading

- [English language reference](language-reference.md)
- [English implementation matrix](implementation-matrix.md)
- [English CLI reference](cli-reference.md)
- [Release readiness](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
