"""Language-level conformance tests for documented SOK behavior.

These tests intentionally execute complete .sok programs through the public
Interpreter API instead of testing lexer/parser implementation details.
"""

import unittest

from sok.interpreter import Interpreter, SOKRuntimeError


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


if __name__ == "__main__":
    unittest.main()
