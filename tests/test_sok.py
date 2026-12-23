import unittest

from sok.interpreter import Interpreter, SOKRuntimeError
from sok.parser import ParseError
from sok.lexer import Lexer, LexerError
from sok.__main__ import run_repl


class SOKTests(unittest.TestCase):
    def run_sok(self, source):
        output = []
        Interpreter(output.append).run(source)
        return output

    def test_print_string(self):
        self.assertEqual(self.run_sok('tulis "Halo"'), ["Halo"])

    def test_variables_and_assignment(self):
        self.assertEqual(self.run_sok("robah x = 4\nx = x * 3\ntulis x"), [12])

    def test_immutable_binding(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok("tetep x = 1\nx = 2")

    def test_condition_true(self):
        self.assertEqual(self.run_sok('mun 5 > 2 { tulis "enya" } lain { tulis "henteu" }'), ["enya"])

    def test_condition_false(self):
        self.assertEqual(self.run_sok('mun 1 > 2 { tulis "enya" } lain { tulis "henteu" }'), ["henteu"])

    def test_function_and_return(self):
        self.assertEqual(self.run_sok("fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(3, 4)"), [7])

    def test_function_without_return(self):
        self.assertEqual(self.run_sok('fungsi sapa() { tulis "hi" }\ntulis sapa()'), ["hi", None])

    def test_function_closure_reads_outer_binding(self):
        source = "tetep dasar = 10\nfungsi tambahkeun(x) { balikeun dasar + x }\ntulis tambahkeun(5)"
        self.assertEqual(self.run_sok(source), [15])

    def test_function_argument_count(self):
        with self.assertRaisesRegex(SOKRuntimeError, "Butuh 2 argumen"):
            self.run_sok("fungsi tambah(a, b) { balikeun a + b }\ntambah(1)")

    def test_call_non_function(self):
        with self.assertRaisesRegex(SOKRuntimeError, "lain fungsi"):
            self.run_sok("tetep angka = 3\nangka()")

    def test_return_outside_function(self):
        with self.assertRaisesRegex(SOKRuntimeError, "jero fungsi"):
            self.run_sok("balikeun 3")

    def test_assignment_updates_outer_mutable_binding(self):
        self.assertEqual(self.run_sok("robah angka = 1\nmun leres { angka = 8 }\ntulis angka"), [8])

    def test_if_block_has_local_scope(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu kapanggih"):
            self.run_sok("mun leres { robah lokal = 8 }\ntulis lokal")

    def test_salila_loop_repeats_until_condition_is_false(self):
        source = "robah angka = 0\nsalila angka < 3 {\n    tulis angka\n    angka = angka + 1\n}\ntulis angka"
        self.assertEqual(self.run_sok(source), [0, 1, 2, 3])

    def test_salila_loop_can_run_zero_times(self):
        self.assertEqual(self.run_sok("salila salah { tulis 99 }\ntulis 1"), [1])

    def test_return_propagates_out_of_salila_loop(self):
        source = "fungsi manggihan() {\n    robah angka = 0\n    salila leres { balikeun angka }\n}\ntulis manggihan()"
        self.assertEqual(self.run_sok(source), [0])

    def test_keur_iterates_over_list(self):
        source = 'tetep buah = ["Apel", "Jeruk", "Mangga"]\nkeur item dina buah { tulis item }'
        self.assertEqual(self.run_sok(source), ["Apel", "Jeruk", "Mangga"])

    def test_keur_iterates_over_string_characters(self):
        self.assertEqual(self.run_sok('keur hurup dina "SOK" { tulis hurup }'), ["S", "O", "K"])

    def test_keur_loop_variable_has_local_scope(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu kapanggih"):
            self.run_sok("keur item dina [1] { tulis item }\ntulis item")

    def test_keur_loop_variable_is_immutable(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu bisa dirobah"):
            self.run_sok("keur item dina [1] { item = 2 }")

    def test_keur_rejects_non_iterable_value(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan list atawa teks"):
            self.run_sok("keur item dina 123 { tulis item }")

    def test_keur_empty_list_runs_zero_times(self):
        self.assertEqual(self.run_sok("keur item dina [] { tulis item }\ntulis 7"), [7])

    def test_keur_can_update_outer_mutable_binding(self):
        source = "robah total = 0\nkeur angka dina [1, 2, 3] { total = total + angka }\ntulis total"
        self.assertEqual(self.run_sok(source), [6])

    def test_list_literal_and_index(self):
        self.assertEqual(self.run_sok("tetep angka = [10, 20, 30]\ntulis angka[0]\ntulis angka[2]"), [10, 30])

    def test_list_index_assignment(self):
        self.assertEqual(self.run_sok("robah angka = [1, 2, 3]\nangka[1] = 99\ntulis angka[1]"), [99])

    def test_nested_list_index(self):
        self.assertEqual(self.run_sok("tetep data = [[1, 2], [3, 4]]\ntulis data[1][0]"), [3])

    def test_string_index(self):
        self.assertEqual(self.run_sok('tulis "SOK"[1]'), ["O"])

    def test_index_out_of_range_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok("tetep angka = [1]\ntulis angka[5]")

    def test_indexing_non_indexable_value_is_language_error(self):
        with self.assertRaisesRegex(SOKRuntimeError, "Indeks ngan bisa"):
            self.run_sok("tulis 123[0]")

    def test_assign_index_on_non_collection_is_language_error(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan list atawa kamus"):
            self.run_sok("tetep angka = 123\nangka[0] = 5")

    def test_dictionary_literal_and_key_read(self):
        source = 'tetep jalma = {"ngaran": "Ridwan", "umur": 24}\ntulis jalma["ngaran"]\ntulis jalma["umur"]'
        self.assertEqual(self.run_sok(source), ["Ridwan", 24])

    def test_empty_dictionary(self):
        self.assertEqual(self.run_sok("tetep data = {}\ntulis data"), [{}])

    def test_multiline_dictionary_literal(self):
        source = 'tetep jalma = {\n    "ngaran": "SOK",\n    "umur": 1,\n}\ntulis jalma["ngaran"]'
        self.assertEqual(self.run_sok(source), ["SOK"])

    def test_dictionary_key_assignment(self):
        self.assertEqual(self.run_sok('robah jalma = {"ngaran": "A"}\njalma["ngaran"] = "B"\ntulis jalma["ngaran"]'), ["B"])

    def test_nested_dictionary_and_list(self):
        source = 'tetep data = {"profil": {"ngaran": "SOK"}, "angka": [4, 5]}\ntulis data["profil"]["ngaran"]\ntulis data["angka"][1]'
        self.assertEqual(self.run_sok(source), ["SOK", 5])

    def test_dictionary_missing_key_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok('tetep data = {"a": 1}\ntulis data["teu aya"]')

    def test_dictionary_rejects_unhashable_key(self):
        with self.assertRaisesRegex(SOKRuntimeError, "Konci kamus"):
            self.run_sok('tetep data = {[1, 2]: "teu valid"}')

    def test_dictionary_duplicate_key_uses_last_value(self):
        self.assertEqual(self.run_sok('tetep data = {"a": 1, "a": 2}\ntulis data["a"]'), [2])

    def test_panjang_builtin_for_string_list_and_dictionary(self):
        source = 'tulis panjang("SOK")\ntulis panjang([1, 2, 3])\ntulis panjang({"a": 1, "b": 2})'
        self.assertEqual(self.run_sok(source), [3, 3, 2])

    def test_konci_builtin_returns_dictionary_keys(self):
        self.assertEqual(self.run_sok('tulis konci({"a": 1, "b": 2})'), [["a", "b"]])

    def test_nilai_builtin_returns_dictionary_values(self):
        self.assertEqual(self.run_sok('tulis nilai({"a": 1, "b": 2})'), [[1, 2]])

    def test_jinis_builtin_reports_runtime_types(self):
        source = 'tulis jinis(12)\ntulis jinis("SOK")\ntulis jinis(leres)\ntulis jinis(kosong)\ntulis jinis([])\ntulis jinis({})'
        self.assertEqual(self.run_sok(source), ["angka", "teks", "boolean", "kosong", "list", "kamus"])

    def test_builtin_rejects_wrong_argument_count(self):
        with self.assertRaisesRegex(SOKRuntimeError, "butuh 1 argumen"):
            self.run_sok("panjang()")

    def test_panjang_rejects_unsupported_value(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima"):
            self.run_sok("panjang(leres)")

    def test_dictionary_builtins_reject_non_dictionary(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima kamus"):
            self.run_sok("konci([1, 2])")

    def test_builtin_names_are_immutable(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu bisa dirobah"):
            self.run_sok("panjang = 10")

    def test_sundanese_logical_operators(self):
        source = """tulis leres jeung leres
tulis leres jeung salah
tulis salah atawa leres
tulis salah atawa salah
tulis teu leres
tulis teu salah"""
        self.assertEqual(self.run_sok(source), [True, False, True, False, False, True])

    def test_logical_operator_precedence(self):
        self.assertEqual(self.run_sok("tulis salah atawa leres jeung salah"), [False])
        self.assertEqual(self.run_sok("tulis (salah atawa leres) jeung leres"), [True])

    def test_logical_operators_short_circuit(self):
        source = """fungsi gagal() { balikeun 1 / 0 }
tulis salah jeung gagal()
tulis leres atawa gagal()"""
        self.assertEqual(self.run_sok(source), [False, True])

    def test_logical_operators_use_truthiness_and_return_booleans(self):
        source = """tulis 0 atawa "enya"
tulis 1 jeung "enya" """
        self.assertEqual(self.run_sok(source), [True, True])

    def test_precedence(self):
        self.assertEqual(self.run_sok("tulis 2 + 3 * 4"), [14])

    def test_boolean_and_null(self):
        self.assertEqual(self.run_sok("tulis leres\ntulis salah\ntulis kosong"), [True, False, None])

    def test_unary_type_error_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok('tulis -"teks"')

    def test_division_by_zero_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok("tulis 5 / 0")

    def test_parse_error(self):
        with self.assertRaises(ParseError):
            self.run_sok("tulis )")

    def test_parser_rejects_adjacent_top_level_statements(self):
        with self.assertRaises(ParseError):
            self.run_sok("tulis 1 tulis 2")

    def test_parser_rejects_adjacent_statements_inside_block(self):
        with self.assertRaises(ParseError):
            self.run_sok("mun leres { tulis 1 tulis 2 }")

    def test_parser_allows_single_statement_on_one_line_block(self):
        self.assertEqual(self.run_sok("mun leres { tulis 1 }"), [1])

    def test_parser_allows_newline_separated_block_statements(self):
        self.assertEqual(self.run_sok("mun leres {\n tulis 1\n tulis 2\n}"), [1, 2])

    def test_parser_preserves_newline_after_if_without_else(self):
        self.assertEqual(self.run_sok("mun leres { tulis 1 }\ntulis 2"), [1, 2])

    def test_parser_accepts_else_on_following_line(self):
        source = "mun salah { tulis 1 }\n\nlain { tulis 2 }\ntulis 3"
        self.assertEqual(self.run_sok(source), [2, 3])

    def test_asupkeun_appends_to_mutable_list(self):
        source = "robah angka = [1, 2]\nasupkeun(angka, 3)\ntulis angka"
        self.assertEqual(self.run_sok(source), [[1, 2, 3]])

    def test_asupkeun_returns_null(self):
        self.assertEqual(self.run_sok("tulis asupkeun([], 5)"), [None])

    def test_cabut_removes_and_returns_item(self):
        source = "robah angka = [10, 20, 30]\ntulis cabut(angka, 1)\ntulis angka"
        self.assertEqual(self.run_sok(source), [20, [10, 30]])

    def test_cabut_rejects_invalid_index(self):
        with self.assertRaisesRegex(SOKRuntimeError, "di luar jangkauan"):
            self.run_sok("cabut([1], 5)")

    def test_cabut_requires_integer_index(self):
        with self.assertRaisesRegex(SOKRuntimeError, "angka bulat"):
            self.run_sok('cabut([1], "0")')

    def test_gedekeun_and_leutikkeun_transform_text(self):
        self.assertEqual(self.run_sok('tulis gedekeun("Sok")\ntulis leutikkeun("SOK")'), ["SOK", "sok"])

    def test_potong_splits_text_into_list(self):
        self.assertEqual(self.run_sok('tulis potong("apel,jeruk,mangga", ",")'), [["apel", "jeruk", "mangga"]])

    def test_string_builtins_reject_non_text(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima teks"):
            self.run_sok("gedekeun(123)")

    def test_collection_builtins_reject_wrong_argument_count(self):
        with self.assertRaisesRegex(SOKRuntimeError, "butuh 2 argumen"):
            self.run_sok("asupkeun([])")

    def test_new_builtin_names_are_immutable(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu bisa dirobah"):
            self.run_sok("gedekeun = 1")



    def test_math_builtins(self):
        source = "tulis mutlak(-4.5)\ntulis buleudkeun(2.5)\ntulis buleudkeun(-2.5)\ntulis handap(3.9)\ntulis luhur(3.1)"
        self.assertEqual(self.run_sok(source), [4.5, 3, -3, 3, 4])

    def test_list_extreme_builtins(self):
        self.assertEqual(self.run_sok("tulis pangluhurna([3, 9, 2])\ntulis panghandapna([3, 9, 2])"), [9, 2])

    def test_text_standard_builtins(self):
        source = 'tulis rapihkeun("  SOK  ")\ntulis ganti("halo dunya", "dunya", "SOK")\ntulis aya("halo dunya", "dunya")\ntulis aya("halo", "xyz")'
        self.assertEqual(self.run_sok(source), ["SOK", "halo SOK", True, False])

    def test_type_conversion_builtins(self):
        source = 'tulis kana_teks(24)\ntulis kana_teks(leres)\ntulis kana_teks(kosong)\ntulis kana_angka("12")\ntulis kana_angka("3.5")'
        self.assertEqual(self.run_sok(source), ["24", "leres", "kosong", 12, 3.5])

    def test_math_builtins_reject_boolean(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima angka"):
            self.run_sok("mutlak(leres)")

    def test_extreme_builtins_reject_empty_or_non_numeric_lists(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu kosong"):
            self.run_sok("pangluhurna([])")
        with self.assertRaisesRegex(SOKRuntimeError, "list angka"):
            self.run_sok('panghandapna([1, "dua"])')

    def test_text_builtins_validate_argument_types(self):
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima teks"):
            self.run_sok("rapihkeun(12)")
        with self.assertRaisesRegex(SOKRuntimeError, "tilu teks"):
            self.run_sok('ganti("a", "a", 1)')

    def test_conversion_builtins_reject_invalid_values(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu bisa dirobah"):
            self.run_sok('kana_angka("lain angka")')
        with self.assertRaisesRegex(SOKRuntimeError, "ngan narima angka"):
            self.run_sok("kana_teks([])")

    def test_new_standard_library_names_are_immutable(self):
        for name in ("mutlak", "buleudkeun", "handap", "luhur", "pangluhurna", "panghandapna", "rapihkeun", "ganti", "aya", "kana_teks", "kana_angka"):
            with self.subTest(name=name):
                with self.assertRaises(SOKRuntimeError):
                    self.run_sok(f"{name} = 1")


class SOKDiagnosticTests(unittest.TestCase):
    def test_lexer_identifier_policy_is_ascii_plus_e_acute(self):
        tokens = Lexer("éclair").scan()
        self.assertEqual((tokens[0].kind, tokens[0].value), ("IDENT", "éclair"))
        for character in ("λ", "中", "ñ"):
            with self.subTest(character=character):
                with self.assertRaises(LexerError):
                    Lexer(character).scan()


    def test_lexer_rejects_non_ascii_digits(self):
        for digit in ("١", "²"):
            with self.subTest(digit=digit):
                with self.assertRaises(LexerError) as caught:
                    Lexer("tulis " + digit).scan()
                self.assertEqual((caught.exception.line, caught.exception.column), (1, 7))

    def test_lexer_unknown_character_reports_exact_location(self):
        with self.assertRaises(LexerError) as caught:
            Lexer('tulis 1\n  @').scan()
        self.assertEqual((caught.exception.line, caught.exception.column), (2, 3))
        self.assertIn("line 2, column 3", str(caught.exception))

    def test_lexer_unterminated_string_reports_start_location(self):
        with self.assertRaises(LexerError) as caught:
            Lexer('tulis "teu réngsé').scan()
        self.assertEqual((caught.exception.line, caught.exception.column), (1, 7))
        self.assertIn("line 1, column 7", str(caught.exception))

    def test_parser_unexpected_token_reports_exact_location(self):
        with self.assertRaises(ParseError) as caught:
            Interpreter().run('tulis 1\n  tulis )')
        self.assertEqual((caught.exception.line, caught.exception.column), (2, 9))
        self.assertIn("line 2, column 9", str(caught.exception))

    def test_parser_missing_block_close_reports_eof_location(self):
        with self.assertRaises(ParseError) as caught:
            Interpreter().run('mun leres {\n  tulis 1')
        self.assertEqual((caught.exception.line, caught.exception.column), (2, 10))
        self.assertIn("line 2, column 10", str(caught.exception))

    def test_runtime_undefined_variable_reports_exact_location(self):
        with self.assertRaises(SOKRuntimeError) as caught:
            Interpreter().run("tulis 1\ntulis teu_aya")
        self.assertEqual((caught.exception.line, caught.exception.column), (2, 7))
        self.assertIn("line 2, column 7", str(caught.exception))

    def test_runtime_division_by_zero_reports_operator_location(self):
        with self.assertRaises(SOKRuntimeError) as caught:
            Interpreter().run("tulis 10 / 0")
        self.assertEqual((caught.exception.line, caught.exception.column), (1, 10))
        self.assertIn("division by zero", str(caught.exception))
        self.assertIn("tulis 10 / 0", str(caught.exception))
        self.assertIn("         ^", str(caught.exception))


class SOKREPLTests(unittest.TestCase):
    def run_session(self, lines):
        pending = iter(lines)
        output = []
        errors = []

        def read(prompt):
            try:
                return next(pending)
            except StopIteration:
                raise EOFError

        run_repl(read, output.append, errors.append)
        return output, errors

    def test_repl_keeps_variables_between_submissions(self):
        output, errors = self.run_session([
            'tetep ngaran = "SOK"', "tulis ngaran", "exit"
        ])
        self.assertEqual(output[-1], "SOK")
        self.assertEqual(errors, [])

    def test_repl_accepts_multiline_blocks(self):
        output, errors = self.run_session([
            "mun leres {", '    tulis "Halo"', "}", "exit"
        ])
        self.assertIn("Halo", output)
        self.assertEqual(errors, [])

    def test_repl_accepts_multiline_parentheses_and_lists(self):
        output, errors = self.run_session([
            "tulis (", "1 +", "2", ")", "tulis [", "3,", "4", "]", "exit"
        ])
        self.assertEqual(output[-2:], [3, [3, 4]])
        self.assertEqual(errors, [])

    def test_repl_accepts_multiline_calls_and_indexes(self):
        output, errors = self.run_session([
            "fungsi tambah(",
            "a,",
            "b",
            ") { balikeun a + b }",
            "tetep data = [10, 20]",
            "tulis tambah(",
            "1,",
            "2",
            ")",
            "tulis data[",
            "1",
            "]",
            "exit",
        ])
        self.assertEqual(output[-2:], [3, 20])
        self.assertEqual(errors, [])

    def test_repl_accepts_multiline_dictionary_and_string(self):
        output, errors = self.run_session([
            "tulis {",
            '"a":',
            "1,",
            '"b": 2',
            "}",
            'tulis "SOK',
            'dunya"',
            "exit",
        ])
        self.assertEqual(output[-2:], [{"a": 1, "b": 2}, "SOK\ndunya"])
        self.assertEqual(errors, [])

    def test_repl_recovers_after_runtime_error(self):
        output, errors = self.run_session([
            "tulis teu_aya", 'tulis "masih jalan"', "exit"
        ])
        self.assertIn("SOK runtime error at line 1, column 7", errors[0])
        self.assertIn("tulis teu_aya", errors[0])
        self.assertIn("^", errors[0])
        self.assertIn("masih jalan", output)

    def test_repl_function_error_uses_definition_source_excerpt(self):
        _, errors = self.run_session([
            "fungsi gagal() {", "  tulis teu_aya", "}", "gagal()", "exit"
        ])
        self.assertIn("line 2, column 9", errors[0])
        self.assertIn("  tulis teu_aya", errors[0])
        self.assertIn("        ^", errors[0])

    def test_repl_eof_with_incomplete_input_reports_error(self):
        _, errors = self.run_session(["mun leres {"])
        self.assertEqual(errors, ["SOK error: input teu lengkep."])

if __name__ == "__main__":
    unittest.main()
