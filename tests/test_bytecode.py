import unittest
from pathlib import Path

from sok.bytecode import (
    BytecodeCompileError,
    BytecodeRuntimeError,
    BytecodeProgram,
    BYTECODE_FORMAT_VERSION,
    Compiler,
    VirtualMachine,
    disassemble,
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

    def test_function_parameters_and_return(self):
        self.assertEqual(
            self.execute(
                'fungsi tambah(a, b) { balikeun a + b }\n'
                'tulis tambah(10, 20)'
            ),
            [30],
        )

    def test_nested_function_calls(self):
        self.assertEqual(
            self.execute(
                'fungsi tambah(a, b) { balikeun a + b }\n'
                'fungsi kali_dua(nilai) { balikeun tambah(nilai, nilai) }\n'
                'tulis kali_dua(8)'
            ),
            [16],
        )

    def test_recursive_function(self):
        self.assertEqual(
            self.execute(
                'fungsi faktorial(n) {\n'
                '    mun n <= 1 { balikeun 1 }\n'
                '    balikeun n * faktorial(n - 1)\n'
                '}\n'
                'tulis faktorial(6)'
            ),
            [720],
        )

    def test_closure_keeps_lexical_binding(self):
        self.assertEqual(
            self.execute(
                'fungsi jieun_tambah(angka) {\n'
                '    fungsi tambah_nilai(tambahan) { balikeun angka + tambahan }\n'
                '    balikeun tambah_nilai\n'
                '}\n'
                'tetep tambah_lima = jieun_tambah(5)\n'
                'tulis tambah_lima(7)'
            ),
            [12],
        )

    def test_function_argument_count_is_checked(self):
        with self.assertRaises(BytecodeRuntimeError):
            self.execute(
                'fungsi tambah(a, b) { balikeun a + b }\n'
                'tulis tambah(1)'
            )

    def test_return_outside_function_fails(self):
        with self.assertRaises(BytecodeRuntimeError):
            self.execute('balikeun 1')

    def test_documented_bytecode_functions_example_runs(self):
        example = Path(__file__).parent.parent / "examples" / "bytecode_functions.sok"
        output = []
        run(example.read_text(encoding="utf-8"), output.append)
        self.assertEqual(output, [120, 12])

    def test_documented_bytecode_example_runs(self):
        example = Path(__file__).parent.parent / "examples" / "bytecode_vm.sok"
        output = []
        run(example.read_text(encoding="utf-8"), output.append)
        self.assertEqual(output, [1, 2, 3, 4, "SOK", 11, 2])


    def test_compiler_emits_versioned_program(self):
        program = Compiler().compile_program('tulis "SOK"')
        self.assertIsInstance(program, BytecodeProgram)
        self.assertEqual(program.version, BYTECODE_FORMAT_VERSION)
        self.assertEqual(program.instructions[-1], ("HALT",))

    def test_vm_executes_versioned_program(self):
        output = []
        program = Compiler().compile_program("tulis 42")
        VirtualMachine(output.append).run(program)
        self.assertEqual(output, [42])

    def test_vm_rejects_unsupported_bytecode_version(self):
        program = BytecodeProgram(BYTECODE_FORMAT_VERSION + 1, (("HALT",),))
        with self.assertRaisesRegex(BytecodeRuntimeError, "Versi bytecode"):
            VirtualMachine().run(program)

    def test_disassembler_includes_version_offsets_and_operands(self):
        program = Compiler().compile_program('tulis "SOK"')
        listing = disassemble(program)
        self.assertIn("SOK bytecode v1", listing)
        self.assertIn("0000  CONST 'SOK'", listing)
        self.assertIn("0001  PRINT", listing)
        self.assertIn("0002  HALT", listing)


    def test_runtime_errors_include_source_line_and_caret(self):
        with self.assertRaises(BytecodeRuntimeError) as caught:
            run('tulis 1\\ntulis 5 / 0')
        message = str(caught.exception)
        self.assertIn("line 2", message)
        self.assertIn("tulis 5 / 0", message)
        self.assertIn("^", message)
        self.assertEqual(caught.exception.line, 2)

    def test_bytecode_contains_halt(self):
        self.assertEqual(Compiler().compile('tulis 1')[-1], ("HALT",))


if __name__ == "__main__":
    unittest.main()
