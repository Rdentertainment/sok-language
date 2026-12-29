"""Language-level conformance tests for documented SOK behavior.

These tests intentionally execute complete .sok programs through the public
Interpreter API instead of testing lexer/parser implementation details.
"""

import os
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from sok.interpreter import Interpreter, SOKRuntimeError
from sok.parser import ParseError


class SOKConformanceTests(unittest.TestCase):
    def run_program(self, source):
        output = []
        Interpreter(output.append).run(source)
        return output

    def test_documented_programs_match_expected_output(self):
        programs = [
            (
                "variables and arithmetic",
                """
                tetep ngaran = "SOK"
                robah angka = 6
                angka = angka * 7
                tulis ngaran
                tulis angka
                """,
                ["SOK", 42],
            ),
            (
                "conditions and truth values",
                """
                mun 5 > 2 {
                    tulis leres
                } lain {
                    tulis salah
                }
                """,
                [True],
            ),
            (
                "functions and return",
                """
                fungsi tambah(a, b) {
                    balikeun a + b
                }
                tulis tambah(19, 23)
                """,
                [42],
            ),
            (
                "while loop and outer mutation",
                """
                robah jumlah = 0
                robah angka = 1
                salila angka <= 4 {
                    jumlah = jumlah + angka
                    angka = angka + 1
                }
                tulis jumlah
                """,
                [10],
            ),
            (
                "iteration over a list",
                """
                tetep buah = ["apel", "jeruk", "mangga"]
                keur item dina buah {
                    tulis item
                }
                """,
                ["apel", "jeruk", "mangga"],
            ),
            (
                "mutable list and dictionary values",
                """
                robah angka = [2, 4]
                asupkeun(angka, 6)
                angka[0] = 10
                robah profil = {"ngaran": "SOK"}
                profil["versi"] = 1
                tulis angka
                tulis profil["versi"]
                """,
                [[10, 4, 6], 1],
            ),
            (
                "built-in collection and text functions",
                """
                tulis panjang("SOK")
                tulis konci({"a": 1, "b": 2})
                tulis nilai({"a": 1, "b": 2})
                tulis gedekeun("sok")
                tulis leutikkeun("SOK")
                tulis potong("a,b", ",")
                """,
                [3, ["a", "b"], [1, 2], "SOK", "sok", ["a", "b"]],
            ),
        ]

        for name, source, expected in programs:
            with self.subTest(program=name):
                self.assertEqual(self.run_program(source), expected)


    def test_documented_standard_library_math_text_and_conversion(self):
        source = """
        tulis mutlak(-8)
        tulis buleudkeun(2.5)
        tulis buleudkeun(-2.5)
        tulis handap(3.9)
        tulis luhur(3.1)
        tulis pangluhurna([3, 9, 2])
        tulis panghandapna([3, 9, 2])
        tulis rapihkeun("  SOK  ")
        tulis ganti("halo dunya", "dunya", "SOK")
        tulis aya("halo dunya", "dunya")
        tulis kana_teks(leres)
        tulis kana_angka("42")
        tulis kana_angka("3.5")
        """
        self.assertEqual(
            self.run_program(source),
            [8, 3, -3, 3, 4, 9, 2, "SOK", "halo SOK", True, "leres", 42, 3.5],
        )

    def test_logical_operators_follow_documented_precedence_and_short_circuit(self):
        source = """
        fungsi gagal() { balikeun 1 / 0 }
        tulis leres jeung teu salah
        tulis salah atawa leres jeung salah
        tulis salah jeung gagal()
        tulis leres atawa gagal()
        """
        self.assertEqual(self.run_program(source), [True, False, False, True])

    def test_closure_keeps_access_to_outer_binding(self):
        source = """
        tetep dasar = 30
        fungsi tambahkeun(angka) {
            balikeun dasar + angka
        }
        tulis tambahkeun(12)
        """
        self.assertEqual(self.run_program(source), [42])

    def test_immutable_binding_rejects_reassignment(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu bisa dirobah"):
            self.run_program("tetep angka = 1\nangka = 2")

    def test_undefined_name_is_a_language_runtime_error(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu kapanggih"):
            self.run_program("tulis canAya")

    def test_division_by_zero_is_a_language_runtime_error(self):
        with self.assertRaisesRegex(SOKRuntimeError, "division by zero"):
            self.run_program("tulis 10 / 0")


    def test_parse_failure_restores_source_path_before_repl_module_lookup(self):
        with TemporaryDirectory() as project, TemporaryDirectory() as repl_directory:
            project_root = Path(project)
            repl_root = Path(repl_directory)
            bad_file = project_root / "broken.sok"
            bad_file.write_text("tulis )", encoding="utf-8")
            (repl_root / "modul.sok").write_text(
                "tetep hasil = 42", encoding="utf-8"
            )

            output = []
            interpreter = Interpreter(output.append)
            with self.assertRaises(ParseError):
                interpreter.run("tulis )", source_path=bad_file)

            previous_directory = Path.cwd()
            try:
                import os
                os.chdir(repl_root)
                interpreter.run("paké modul\\ntulis hasil")
            finally:
                os.chdir(previous_directory)

            self.assertEqual(output, [42])

    def test_imported_module_exports_functions_and_values(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "matematika.sok").write_text(
                """tetep dasar = 40
fungsi tambah(a, b) { balikeun a + b }
""",
                encoding="utf-8",
            )
            main = root / "main.sok"
            source = """paké matematika
tulis tambah(dasar, 2)"""
            main.write_text(source, encoding="utf-8")
            output = []
            Interpreter(output.append).run(source, source_path=main)
            self.assertEqual(output, [42])

    def test_repeated_import_executes_module_only_once(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "sakali.sok").write_text(
                """tulis "dimuat"
robah jumlah = 1
""",
                encoding="utf-8",
            )
            main = root / "main.sok"
            source = """paké sakali
paké sakali
jumlah = jumlah + 1
tulis jumlah"""
            main.write_text(source, encoding="utf-8")
            output = []
            Interpreter(output.append).run(source, source_path=main)
            self.assertEqual(output, ["dimuat", 2])

    def test_nested_module_imports_resolve_from_each_importing_file(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "b.sok").write_text("tetep dasar = 40", encoding="utf-8")
            (root / "a.sok").write_text(
                "paké b\ntetep hasil = dasar + 2", encoding="utf-8"
            )
            main = root / "main.sok"
            source = "paké a\ntulis hasil"
            main.write_text(source, encoding="utf-8")
            output = []
            Interpreter(output.append).run(source, source_path=main)
            self.assertEqual(output, [42])

    def test_failed_module_import_can_be_retried_after_source_is_fixed(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            module = root / "modul.sok"
            module.write_text("paké canAya", encoding="utf-8")
            main = root / "main.sok"
            source = "paké modul"
            main.write_text(source, encoding="utf-8")
            output = []
            interpreter = Interpreter(output.append)
            with self.assertRaises(SOKRuntimeError):
                interpreter.run(source, source_path=main)

            module.write_text("tetep hasil = 42", encoding="utf-8")
            interpreter.run("paké modul\ntulis hasil", source_path=main)
            self.assertEqual(output, [42])

    def test_mutable_module_exports_are_shared_across_importing_scopes(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "data.sok").write_text(
                "robah angka = [1]", encoding="utf-8"
            )
            main = root / "main.sok"
            source = """paké data
fungsi mutasi() {
    paké data
    asupkeun(angka, 2)
}
mutasi()
tulis angka"""
            main.write_text(source, encoding="utf-8")
            output = []
            Interpreter(output.append).run(source, source_path=main)
            self.assertEqual(output, [[1, 2]])

    def test_missing_module_is_a_runtime_error(self):
        with TemporaryDirectory() as directory:
            main = Path(directory) / "main.sok"
            source = "paké teu_aya"
            main.write_text(source, encoding="utf-8")
            with self.assertRaisesRegex(SOKRuntimeError, "teu kapanggih"):
                Interpreter(lambda value: None).run(source, source_path=main)

    def test_repl_module_lookup_uses_current_working_directory_after_file_run(self):
        with TemporaryDirectory() as project, TemporaryDirectory() as repl_directory:
            project_root = Path(project)
            repl_root = Path(repl_directory)
            entry = project_root / "main.sok"
            entry.write_text('tulis "file"', encoding="utf-8")
            (repl_root / "repl_mod.sok").write_text(
                "tetep hasil = 42", encoding="utf-8"
            )

            output = []
            interpreter = Interpreter(output.append)
            original_directory = Path.cwd()
            try:
                os.chdir(project_root)
                interpreter.run('tulis "file"', source_path=entry)
                os.chdir(repl_root)
                interpreter.run("paké repl_mod\ntulis hasil")
            finally:
                os.chdir(original_directory)

            self.assertEqual(output, ["file", 42])

    def test_circular_module_import_is_rejected(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            main = root / "main.sok"
            (root / "a.sok").write_text("paké b", encoding="utf-8")
            (root / "b.sok").write_text("paké a", encoding="utf-8")
            source = "paké a"
            main.write_text(source, encoding="utf-8")
            with self.assertRaisesRegex(SOKRuntimeError, "Siklus impor"):
                Interpreter(lambda value: None).run(source, source_path=main)

    def test_module_name_collision_is_rejected(self):
        with TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "data.sok").write_text("tetep angka = 99", encoding="utf-8")
            main = root / "main.sok"
            source = """tetep angka = 1
paké data"""
            main.write_text(source, encoding="utf-8")
            with self.assertRaisesRegex(SOKRuntimeError, "bentrok"):
                Interpreter(lambda value: None).run(source, source_path=main)

    def test_module_symlink_cannot_escape_project_directory(self):
        with TemporaryDirectory() as directory, TemporaryDirectory() as outside:
            root = Path(directory)
            external = Path(outside) / "rahasia.sok"
            external.write_text('tulis "teu meunang"', encoding="utf-8")
            (root / "rahasia.sok").symlink_to(external)
            main = root / "main.sok"
            source = "paké rahasia"
            main.write_text(source, encoding="utf-8")
            with self.assertRaisesRegex(SOKRuntimeError, "kaluar tina"):
                Interpreter(lambda value: None).run(source, source_path=main)


    def test_every_documented_builtin_has_reference_conformance_coverage(self):
        source = """
        fungsi tambah(a, b) { balikeun a + b }
        tetep data = {"a": 10, "b": 20}
        robah angka = [3, 4]
        tulis panjang("SOK")
        tulis panjang(angka)
        tulis panjang(data)
        tulis konci(data)
        tulis nilai(data)
        tulis jinis(tambah)
        tulis jinis(data)
        asupkeun(angka, 5)
        tulis panjang(angka)
        tulis cabut(angka, 1)
        tulis angka
        tulis gedekeun("sok")
        tulis leutikkeun("SOK")
        tulis potong("a,b,c", ",")
        tulis mutlak(-4.5)
        tulis buleudkeun(2.5)
        tulis buleudkeun(-2.5)
        tulis handap(3.9)
        tulis luhur(3.1)
        tulis pangluhurna([3, 9, 2])
        tulis panghandapna([3, 9, 2])
        tulis rapihkeun("  SOK  ")
        tulis ganti("halo dunya", "dunya", "SOK")
        tulis aya("halo dunya", "dunya")
        tulis kana_teks(leres)
        tulis kana_teks(kosong)
        tulis kana_angka("42")
        tulis kana_angka("3.5")
        """
        self.assertEqual(
            self.run_program(source),
            [
                3, 2, 2, ["a", "b"], [10, 20], "fungsi", "kamus",
                3, 4, [3, 5], "SOK", "sok", ["a", "b", "c"],
                4.5, 3, -3, 3, 4, 9, 2, "SOK", "halo SOK", True,
                "leres", "kosong", 42, 3.5,
            ],
        )

    def test_reference_dictionary_builtins_preserve_insertion_order(self):
        source = """
        tetep data = {"katilu": 3, "kahiji": 1, "kadua": 2}
        tulis konci(data)
        tulis nilai(data)
        data["kahiji"] = 10
        tulis konci(data)
        tulis nilai(data)
        """
        self.assertEqual(
            self.run_program(source),
            [
                ["katilu", "kahiji", "kadua"],
                [3, 1, 2],
                ["katilu", "kahiji", "kadua"],
                [3, 10, 2],
            ],
        )

    def test_documented_builtins_reject_invalid_arguments(self):
        invalid_calls = (
            "panjang()",
            "panjang(leres)",
            "konci([])",
            "nilai([])",
            "jinis()",
            "asupkeun([], 1, 2)",
            "asupkeun(1, 2)",
            "cabut([], 0.5)",
            "gedekeun(1)",
            "leutikkeun(1)",
            'potong("a", 1)',
            "mutlak(leres)",
            "buleudkeun(leres)",
            "handap(leres)",
            "luhur(leres)",
            "pangluhurna([])",
            'panghandapna([1, "dua"])',
            "rapihkeun(1)",
            'ganti("a", "a", 1)',
            'aya("a", 1)',
            "kana_teks([])",
            'kana_angka("lain angka")',
        )
        for source in invalid_calls:
            with self.subTest(source=source):
                with self.assertRaises(SOKRuntimeError):
                    self.run_program(source)

        wrong_arity_calls = (
            "panjang()", "konci()", "nilai()", "jinis()",
            "asupkeun([])", "cabut([])", "gedekeun()", "leutikkeun()",
            'potong("a")', "mutlak()", "buleudkeun()", "handap()",
            "luhur()", "pangluhurna()", "panghandapna()", "rapihkeun()",
            'ganti("a", "b")', 'aya("a")', "kana_teks()", "kana_angka()",
        )
        for source in wrong_arity_calls:
            with self.subTest(wrong_arity=source):
                with self.assertRaises(SOKRuntimeError):
                    self.run_program(source)



    def test_string_literal_escape_sequences(self):
        source = r"""
        tulis "baris\nanyar"
        tulis 'kolom\tkadua'
        tulis "balik\rbaris"
        tulis "tanda \"petik\""
        tulis 'apostrof \' aman'
        tulis "backslash \\"
        tulis "escape teu dipikawanoh: \q"
        """
        self.assertEqual(
            self.run_program(source),
            [
                "baris\nanyar",
                "kolom\tkadua",
                "balik\rbaris",
                'tanda "petik"',
                "apostrof ' aman",
                "backslash \\",
                "escape teu dipikawanoh: q",
            ],
        )

    def test_specification_types_operators_and_mixed_collections(self):
        source = """
        tulis 2 + 3 * 4
        tulis (20 - 5) / 3
        tulis 17 % 5
        tulis 5 == 5
        tulis 5 != 4
        tulis 5 >= 5
        tulis 4 < 5
        tulis teu salah
        tulis !salah
        tetep campuran = [1, "dua", leres, kosong]
        tulis campuran
        tulis "SOK"[1]
        """
        self.assertEqual(
            self.run_program(source),
            [14, 5.0, 2, True, True, True, True, True, True,
             [1, "dua", True, None], "O"],
        )

    def test_specification_truthiness_and_block_scope(self):
        source = """
        mun [] { tulis "salah" } lain { tulis "kosong" }
        mun [1] { tulis "leres" }
        robah jumlah = 0
        salila jumlah < 2 {
            tetep lokal = jumlah
            jumlah = jumlah + 1
        }
        tulis jumlah
        """
        self.assertEqual(self.run_program(source), ["kosong", "leres", 2])
        with self.assertRaises(SOKRuntimeError):
            self.run_program("mun leres { tetep lokal = 1 }\ntulis lokal")

    def test_specification_iteration_string_empty_and_immutable_variable(self):
        source = """
        keur hurup dina "é🌍" { tulis hurup }
        keur item dina [] { tulis item }
        """
        self.assertEqual(self.run_program(source), ["é", "🌍"])
        with self.assertRaises(SOKRuntimeError):
            self.run_program("keur item dina [1] { item = 2 }")
        with self.assertRaises(SOKRuntimeError):
            self.run_program("keur item dina 42 { tulis item }")

    def test_specification_dictionary_keys_duplicate_and_missing_key(self):
        source = """
        tetep data = {"a": 1, 2: "dua", "a": 3}
        tulis data[2]
        tulis data["a"]
        tulis konci(data)
        tulis nilai(data)
        """
        self.assertEqual(
            self.run_program(source),
            ["dua", 3, ["a", 2], [3, "dua"]],
        )
        with self.assertRaises(SOKRuntimeError):
            self.run_program('tulis {"a": 1}["teu aya"]')

    def test_reference_dictionary_numeric_key_equivalence(self):
        source = """
        tetep data = {
            1: "integer",
            1.0: "float",
            leres: "boolean",
            0: "zero",
            salah: "false",
        }
        tulis panjang(data)
        tulis konci(data)
        tulis nilai(data)
        tulis data[1.0]
        tulis data[leres]
        tulis data[0.0]
        """
        self.assertEqual(
            self.run_program(source),
            [2, [1, 0], ["boolean", "false"], "boolean", "boolean", "false"],
        )

    def test_specification_function_closure_and_implicit_null_return(self):
        source = """
        fungsi pembuat() {
            robah angka = 0
            fungsi tambah() {
                angka = angka + 1
                balikeun angka
            }
            balikeun tambah
        }
        robah fungsi_tambah = pembuat()
        tulis fungsi_tambah()
        tulis fungsi_tambah()
        fungsi tanpa_hasil() { tulis "jalan" }
        tulis tanpa_hasil()
        """
        self.assertEqual(self.run_program(source), [1, 2, "jalan", None])

    def test_specification_builtin_type_names_and_edge_cases(self):
        source = """
        tulis jinis(1)
        tulis jinis("SOK")
        tulis jinis(leres)
        tulis jinis(kosong)
        tulis jinis([])
        tulis jinis({})
        tulis panjang({})
        tulis kana_teks(24)
        tulis kana_teks("SOK")
        tulis kana_teks(salah)
        tulis kana_teks(kosong)
        """
        self.assertEqual(
            self.run_program(source),
            ["angka", "teks", "boolean", "kosong", "list", "kamus",
             0, "24", "SOK", "salah", "kosong"],
        )
        for source in ('potong("abc", "")', "pangluhurna([leres])",
                       'kana_angka("inf")', "cabut([1], 3)"):
            with self.subTest(source=source):
                with self.assertRaises(SOKRuntimeError):
                    self.run_program(source)


    def test_kana_angka_preserves_large_integer_precision(self):
        source = """
        tulis kana_angka("9007199254740993")
        tulis kana_angka("-9007199254740993")
        tulis kana_angka("42.0")
        """
        self.assertEqual(
            self.run_program(source),
            [9007199254740993, -9007199254740993, 42],
        )

    def test_buleudkeun_preserves_arbitrarily_large_integer_values(self):
        digits = "9" * 400
        source = f"""
        tulis buleudkeun(kana_angka("{digits}"))
        tulis buleudkeun(kana_angka("-{digits}"))
        """
        expected = int(digits)
        self.assertEqual(self.run_program(source), [expected, -expected])

    def test_kana_angka_parses_integer_text_beyond_python_digit_limit(self):
        digits = "9" * 5000
        source = f"""
        tulis kana_angka("{digits}")
        tulis kana_angka("-{digits}")
        tulis buleudkeun(kana_angka("{digits}"))
        """
        expected = 10 ** 5000 - 1
        self.assertEqual(
            self.run_program(source),
            [expected, -expected, expected],
        )

    def test_kana_angka_rejects_non_finite_float_text(self):
        for value in ("nan", "NaN", "inf", "-inf", "+inf", "1e309", "-1e309"):
            with self.subTest(value=value):
                with self.assertRaisesRegex(SOKRuntimeError, "watesna"):
                    self.run_program(f'tulis kana_angka("{value}")')

    def test_negative_zero_and_half_away_from_zero_rounding(self):
        source = """
        tulis kana_teks(-0.0)
        tulis kana_angka("-0.0")
        tulis buleudkeun(-0.0)
        tulis buleudkeun(-0.5)
        tulis buleudkeun(0.5)
        """
        self.assertEqual(
            self.run_program(source),
            ["-0.0", 0, 0, -1, 1],
        )

    def test_numeric_builtin_converts_non_finite_math_errors_to_runtime_errors(self):
        for builtin in ("buleudkeun", "handap", "luhur"):
            for expression in ("gede", "gede - gede"):
                source = f"""
                robah gede = kana_angka("1e308") * 1.5 * 1.5
                tulis {builtin}({expression})
                """
                with self.subTest(builtin=builtin, expression=expression):
                    with self.assertRaisesRegex(SOKRuntimeError, "Nilai teu bisa diolah"):
                        self.run_program(source)

    def test_specification_multiline_grouped_expressions(self):
        source = """
        fungsi tambah(
            a,
            b
        ) {
            balikeun a +
                b
        }
        tulis (
            tambah(
                1,
                2
            )
        )
        tulis [
            3,
            4
        ]
        tulis {
            "a":
                5,
            "b": 6
        }
        tulis [10, 20][
            1
        ]
        """
        self.assertEqual(
            self.run_program(source),
            [3, [3, 4], {"a": 5, "b": 6}, 20],
        )

    def test_specification_newlines_separate_statements_and_comments(self):
        source = """
        # full-line comment
        tulis 1 # trailing comment
        tulis 2
        """
        self.assertEqual(self.run_program(source), [1, 2])
        for invalid in ("tulis 1 tulis 2", "mun leres { tulis 1 tulis 2 }"):
            with self.subTest(source=invalid):
                with self.assertRaises(ParseError):
                    Interpreter(lambda value: None).run(invalid)

    def test_specification_comments_and_statement_separation(self):
        source = """
        # comments occupy no statement position
        tetep angka = 1  # trailing comments are ignored
        robah jumlah = 0
        mun angka == 1 {
            jumlah = jumlah + 2
            tulis jumlah
        }
        """
        self.assertEqual(self.run_program(source), [2])

    def test_specification_runtime_errors_report_one_based_locations(self):
        with self.assertRaises(SOKRuntimeError) as caught:
            self.run_program("tulis 1\n  tulis teu_aya")
        self.assertEqual((caught.exception.line, caught.exception.column), (2, 9))
        self.assertIn("line 2, column 9", str(caught.exception))


if __name__ == "__main__":
    unittest.main()
