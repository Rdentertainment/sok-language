# Audit Tatabasa, Opcode, jeung Bukti Pungsi Bawaan

**Dasar audit:** `ebcba81b82ecb439c8a72ace0511101ea8945aa0`  
**Tujuan:** nyatet tatabasa rujukan anu ayeuna, parentah anu dipaké ku mesin bytecode ékspérimén, jeung bukti anu disadiakeun ku tés. Ieu catetan audit, lain jangji yén SOK 1.0 geus stabil.

## 1. Daptar tatabasa sumber

Tatabasa anu sabenerna dipaké ku program rujukan aya dina parser recursive-descent `src/sok/parser.py`, babarengan jeung tokenizer `src/sok/lexer.py`. Katerangan kontrak basana aya dina `SPECIFICATION.md`.

### Wangun léksikal

| Wangun | Paripolah juru basa rujukan | Buktina |
|---|---|---|
| Spasi | Spasi, tab, jeung carriage return teu dipaliré; garis anyar jadi pamisah pernyataan. | `src/sok/lexer.py`; `tests/test_sok.py` |
| Koméntar | `#` mupus sésa karakter nepi ka saméméh garis anyar salajengna. | `src/sok/lexer.py`; `SPECIFICATION.md` bagian 13 |
| Identifier | Mimiti ku hurup ASCII, garis handap, atawa `é`; saterusna bisa ditambahan angka ASCII. | `test_lexer_identifier_policy_is_ascii_plus_e_acute`, `test_lexer_rejects_non_ascii_digits` |
| Angka | Angka bulat desimal atawa pecahan anu boga angka dina dua sisi titik. Wangun éksponén jeung titik di awal henteu kabaca. | `src/sok/lexer.py` |
| Téks | Bisa maké tanda petik tunggal atawa ganda; backslash ngarobah `n`, `t`, `r`, ari escape séjénna jadi karakter éta sorangan. | `src/sok/lexer.py`; `test_lexer_unterminated_string_reports_start_location` |
| Operator/tanda | `+ - * / % ( ) { } [ ] , = < > ! :`; babandingan dua karakter nyaéta `== != <= >=`. | `src/sok/lexer.py` |
| Kecap konci | `tulis tetep robah mun lain salila keur dina fungsi balikeun leres salah kosong jeung atawa teu paké`. | `src/sok/lexer.py` |

Juru basa rujukan henteu nganggap sakabéh hurup Unicode minangka karakter identifier. Eusi téks Unicode mangrupa hal séjén; palaksanaan asli boga wates tambahan anu dijelaskeun dina `NATIVE_RUNTIME_SPEC.md`.

### Wangun pernyataan jeung éksprési

Parser ngarojong wangun pernyataan ieu:

- `paké IDENT` — ngamuat modul lokal.
- `tulis expression` — mintonkeun hasil.
- `tetep IDENT = expression` jeung `robah IDENT = expression` — nyieun variabel anu teu bisa dirobah jeung anu bisa dirobah.
- `IDENT = expression` — ngarobah eusi variabel anu geus aya sarta bisa dirobah.
- `expression[index] = expression` — ngarobah eusi dumasar indéks; tujuanana kudu mangrupa éksprési indéks.
- `mun expression { block }` kalayan pilihan `lain { block }`.
- `salila expression { block }`.
- `keur IDENT dina expression { block }`.
- `fungsi IDENT ( parameters? ) { block }`.
- `balikeun` kalayan éksprési anu bisa dikosongkeun.
- Pernyataan éksprési.

Blok diwatesan ku kurung kurawal. Pernyataan dipisahkeun ku garis anyar; titik koma henteu dipaké minangka pamisah pernyataan. Hiji pernyataan meunang ditulis dina hiji blok sakaligus, tapi sababaraha pernyataan dina blok kudu dipisahkeun ku garis anyar.

Tingkat prioritas éksprési ti panghandapna nepi ka pangluhurna:

1. `atawa`
2. `jeung`
3. `== !=`
4. `< <= > >=`
5. `+ -`
6. `* / %`
7. Operator hareup `-`, `!`, jeung `teu`
8. Nelepon fungsi jeung nyokot indéks, bisa diruntuykeun ti kénca ka katuhu

Éksprési dasar nyaéta angka, téks, `leres`, `salah`, `kosong`, identifier, éksprési dina kurung, daptar, jeung kamus. Nelepon fungsi jeung nyokot indéks bisa diruntuykeun. Kamus bisa ngandung garis anyar minangka pamisah sarta koma pamungkas. Daptar ogé bisa maké koma pamungkas.

Bukti langsung pikeun parser jeung lexer aya dina `tests/test_sok.py`: `test_precedence`, `test_logical_operator_precedence`, `test_parser_rejects_adjacent_top_level_statements`, `test_parser_rejects_adjacent_statements_inside_block`, `test_parser_allows_single_statement_on_one_line_block`, `test_parser_allows_newline_separated_block_statements`, `test_parser_preserves_newline_after_if_without_else`, jeung `test_parser_accepts_else_on_following_line`. Uji lokasi kasalahan aya dina tés `test_*_reports_exact_location` dina berkas anu sarua.

## 2. Kontrak juru basa rujukan jeung bukti tés

Juru basa rujukan Python jadi patokan harti basa. Paripolah ieu boga bukti tés unit atawa tés kasaluyuan basa:

| Kulawarga fitur | Buktina |
|---|---|
| Kaluaran, deklarasi, parobahan, jeung sipat teu bisa dirobah | `tests/test_sok.py::test_print_string`, `test_variables_and_assignment`, `test_immutable_binding` |
| Kaayaan jeung wengkuan blok | `test_condition_true`, `test_condition_false`, `test_if_block_has_local_scope` |
| Fungsi, closure, jumlah argumen, jeung balikkeun | `test_function_and_return`, `test_function_without_return`, `test_function_closure_reads_outer_binding`, `test_function_argument_count`, `test_return_outside_function` |
| `salila` jeung `keur` | `test_salila_loop_repeats_until_condition_is_false`, `test_salila_loop_can_run_zero_times`, `test_keur_iterates_over_list`, `test_keur_iterates_over_string_characters`, `test_keur_loop_variable_is_immutable`, `test_keur_rejects_non_iterable_value` |
| Daptar, téks, kamus, indéks, jeung parobahan eusi | `test_list_literal_and_index`, `test_nested_list_index`, `test_string_index`, `test_dictionary_literal_and_key_read`, `test_dictionary_key_assignment`, `test_dictionary_duplicate_key_uses_last_value`, `test_dictionary_rejects_unhashable_key` |
| Prioritas logika jeung eureun pondok | `test_sundanese_logical_operators`, `test_logical_operator_precedence`, `test_logical_operators_short_circuit`, `test_logical_operators_use_truthiness_and_return_booleans` |
| Kasalahan jeung posisi sumber | `test_unary_type_error_is_language_error`, `test_division_by_zero_is_language_error`, sarta tés lexer/parser/runtime anu ngaranna `test_*_reports_exact_location` |
| REPL: ingetan jeung mulang deui sanggeus kasalahan | `test_repl_keeps_variables_between_submissions`, `test_repl_accepts_multiline_blocks`, `test_repl_recovers_after_runtime_error`, `test_repl_eof_with_incomplete_input_reports_error` |
| Ngamuat modul jeung ngawatesan jalur | `tests/conformance/test_language_contract.py::test_imported_module_exports_functions_and_values`, `test_repeated_import_executes_module_only_once`, `test_missing_module_is_a_runtime_error`, `test_circular_module_import_is_rejected`, `test_module_name_collision_is_rejected`, `test_module_symlink_cannot_escape_project_directory` |

## 3. Daptar API pungsi bawaan

Juru basa rujukan ngadaptarkeun 20 ngaran pungsi bawaan anu teu bisa ditindih. Ngaran jeung katerangan di handap mangrupa bagian tina kontrak draf. Rujukan tés aya dina `tests/test_sok.py`, iwal lamun disebutkeun séjén.

| Pungsi bawaan | Kontrak juru basa rujukan | Bukti langsung |
|---|---|---|
| `panjang(value)` | Panjang téks, daptar, atawa kamus | `test_panjang_builtin_for_string_list_and_dictionary` |
| `konci(dictionary)` | Konci kamus nurutkeun urutan diasupkeun | `test_konci_builtin_returns_dictionary_keys` |
| `nilai(dictionary)` | Eusi kamus nurutkeun urutan diasupkeun | `test_nilai_builtin_returns_dictionary_values` |
| `jinis(value)` | Ngaran jinis data dina basa SOK | `test_jinis_builtin_reports_runtime_types` |
| `asupkeun(list, value)` | Nambahkeun eusi; mulangkeun kosong | `test_asupkeun_appends_to_mutable_list`, `test_asupkeun_returns_null` |
| `cabut(list, index)` | Miceun sarta mulangkeun eusi dina indéks | `test_cabut_removes_and_returns_item`, `test_cabut_rejects_invalid_index`, `test_cabut_requires_integer_index` |
| `gedekeun(text)`, `leutikkeun(text)` | Ngarobah jadi hurup gedé jeung leutik | `test_gedekeun_and_leutikkeun_transform_text` |
| `potong(text, separator)` | Motong téks jadi daptar | `test_potong_splits_text_into_list` |
| `mutlak(number)` | Nilai mutlak | `test_math_builtins` |
| `buleudkeun(number)` | Ngabuleudkeun ka integer pangdeukeutna; angka satengah ngajauhan nol | `test_math_builtins` |
| `handap(number)`, `luhur(number)` | Ngabuleudkeun ka handap jeung ka luhur | `test_math_builtins` |
| `pangluhurna(list)`, `panghandapna(list)` | Nilai panggedéna/pangleutikna tina daptar angka anu teu kosong | `test_list_extreme_builtins` |
| `rapihkeun(text)` | Miceun spasi di awal jeung tungtung téks | `test_text_standard_builtins` |
| `ganti(text, old, new)` | Ngaganti sakabéh bagian téks anu cocog | `test_text_standard_builtins` |
| `aya(text, part)` | Mariksa ayana bagian téks | `test_text_standard_builtins` |
| `kana_teks(value)` | Ngarobah nilai skalar anu dirojong jadi téks SOK | `test_type_conversion_builtins` |
| `kana_angka(text)` | Maca téks angka anu nilaina aya watesna | `test_type_conversion_builtins` |

Validasi jumlah argumen jeung jinis data diuji ku `test_builtin_rejects_wrong_argument_count`, `test_panjang_rejects_unsupported_value`, `test_dictionary_builtins_reject_non_dictionary`, `test_string_builtins_reject_non_text`, `test_collection_builtins_reject_wrong_argument_count`, `test_math_builtins_reject_boolean`, `test_extreme_builtins_reject_empty_or_non_numeric_lists`, `test_text_builtins_validate_argument_types`, jeung `test_conversion_builtins_reject_invalid_values`. Ngaran pungsi bawaan anu teu bisa ditindih diuji ku `test_builtin_names_are_immutable`, `test_new_builtin_names_are_immutable`, jeung `test_new_standard_library_names_are_immutable`.

Tés kasaluyuan tingkat basa ogé ngajalankeun sakabéh conto API anu didokuméntasikeun dina `tests/conformance/test_language_contract.py::test_documented_standard_library_math_text_and_conversion`.

## 4. Mesin bytecode Python anu ékspérimén

Mesin Python netepkeun vérsi bytecode dina mémori nomer 1 dina `src/sok/bytecode.py`. Kulawarga parentahna ngawengku:

`CONST`, `LOAD`, `DEFINE`, `STORE`, `MAKE_FUNCTION`, `PRINT`, `POP`, `ENTER_SCOPE`, `EXIT_SCOPE`, `DUP`, `TO_BOOL`, `NOT`, `NEG`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`, `JUMP`, `BINARY`, `BUILD_LIST`, `BUILD_DICT`, `GET_INDEX`, `STORE_INDEX`, `ITER_START`, `ITER_NEXT`, `CALL`, `RETURN`, jeung `HALT`.

Ieu susunan parentah dina mémori, lain format berkas native `.sokbc`. Tés langsung aya dina `tests/test_bytecode.py` pikeun nilai, alur kontrol, kumpulan data, fungsi, closure, rekursi, pamariksaan vérsi, disassembly, jeung lokasi sumber. Bukti bédana jeung juru basa rujukan dirumuskeun dina `tests/test_bytecode_conformance.py::PROGRAMS` jeung `test_supported_programs_match_reference_interpreter`; éta ngan sakumpulan program pilihan, lain bukti yén harti dua palaksanaan geus sarua sagemblengna. Hususna, impor modul henteu kaasup kana daptar program bédana éta.

## 5. Bytecode jeung palaksanaan asli C11 anu ékspérimén

Header bytecode native netepkeun format berkas vérsi 2 jeung daptar opcode dina `runtime/native/include/sok_bytecode.h`: `HALT`, `CONST`, `LOAD`, `DEFINE`, `STORE`, `MAKE_FUNCTION`, `PRINT`, `POP`, `ENTER_SCOPE`, `EXIT_SCOPE`, `DUP`, `TO_BOOL`, `NOT`, `NEG`, `JUMP_IF_FALSE`, `JUMP_IF_TRUE`, `JUMP`, `BINARY`, `BUILD_LIST`, `BUILD_DICT`, `GET_INDEX`, `STORE_INDEX`, `ITER_START`, `ITER_NEXT`, `CALL`, `RETURN`, jeung `IMPORT`.

Format native vérsi 2 mangrupa gambar binér anu disimpen, eusina tabel konstanta, parentah, prototipe fungsi, jeung peta sumber. Tés codec jeung validator aya dina `runtime/native/tests/test_bytecode.c`; tés VM, compiler, lexer, jeung parser aya dina berkas C anu saluyu. CI palaksanaan asli ogé ngawangun ku aturan C11 anu ketat sarta ngajalankeun AddressSanitizer jeung UndefinedBehaviorSanitizer. Tés masang native samentara jeung mariksa paréntah terminal ditambahkeun dina PR #165.

Mesin VM native ayeuna geus nyadiakeun `nilai(kamus)` sarta boga tés C langsung jeung conto tés bédana Python/native (PR #167). Eusi anu dipulangkeun nuturkeun urutan iterasi tabel hash anu sarua jeung `konci`; urutan iterasi kamus native henteu tangtu sarta henteu ngajangjikeun urutan diasupkeun saperti Python. Ku kituna kakurangan ayana pungsi geus diréngsékeun, tapi béda urutan masih jadi wates kasaluyuan anu kudu dipikanyaho. Palaksanaan asli ogé boga béda dina wangun angka, jinis konci kamus, Unicode, tampilan, jeung diagnostik. Bukti tés native kudu ditilik tina tés C; tés Python henteu ngabuktikeun yén palaksanaan native geus saluyu.

## 6. Pangaruh kana rilis

- Juru basa rujukan Python tetep jadi patokan harti basa.
- Mesin bytecode Python jeung palaksanaan asli C11 tetep ékspérimén.
- Bytecode Python dina mémori vérsi 1 jeung bytecode native anu disimpen vérsi 2 mangrupa dua format anu béda sarta henteu silih cocog.
- Fitur dina juru basa rujukan henteu otomatis aya dina dua mesin VM.
- Ayana opcode atawa kode dispatch pungsi bawaan mangrupa bukti palaksanaan, tapi can cukup pikeun ngabuktikeun kasaluyuan.
- Tatabasa, daptar pungsi bawaan, jeung tés bédana anu ayeuna can cukup pikeun netepkeun kontrak stabil vérsi 1.0.

**Hasil audit: daptar fitur geus didokuméntasikeun, tapi sarat kontrak vérsi 1.0 tetep can réngsé.** Pagawéan salajengna nyaéta ngaréngsékeun béda rojongan anu geus kapanggih atawa ngawatesanana sacara écés, nambahan tés bédana unggal palaksanaan, sarta mariksa deui bagian tatabasa jeung API anu can écés saméméh jangji kasaluyuan dikonci.

## Bacaan salajengna

- [Katerangan basa Sunda](katerangan-basa.md)
- [Matriks palaksanaan jeung kamapanjuran](matriks-palaksanaan.md)
- [Rujukan paréntah terminal](rujukan-paréntah.md)
- [Kesiapan rilis](https://github.com/Rdentertainment/sok-language/blob/main/RELEASE_READINESS.md)
