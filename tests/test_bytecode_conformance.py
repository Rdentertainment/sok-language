"""Differential tests that keep the bytecode VM aligned with the reference interpreter."""
import unittest

from sok.bytecode import run as run_bytecode
from sok.interpreter import Interpreter


PROGRAMS = (
    ("literal and arithmetic", 'tulis 2 + 3 * 4', [14]),
    ("variables and reassignment", 'robah angka = 8\nangka = angka - 3\ntulis angka', [5]),
    ("boolean precedence", 'tulis leres atawa salah jeung salah', [True]),
    ("short circuit", 'tulis salah jeung (1 / 0)\ntulis leres atawa (1 / 0)', [False, True]),
    ("conditional branches", 'mun 4 > 2 { tulis "enya" } lain { tulis "henteu" }', ["enya"]),
    ("while loop", 'robah i = 0\nsalila i < 3 { tulis i\ni = i + 1 }', [0, 1, 2]),
    ("list iteration", 'keur item dina [3, 6, 9] { tulis item }', [3, 6, 9]),
    ("string iteration", 'keur hurup dina "SOK" { tulis hurup }', ["S", "O", "K"]),
    ("list mutation", 'robah data = [1, 2]\ndata[0] = 7\ntulis data[0]', [7]),
    ("dictionary mutation", 'robah data = {"a": 1}\ndata["b"] = 2\ntulis panjang(data)', [2]),
    ("nested indexing", 'tetep data = {"angka": [4, 8]}\ntulis data["angka"][1]', [8]),
    ("builtins", 'tulis gedekeun("sok")\ntulis mutlak(-9)\ntulis panjang([1, 2])', ["SOK", 9, 2]),
    ("function and return", 'fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(4, 5)', [9]),
    ("nested calls", 'fungsi dua(x) { balikeun x * 2 }\ntulis dua(dua(3))', [12]),
    ("recursion", 'fungsi faktorial(n) { mun n <= 1 { balikeun 1 }\nbalikeun n * faktorial(n - 1) }\ntulis faktorial(5)', [120]),
    ("closure", 'fungsi jieun(x) { fungsi tambah(y) { balikeun x + y }\nbalikeun tambah }\ntetep f = jieun(10)\ntulis f(7)', [17]),
    ("mutable closure capture", 'fungsi jieun() { robah x = 1\nfungsi tambah() { x = x + 1\nbalikeun x }\nbalikeun tambah }\ntetep f = jieun()\ntulis f()\ntulis f()', [2, 3]),
    ("empty collections", 'tulis panjang([])\ntulis panjang({})', [0, 0]),
    ("dictionary builtins", 'tetep d = {"x": 1, "y": 2}\ntulis panjang(konci(d))\ntulis panjang(nilai(d))', [2, 2]),
)


class InterpreterVMConformanceTests(unittest.TestCase):
    def run_both(self, source):
        reference_output = []
        vm_output = []
        Interpreter(output=reference_output.append).run(source)
        run_bytecode(source, vm_output.append)
        return reference_output, vm_output

    def test_supported_programs_match_reference_interpreter(self):
        for name, source, expected in PROGRAMS:
            with self.subTest(program=name):
                reference, virtual_machine = self.run_both(source)
                self.assertEqual(reference, expected)
                self.assertEqual(virtual_machine, expected)
                self.assertEqual(virtual_machine, reference)


if __name__ == "__main__":
    unittest.main()
