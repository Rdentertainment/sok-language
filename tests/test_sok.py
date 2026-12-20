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

    def test_precedence(self):
        self.assertEqual(self.run_sok("tulis 2 + 3 * 4"), [14])

    def test_boolean_and_null(self):
        self.assertEqual(self.run_sok("tulis leres\ntulis salah\ntulis kosong"), [True, False, None])

    def test_parse_error(self):
        with self.assertRaises(ParseError):
            self.run_sok("tulis )")

if __name__ == "__main__":
    unittest.main()
