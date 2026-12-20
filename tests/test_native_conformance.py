"""Differential tests for the Python reference interpreter and standalone C11 runtime."""

import math
import subprocess
import tempfile
import unittest
from pathlib import Path

from sok.interpreter import Interpreter


ROOT = Path(__file__).resolve().parents[1]
NATIVE_DIR = ROOT / "runtime" / "native"
NATIVE_BIN = NATIVE_DIR / "build" / "sok"


PROGRAMS = (
    ("arithmetic and precedence", "tulis 2 + 3 * 4\ntulis (20 - 5) / 3", ["14", "5"]),
    ("variables and assignment", "robah angka = 8\nangka = angka - 3\ntulis angka", ["5"]),
    ("boolean operators", "tulis leres atawa salah jeung salah\ntulis lain salah", ["leres", "leres"]),
    ("conditional branches", 'mun 4 > 2 { tulis "enya" } lain { tulis "henteu" }', ["enya"]),
    ("while loop", "robah i = 0\nsalila i < 3 { tulis i\ni = i + 1 }", ["0", "1", "2"]),
    ("list iteration", "keur item dina [3, 6, 9] { tulis item }", ["3", "6", "9"]),
    ("string iteration", 'keur hurup dina "SOK" { tulis hurup }', ["S", "O", "K"]),
    ("list mutation and indexing", "robah data = [1, 2]\ndata[0] = 7\ntulis data[0]\ntulis panjang(data)", ["7", "2"]),
    ("functions and return", "fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(4, 5)", ["9"]),
    ("recursion", "fungsi faktorial(n) { mun n <= 1 { balikeun 1 }\nbalikeun n * faktorial(n - 1) }\ntulis faktorial(5)", ["120"]),
    ("closure capture", "fungsi jieun(x) { fungsi tambah(y) { balikeun x + y }\nbalikeun tambah }\ntetep f = jieun(10)\ntulis f(7)", ["17"]),
    ("mutable closure capture", "fungsi jieun() { robah x = 1\nfungsi tambah() { x = x + 1\nbalikeun x }\nbalikeun tambah }\ntetep f = jieun()\ntulis f()\ntulis f()", ["2", "3"]),
    ("string and collection builtins", 'tulis gedekeun("sok")\ntulis mutlak(-9)\ntulis panjang("SOK")\ntulis panjang([1, 2])', ["SOK", "9", "3", "2"]),
)


def reference_text(value):
    """Render reference values using the current native CLI's scalar conventions."""
    if value is None:
        return "kosong"
    if value is True:
        return "leres"
    if value is False:
        return "salah"
    if isinstance(value, (int, float)) and not isinstance(value, bool):
        if isinstance(value, float) and not math.isfinite(value):
            return str(value)
        return format(value, ".15g")
    if isinstance(value, str):
        return value
    if isinstance(value, list):
        return "[" + ", ".join(reference_text(item) for item in value) + "]"
    if isinstance(value, dict):
        return "{kamus}"
    return "<nilai>"


class NativeRuntimeConformanceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        subprocess.run(
            ["make", "-C", str(NATIVE_DIR), "build/sok"],
            check=True,
            capture_output=True,
            text=True,
        )
        if not NATIVE_BIN.is_file():
            raise RuntimeError("native SOK executable was not produced")

    def run_native(self, source):
        with tempfile.TemporaryDirectory(prefix="sok-native-conformance-") as directory:
            program = Path(directory) / "case.sok"
            program.write_text(source + "\n", encoding="utf-8")
            result = subprocess.run(
                [str(NATIVE_BIN), "run", str(program)],
                check=False,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
        self.assertEqual(
            result.returncode,
            0,
            msg=f"Native runtime failed. stderr:\n{result.stderr}\nsource:\n{source}",
        )
        self.assertEqual(result.stderr, "", msg=f"Unexpected native stderr: {result.stderr}")
        return result.stdout.splitlines()

    def run_reference(self, source):
        output = []
        Interpreter(output=lambda value: output.append(reference_text(value))).run(source)
        return output

    def test_native_matches_reference_interpreter(self):
        for name, source, expected in PROGRAMS:
            with self.subTest(program=name):
                reference = self.run_reference(source)
                native = self.run_native(source)
                self.assertEqual(reference, expected)
                self.assertEqual(native, expected)
                self.assertEqual(native, reference)


if __name__ == "__main__":
    unittest.main()
