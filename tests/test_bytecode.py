import unittest
from pathlib import Path

from sok.bytecode import (
    BytecodeCompileError,
    BytecodeRuntimeError,
    Compiler,
    run,
)


class BytecodeVMTests(unittest.TestCase):
    def execute(self, source):
        output = []
        run(source, output.append)
        return output

    def test_literals_arithmetic_and_variables(self):
        self.assertEqual(
            self.execute('tetep a = 10\nrobah b = 2\nb = b + 3\ntulis a + b'),
            [15],
        )

    def test_boolean_and_comparison(self):
        self.assertEqual(
            self.execute('tulis 3 < 4\ntulis teu salah\ntulis leres jeung salah'),
            [True, True, False],
        )

    def test_if_else_and_scope(self):
        self.assertEqual(
            self.execute('tetep x = 4\nmun x > 2 { tulis "enya" } lain { tulis "henteu" }'),
            ["enya"],
        )

    def test_short_circuit(self):
        self.assertEqual(
            self.execute('tulis salah jeung (1 / 0)\ntulis leres atawa (1 / 0)'),
            [False, True],
        )

    def test_immutable_assignment_fails(self):
        with self.assertRaises(BytecodeRuntimeError):
            self.execute('tetep x = 1\nx = 2')

    def test_undefined_name_fails(self):
        with self.assertRaises(BytecodeRuntimeError):
            self.execute('tulis teu_aya')

    def test_while_loop(self):
        self.assertEqual(
            self.execute('robah i = 1\nsalila i <= 4 { tulis i\ni = i + 1 }'),
            [1, 2, 3, 4],
        )

    def test_for_loop_over_list_and_string(self):
        self.assertEqual(
            self.execute(
                'keur item dina [2, 4, 6] { tulis item }\n'
                'keur hurup dina "SOK" { tulis hurup }'
            ),
            [2, 4, 6, "S", "O", "K"],
        )

    def test_list_dictionary_and_indexing(self):
        self.assertEqual(
            self.execute(
                'robah angka = [3, 5]\nangka[1] = 9\n'
                'robah data = {"ngaran": "SOK"}\ndata["umur"] = 1\n'
                'tulis angka[1]\ntulis data["ngaran"]\ntulis panjang(data)'
            ),
            [9, "SOK", 2],
        )

    def test_nested_collection_and_builtin_calls(self):
        self.assertEqual(
            self.execute(
                'tetep data = {"angka": [2, 7]}\n'
                'tulis data["angka"][1]\ntulis pangluhurna(data["angka"])'
            ),
            [7, 7],
        )

    def test_collection_mutability_through_tetep_binding(self):
        self.assertEqual(
            self.execute('tetep data = [1]\nasupkeun(data, 2)\ntulis data[1]'),
            [2],
        )

    def test_empty_iteration(self):
        self.assertEqual(self.execute('keur item dina [] { tulis item }'), [])

    def test_non_iterable_fails(self):
        with self.assertRaises(BytecodeRuntimeError):
            self.execute('keur item dina 12 { tulis item }')

    def test_unsupported_construct_is_explicit(self):
        with self.assertRaises(BytecodeCompileError):
            Compiler().compile('fungsi tambah(a, b) { balikeun a + b }')

    def test_documented_bytecode_example_runs(self):
        example = Path(__file__).parent.parent / "examples" / "bytecode_vm.sok"
        output = []
        run(example.read_text(encoding="utf-8"), output.append)
        self.assertEqual(output, [1, 2, 3, 4, "SOK", 11, 2])

    def test_bytecode_contains_halt(self):
        self.assertEqual(Compiler().compile('tulis 1')[-1], ("HALT",))


if __name__ == "__main__":
    unittest.main()
