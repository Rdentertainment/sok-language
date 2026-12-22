"""Smoke-test the installed Python CLI entry points from outside the checkout."""

import subprocess
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory


ROOT = Path(__file__).resolve().parents[1]
HELLO = ROOT / "examples" / "hello.sok"
EXPECTED = "Halo dunya!\nWilujeng sumping ka SOK.\n"


class SOKCLISmokeTests(unittest.TestCase):
    def run_cli(self, arguments, *, cwd, input_text=None):
        return subprocess.run(
            [sys.executable, "-m", "sok", *arguments],
            cwd=cwd,
            input=input_text,
            text=True,
            capture_output=True,
            check=False,
        )

    def test_source_and_bytecode_commands(self):
        with TemporaryDirectory() as temporary:
            directory = Path(temporary)
            source = directory / "hello.sok"
            source.write_text(HELLO.read_text(encoding="utf-8"), encoding="utf-8")

            source_run = self.run_cli([str(source)], cwd=directory)
            self.assertEqual(source_run.returncode, 0, source_run.stderr)
            self.assertEqual(source_run.stdout, EXPECTED)

            bytecode_run = self.run_cli(["bytecode", str(source)], cwd=directory)
            self.assertEqual(bytecode_run.returncode, 0, bytecode_run.stderr)
            self.assertEqual(bytecode_run.stdout, EXPECTED)

            disassembly = self.run_cli(
                ["bytecode", "--disassemble", str(source)], cwd=directory
            )
            self.assertEqual(disassembly.returncode, 0, disassembly.stderr)
            self.assertTrue(disassembly.stdout.strip())

    def test_formatter_and_repl_commands(self):
        with TemporaryDirectory() as temporary:
            directory = Path(temporary)
            source = directory / "hello.sok"
            original = HELLO.read_text(encoding="utf-8")
            source.write_text(original, encoding="utf-8")

            check = self.run_cli(["format", "--check", str(source)], cwd=directory)
            self.assertEqual(check.returncode, 0, check.stderr)

            stdout = self.run_cli(["format", "--stdout", str(source)], cwd=directory)
            self.assertEqual(stdout.returncode, 0, stdout.stderr)
            self.assertEqual(stdout.stdout, original)

            repl = self.run_cli([], cwd=directory, input_text='tulis "repl-ok"\nexit\n')
            self.assertEqual(repl.returncode, 0, repl.stderr)
            self.assertIn("repl-ok", repl.stdout)

    def test_lsp_entrypoint_exits_cleanly_on_eof(self):
        with TemporaryDirectory() as temporary:
            direct = self.run_cli(["lsp"], cwd=temporary)
            self.assertEqual(direct.returncode, 0, direct.stderr)


if __name__ == "__main__":
    unittest.main()
