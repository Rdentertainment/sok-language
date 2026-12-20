import unittest

from sok.interpreter import Interpreter, SOKRuntimeError
from sok.parser import ParseError


class SOKTests(unittest.TestCase):
    def run_sok(self, source):
        output = []
        Interpreter(output.append).run(source)
        return output

    def test_print_string(self):
        self.assertEqual(self.run_sok('tulis "Halo"'), ["Halo"])

    def test_variables_and_assignment(self):
        self.assertEqual(
            self.run_sok("robah x = 4\nx = x * 3\ntulis x"), [12]
        )

    def test_immutable_binding(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok("tetep x = 1\nx = 2")

    def test_condition_true(self):
        self.assertEqual(
            self.run_sok(
                'mun 5 > 2 { tulis "enya" } lain { tulis "henteu" }'
            ),
            ["enya"],
        )

    def test_condition_false(self):
        self.assertEqual(
            self.run_sok(
                'mun 1 > 2 { tulis "enya" } lain { tulis "henteu" }'
            ),
            ["henteu"],
        )

    def test_function_and_return(self):
        self.assertEqual(
            self.run_sok(
                "fungsi tambah(a, b) { balikeun a + b }\n"
                "tulis tambah(3, 4)"
            ),
            [7],
        )

    def test_function_without_return(self):
        self.assertEqual(
            self.run_sok("fungsi sapa() { tulis \"hi\" }\ntulis sapa()"),
            ["hi", None],
        )

    def test_function_closure_reads_outer_binding(self):
        source = (
            "tetep dasar = 10\n"
            "fungsi tambahkeun(x) { balikeun dasar + x }\n"
            "tulis tambahkeun(5)"
        )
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
        self.assertEqual(
            self.run_sok(
                "robah angka = 1\n"
                "mun leres { angka = 8 }\n"
                "tulis angka"
            ),
            [8],
        )

    def test_if_block_has_local_scope(self):
        with self.assertRaisesRegex(SOKRuntimeError, "teu kapanggih"):
            self.run_sok("mun leres { robah lokal = 8 }\ntulis lokal")

    def test_salila_loop_repeats_until_condition_is_false(self):
        source = (
            "robah angka = 0\\n"
            "salila angka < 3 {\\n"
            "    tulis angka\\n"
            "    angka = angka + 1\\n"
            "}\\n"
            "tulis angka"
        )
        self.assertEqual(self.run_sok(source), [0, 1, 2, 3])

    def test_salila_loop_can_run_zero_times(self):
        self.assertEqual(
            self.run_sok("salila salah { tulis 99 }\\ntulis 1"),
            [1],
        )

    def test_return_propagates_out_of_salila_loop(self):
        source = (
            "fungsi manggihan() {\\n"
            "    robah angka = 0\\n"
            "    salila leres { balikeun angka }\\n"
            "}\\n"
            "tulis manggihan()"
        )
        self.assertEqual(self.run_sok(source), [0])

    def test_precedence(self):
        self.assertEqual(self.run_sok("tulis 2 + 3 * 4"), [14])

    def test_boolean_and_null(self):
        self.assertEqual(
            self.run_sok("tulis leres\ntulis salah\ntulis kosong"),
            [True, False, None],
        )

    def test_unary_type_error_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok('tulis -"teks"')

    def test_division_by_zero_is_language_error(self):
        with self.assertRaises(SOKRuntimeError):
            self.run_sok("tulis 5 / 0")

    def test_parse_error(self):
        with self.assertRaises(ParseError):
            self.run_sok("tulis )")


if __name__ == "__main__":
    unittest.main()
