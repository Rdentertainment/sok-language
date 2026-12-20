import unittest

from sok.bytecode import (
    BytecodeCompileError,
    BytecodeRuntimeError,
    Compiler,
    VirtualMachine,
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

    def test_unsupported_construct_is_explicit(self):
        with self.assertRaises(BytecodeCompileError):
            Compiler().compile('salila leres { tulis 1 }')

    def test_bytecode_contains_halt(self):
        self.assertEqual(Compiler().compile('tulis 1')[-1], ("HALT",))


if __name__ == "__main__":
    unittest.main()
