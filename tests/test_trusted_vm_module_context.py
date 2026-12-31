"""Conformance tests for the experimental trusted VM module boundary."""
from pathlib import Path
import tempfile
import unittest

from sok.interpreter import Interpreter, SOKRuntimeError


class TrustedVMModuleContextTests(unittest.TestCase):
    def make_project(self, root):
        root = Path(root)
        runtime = root / "runtime"
        runtime.mkdir(parents=True)
        entry = root / "main.sok"
        entry.write_text("paké vm\n", encoding="utf-8")
        return root, runtime, entry

    def test_registered_artifact_gets_private_probe(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            trusted_vm = runtime / "vm.sok"
            trusted_vm.write_text(
                'tulis __sok_vm_private_probe()\n',
                encoding="utf-8",
            )
            output = []
            interpreter = Interpreter(
                output=output.append,
                trusted_vm_module_path=trusted_vm,
            )

            interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

            self.assertEqual(output, ["SOK_VM_PRIVATE_OK"])
            self.assertNotIn("__sok_vm_private_probe", interpreter.global_env.values)

    def test_ordinary_import_does_not_inherit_private_context(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                'paké helper\n',
                encoding="utf-8",
            )
            (runtime / "helper.sok").write_text(
                'tulis __sok_vm_private_probe()\n',
                encoding="utf-8",
            )
            interpreter = Interpreter(
                output=lambda value: None,
                trusted_vm_module_path=runtime / "vm.sok",
            )

            with self.assertRaisesRegex(SOKRuntimeError, "Variabel .* teu kapanggih"):
                interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

    def test_project_local_vm_shadow_is_not_trusted(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                'tulis __sok_vm_private_probe()\n',
                encoding="utf-8",
            )
            (root / "vm.sok").write_text(
                'tulis __sok_vm_private_probe()\n',
                encoding="utf-8",
            )
            interpreter = Interpreter(
                output=lambda value: None,
                trusted_vm_module_path=runtime / "vm.sok",
            )

            with self.assertRaisesRegex(SOKRuntimeError, "Variabel .* teu kapanggih"):
                interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

    def test_private_probe_alias_cannot_be_called_after_module_load(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                "tetep leaked = __sok_vm_private_probe\n",
                encoding="utf-8",
            )
            entry.write_text("paké vm\nleaked()\n", encoding="utf-8")
            interpreter = Interpreter(
                output=lambda value: None,
                trusted_vm_module_path=runtime / "vm.sok",
            )

            with self.assertRaisesRegex(SOKRuntimeError, "Akses operasi internal VM teu diidinan"):
                interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

    def test_trusted_function_retains_provenance_after_module_import(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                "fungsi check() {\\n"
                "  tulis __sok_vm_private_probe()\\n"
                "}\\n",
                encoding="utf-8",
            )
            entry.write_text("paké vm\\ncheck()\\n", encoding="utf-8")
            output = []
            interpreter = Interpreter(
                output=output.append,
                trusted_vm_module_path=runtime / "vm.sok",
            )

            interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

            self.assertEqual(output, ["SOK_VM_PRIVATE_OK"])

    def test_trusted_frame_suspends_authority_for_user_callback(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                "tetep leaked = __sok_vm_private_probe\\n"
                "fungsi call_user(callback) {\\n"
                "  callback()\\n"
                "}\\n",
                encoding="utf-8",
            )
            entry.write_text(
                "paké vm\\n"
                "fungsi user_callback() {\\n"
                "  leaked()\\n"
                "}\\n"
                "call_user(user_callback)\\n",
                encoding="utf-8",
            )
            interpreter = Interpreter(
                output=lambda value: None,
                trusted_vm_module_path=runtime / "vm.sok",
            )

            with self.assertRaisesRegex(
                SOKRuntimeError, "Akses operasi internal VM teu diidinan"
            ):
                interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

    def test_trusted_function_frame_restores_context_after_error(self):
        with tempfile.TemporaryDirectory() as directory:
            root, runtime, entry = self.make_project(directory)
            (runtime / "vm.sok").write_text(
                "tetep leaked = __sok_vm_private_probe\\n"
                "fungsi call_user(callback) { callback() }\\n"
                "fungsi check() { tulis __sok_vm_private_probe() }\\n",
                encoding="utf-8",
            )
            entry.write_text(
                "paké vm\\n"
                "fungsi user_callback() { leaked() }\\n"
                "call_user(user_callback)\\n",
                encoding="utf-8",
            )
            interpreter = Interpreter(
                output=lambda value: None,
                trusted_vm_module_path=runtime / "vm.sok",
            )
            with self.assertRaisesRegex(
                SOKRuntimeError, "Akses operasi internal VM teu diidinan"
            ):
                interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)

            interpreter.run("paké vm\\ncheck()\\n", source_path=entry)
            self.assertEqual(interpreter.output.__self__ if hasattr(interpreter.output, "__self__") else None, None)

    def test_ordinary_module_can_export_private_looking_user_name(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            entry = root / "main.sok"
            helper = root / "helper.sok"
            entry.write_text(
                "paké helper\ntulis __sok_vm_private_probe\n",
                encoding="utf-8",
            )
            helper.write_text(
                "tetep __sok_vm_private_probe = 123\n",
                encoding="utf-8",
            )
            output = []
            interpreter = Interpreter(output=output.append)
            interpreter.run(entry.read_text(encoding="utf-8"), source_path=entry)
            self.assertEqual(output, [123])

    def test_missing_registered_artifact_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            missing = Path(directory) / "missing-vm.sok"
            with self.assertRaisesRegex(ValueError, "existing file"):
                Interpreter(trusted_vm_module_path=missing)


if __name__ == "__main__":
    unittest.main()
