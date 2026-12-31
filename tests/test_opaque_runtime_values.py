"""Tests for implementation-private opaque VM runtime values."""
from pathlib import Path
import tempfile
import unittest

from sok.interpreter import Interpreter, SOKRuntimeError


class OpaqueRuntimeValueTests(unittest.TestCase):
    def make_project(self, directory, vm_source, main_source):
        root = Path(directory)
        runtime = root / "runtime"
        runtime.mkdir()
        vm_path = runtime / "vm.sok"
        main_path = root / "main.sok"
        vm_path.write_text(vm_source, encoding="utf-8")
        main_path.write_text(main_source, encoding="utf-8")
        return vm_path, main_path

    def make_interpreter(self, vm_path, output=None):
        return Interpreter(
            output=output if output is not None else (lambda value: None),
            trusted_vm_module_path=vm_path,
        )

    def test_trusted_vm_can_create_opaque_closure_value(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_closure() {\n'
                '    balikeun __sok_vm_private_probe("opaque_new", "closure")\n'
                '}\n',
                'paké vm\n'
                'robah first = make_closure()\n'
                'robah second = make_closure()\n'
                'tulis jinis(first)\n'
                'tulis first == first\n'
                'tulis first == second\n'
                'tulis kana_teks(first)\n',
            )
            output = []
            interpreter = self.make_interpreter(vm_path, output.append)

            interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

            self.assertEqual(output, ["fungsi", True, False, "<closure>"])

    def test_all_internal_subtypes_have_safe_public_categories(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_environment() { balikeun __sok_vm_private_probe("opaque_new", "environment") }\n'
                'fungsi make_program() { balikeun __sok_vm_private_probe("opaque_new", "program") }\n'
                'fungsi make_binding() { balikeun __sok_vm_private_probe("opaque_new", "binding") }\n',
                'paké vm\n'
                'robah environment = make_environment()\n'
                'robah program = make_program()\n'
                'robah binding = make_binding()\n'
                'tulis jinis(environment)\n'
                'tulis jinis(program)\n'
                'tulis jinis(binding)\n'
                'tulis kana_teks(environment)\n'
                'tulis kana_teks(program)\n'
                'tulis kana_teks(binding)\n',
            )
            output = []
            interpreter = self.make_interpreter(vm_path, output.append)

            interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

            self.assertEqual(
                output,
                ["opaque", "opaque", "opaque", "<environment>", "<program>", "<binding>"],
            )

    def test_private_constructor_rejects_unknown_subtype(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_invalid() { balikeun __sok_vm_private_probe("opaque_new", "socket") }\n',
                'paké vm\nmake_invalid()\n',
            )
            interpreter = self.make_interpreter(vm_path)

            with self.assertRaisesRegex(SOKRuntimeError, "Operasi internal VM teu valid"):
                interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

    def test_opaque_closure_cannot_be_indexed(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_closure() {\n'
                '    balikeun __sok_vm_private_probe("opaque_new", "closure")\n'
                '}\n',
                'paké vm\n'
                'robah item = make_closure()\n'
                'tulis item["owner_program"]\n',
            )
            interpreter = self.make_interpreter(vm_path)

            with self.assertRaisesRegex(SOKRuntimeError, "OPAQUE_VALUE_ACCESS"):
                interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

    def test_opaque_closure_cannot_be_mutated_by_index(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_closure() {\n'
                '    balikeun __sok_vm_private_probe("opaque_new", "closure")\n'
                '}\n',
                'paké vm\n'
                'robah item = make_closure()\n'
                'item["environment"] = {}\n',
            )
            interpreter = self.make_interpreter(vm_path)

            with self.assertRaisesRegex(SOKRuntimeError, "OPAQUE_VALUE_ACCESS"):
                interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

    def test_opaque_value_cannot_be_reflected_as_dictionary(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_environment() { balikeun __sok_vm_private_probe("opaque_new", "environment") }\n',
                'paké vm\n'
                'robah item = make_environment()\n'
                'konci(item)\n',
            )
            interpreter = self.make_interpreter(vm_path)

            with self.assertRaisesRegex(SOKRuntimeError, "OPAQUE_VALUE_ACCESS"):
                interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

    def test_reserved_looking_user_dictionary_remains_ordinary(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi make_dictionary() {\n'
                '    balikeun {"__sok_vm_internal_record__": leres, "x": 42}\n'
                '}\n',
                'paké vm\n'
                'robah item = make_dictionary()\n'
                'tulis item["x"]\n'
                'item["x"] = 43\n'
                'tulis item["x"]\n',
            )
            output = []
            interpreter = self.make_interpreter(vm_path, output.append)

            interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)

            self.assertEqual(output, [42, 43])

    def test_user_code_cannot_call_private_opaque_constructor(self):
        with tempfile.TemporaryDirectory() as directory:
            vm_path, main_path = self.make_project(
                directory,
                'fungsi unused() { balikeun kosong }\n',
                '__sok_vm_private_probe("opaque_new", "closure")\n',
            )
            interpreter = self.make_interpreter(vm_path)

            with self.assertRaisesRegex(SOKRuntimeError, "Variabel .* teu kapanggih"):
                interpreter.run(main_path.read_text(encoding="utf-8"), source_path=main_path)


if __name__ == "__main__":
    unittest.main()
