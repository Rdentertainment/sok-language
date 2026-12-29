"""Differential tests for the Python reference interpreter and standalone C11 runtime."""

import math
import subprocess
import tempfile
import unittest
from pathlib import Path

from sok.interpreter import Interpreter, SOKRuntimeError


ROOT = Path(__file__).resolve().parents[1]
NATIVE_DIR = ROOT / "runtime" / "native"
NATIVE_BIN = NATIVE_DIR / "build" / "sok"


PROGRAMS = (
    ("arithmetic and precedence", "tulis 2 + 3 * 4\ntulis (20 - 5) / 3", ["14", "5"]),
    ("boolean unary negation", "tulis -leres\ntulis -salah", ["-1", "0"]),
    ("boolean numeric arithmetic and comparison",
     "tulis leres + 1\ntulis salah + 2\ntulis leres < 2\ntulis salah == 0\ntulis leres == 1\ntulis leres % 2",
     ["2", "2", "leres", "leres", "leres", "1"]),
    ("builtin shadowing is scoped", 'mun leres { tetep panjang = 1\ntulis panjang }\ntulis panjang("SOK")', ["1", "3"]),
    ("function parameter can shadow builtin", 'fungsi ukur(panjang) { balikeun panjang }\ntulis ukur(7)\ntulis panjang("SOK")', ["7", "3"]),
    ("variables and assignment", "robah angka = 8\nangka = angka - 3\ntulis angka", ["5"]),
    ("boolean operators", "tulis leres atawa salah jeung salah", ["leres"]),
    ("conditional branches", 'mun 4 > 2 { tulis "enya" } lain { tulis "henteu" }', ["enya"]),
    ("while loop", "robah i = 0\nsalila i < 3 { tulis i\ni = i + 1 }", ["0", "1", "2"]),
    ("list iteration", "keur item dina [3, 6, 9] { tulis item }", ["3", "6", "9"]),
    ("string iteration", 'keur hurup dina "SOK" { tulis hurup }', ["S", "O", "K"]),
    ("list mutation and indexing", "robah data = [1, 2]\ndata[0] = 7\ntulis data[0]\ntulis panjang(data)", ["7", "2"]),
    ("functions and return", "fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(4, 5)", ["9"]),
    ("recursion", "fungsi faktorial(n) { mun n <= 1 { balikeun 1 }\nbalikeun n * faktorial(n - 1) }\ntulis faktorial(5)", ["120"]),
    ("nested function closure", "fungsi pembuat() {\n  robah angka = 10\n  fungsi tambah(x) { balikeun angka + x }\n  balikeun tambah\n}\nrobah f = pembuat()\ntulis f(5)", ["15"]),
    ("returned closure retains mutable capture", "fungsi pembuat() {\n  robah angka = 1\n  fungsi tambah() { angka = angka + 1\n  balikeun angka }\n  balikeun tambah\n}\nrobah f = pembuat()\ntulis f()\ntulis f()", ["2", "3"]),
    ("independent closure environments", "fungsi pembuat(awal) {\n  robah angka = awal\n  fungsi tambah() { angka = angka + 1\n  balikeun angka }\n  balikeun tambah\n}\nrobah a = pembuat(0)\nrobah b = pembuat(10)\ntulis a()\ntulis b()\ntulis a()", ["1", "11", "2"]),
    ("UTF-8 string length", 'tulis panjang("Sunda 🌍")', ["7"]),
    ("UTF-8 string iteration", 'keur hurup dina "é🌍" { tulis hurup }', ["é", "🌍"]),
    ("string and collection builtins", 'tulis gedekeun("sok")\ntulis mutlak(-9)\ntulis panjang("SOK")\ntulis panjang([1, 2])', ["SOK", "9", "3", "2"]),
    ("dictionary values builtin", 'tulis panjang(nilai({"a": 10, "b": 20}))', ["2"]),
    ("dictionary insertion order and overwrite",
     'tulis konci({"b": 1, "a": 2, "c": 3})\ntulis nilai({"b": 1, "a": 2, "c": 3})\ntulis konci({"a": 1, "b": 2, "a": 3})\ntulis nilai({"a": 1, "b": 2, "a": 3})',
     ["[b, a, c]", "[1, 2, 3]", "[a, b]", "[3, 2]"]),
    ("dictionary numeric key equivalence",
     'tetep data = {1: "integer", 1.0: "float", leres: "boolean", 0: "zero", salah: "false"}\ntulis panjang(data)\ntulis konci(data)\ntulis nilai(data)\ntulis data[1.0]\ntulis data[leres]\ntulis data[0.0]',
     ["2", "[1, 0]", "[boolean, false]", "boolean", "boolean", "false"]),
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

    def run_native_result(self, source):
        with tempfile.TemporaryDirectory(prefix="sok-native-conformance-") as directory:
            program = Path(directory) / "case.sok"
            program.write_text(source + "\n", encoding="utf-8")
            return subprocess.run(
                [str(NATIVE_BIN), "run", str(program)],
                check=False,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )

    def run_native(self, source):
        result = self.run_native_result(source)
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

    def test_native_builtin_names_are_immutable_in_global_scope(self):
        for source in ("tetep panjang = 1", "robah kana_angka = 2", "panjang = 1", "mun leres { panjang = 1 }"):
            with self.subTest(source=source):
                with self.assertRaises(SOKRuntimeError):
                    Interpreter(output=lambda value: None).run(source)
                native = self.run_native_result(source)
                self.assertNotEqual(native.returncode, 0)
                self.assertIn("SOK runtime error", native.stderr)

    def test_native_reports_lexical_syntax_and_runtime_errors(self):
        cases = (
            ("lexical", "tulis @", 65, "SOK lexical error"),
            ("syntax", "tulis (", 65, "SOK syntax error"),
            ("runtime", "tulis 1 / 0", 70, "SOK runtime error"),
        )
        for name, source, status, diagnostic in cases:
            with self.subTest(error=name):
                result = self.run_native_result(source)
                self.assertEqual(result.returncode, status)
                self.assertIn(diagnostic, result.stderr)

    def test_native_runtime_diagnostics_report_exact_locations(self):
        cases = (
            ("tulis 1 / 0", "line 1, column 9"),
            ("tulis 1\n  tulis 1 / 0", "line 2, column 11"),
        )
        for source, location in cases:
            with self.subTest(source=source):
                result = self.run_native_result(source)
                self.assertEqual(result.returncode, 70)
                self.assertIn(f"SOK runtime error at {location}", result.stderr)

    def test_native_lexical_and_syntax_diagnostics_report_exact_locations(self):
        cases = (
            ("lexical", "tulis 1\n  @", "at 2:3"),
            ("syntax", "tulis 1\n  tulis )", "at 2:9"),
        )
        for name, source, location in cases:
            with self.subTest(error=name):
                result = self.run_native_result(source)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(location, result.stderr)

    def test_deeply_nested_closures_survive_prototype_array_growth(self):
        depth = 17
        body = "balikeun 42"
        for index in reversed(range(depth)):
            body = f"fungsi f{index + 1}() {{\n{body}\n}}\nbalikeun f{index + 1}"
        source = f"fungsi f0() {{\n{body}\n}}\nrobah f = f0()\n"
        source += "f = f()\n" * depth
        source += "tulis f"
        self.assertEqual(self.run_reference(source), ["42"])
        self.assertEqual(self.run_native(source), ["42"])

    def test_native_binary64_integer_precision_boundary_is_explicit(self):
        source = (
            "tulis 9007199254740991 == 9007199254740992\n"
            "tulis 9007199254740992 == 9007199254740993\n"
            "tulis 9007199254740993\n"
            "tulis (9007199254740992 + 1) == 9007199254740992\n"
            'tulis panjang({9007199254740992: "a", 9007199254740993: "b"})'
        )
        # Native numeric storage is binary64: integers above 2**53 cannot all
        # be represented distinctly. This is an intentional, documented gap
        # from the Python reference interpreter's arbitrary-precision integers.
        self.assertEqual(
            self.run_native(source),
            ["salah", "leres", "9.00719925474099e+15", "leres", "1"],
        )

    def test_native_matches_reference_interpreter(self):
        for name, source, expected in PROGRAMS:
            with self.subTest(program=name):
                reference = self.run_reference(source)
                native = self.run_native(source)
                self.assertEqual(reference, expected)
                self.assertEqual(native, expected)
                self.assertEqual(native, reference)


    def run_reference_project(self, source, main_path):
        output = []
        Interpreter(output=lambda value: output.append(reference_text(value))).run(
            source, source_path=main_path
        )
        return output

    def run_native_project(self, main_path):
        return subprocess.run(
            [str(NATIVE_BIN), "run", str(main_path)],
            check=False,
            capture_output=True,
            text=True,
            encoding="utf-8",
        )

    def test_deferred_import_characterizes_current_caller_path_resolution(self):
        """Pin the known gap: deferred imports currently use the caller path.

        The desired S3D2 behavior is stdlib-helper because ambil_helper is
        defined by stdlib/matematika.sok. Until closures retain source identity,
        both current adapters resolve helper from the active caller instead.
        This is a characterization test, not the desired final semantics.
        """
        with tempfile.TemporaryDirectory(prefix="sok-deferred-import-") as directory:
            root = Path(directory)
            project = root / "project"
            stdlib = root / "stdlib"
            project.mkdir()
            stdlib.mkdir()

            (stdlib / "matematika.sok").write_text(
                'fungsi ambil_helper() {\n'
                '  paké helper\n'
                '  balikeun marker\n'
                '}\n',
                encoding="utf-8",
            )
            (stdlib / "helper.sok").write_text(
                'tetep marker = "stdlib-helper"\n', encoding="utf-8"
            )
            (project / "helper.sok").write_text(
                'tetep marker = "project-helper"\n', encoding="utf-8"
            )
            main = project / "main.sok"
            main_source = (
                "tulis ambil_helper()\n"
                "tulis ambil_helper()\n"
                "paké helper\n"
                "tulis marker\n"
            )
            main.write_text("paké matematika\\n" + main_source, encoding="utf-8")

            # The reference adapter has no separate stdlib search root. Load
            # the library while rooted at stdlib, then execute its exported
            # closure from a project entry point. This isolates the same
            # defining-module-versus-caller-path question without changing
            # the v0.1.0 import API or its compatibility contract.
            reference_output = []
            reference = Interpreter(output=reference_output.append)
            reference.module_root = stdlib.resolve()
            reference.current_source_path = stdlib / "bootstrap.sok"
            reference.import_module("matematika", reference.global_env)
            reference.run(main_source, source_path=main)
            self.assertEqual(
                reference_output,
                ["project-helper", "project-helper", "project-helper"],
            )

            # Native CLI supports a distinct standard-library root, so this
            # exercises the real project-vs-stdlib collision directly.
            native = subprocess.run(
                [
                    str(NATIVE_BIN),
                    "run",
                    "--stdlib",
                    str(stdlib),
                    str(main),
                ],
                check=False,
                capture_output=True,
                text=True,
                encoding="utf-8",
            )
            self.assertEqual(native.returncode, 0, msg=native.stderr)
            self.assertEqual(native.stderr, "")
            self.assertEqual(
                native.stdout.splitlines(),
                ["project-helper", "project-helper", "project-helper"],
            )

    def test_native_module_loading_matches_reference_interpreter(self):
        with tempfile.TemporaryDirectory(prefix="sok-module-conformance-") as directory:
            root = Path(directory)
            (root / "leaf.sok").write_text(
                'tulis "leaf"\ntetep dasar = 40\n', encoding="utf-8"
            )
            (root / "helper.sok").write_text(
                "paké leaf\nfungsi tambah(a, b) { balikeun a + b }\n",
                encoding="utf-8",
            )
            main = root / "main.sok"
            source = "paké helper\npaké helper\ntulis tambah(dasar, 2)"
            main.write_text(source + "\n", encoding="utf-8")

            reference = self.run_reference_project(source, main)
            native = self.run_native_project(main)
            self.assertEqual(reference, ["leaf", "42"])
            self.assertEqual(native.returncode, 0, msg=native.stderr)
            self.assertEqual(native.stderr, "")
            self.assertEqual(native.stdout.splitlines(), reference)

    def test_native_module_failures_match_reference_runtime_failure(self):
        with tempfile.TemporaryDirectory(prefix="sok-module-errors-") as directory:
            root = Path(directory)
            cases = (
                ("missing", "paké teu_aya", {}),
                ("cycle", "paké a", {
                    "a.sok": "paké b\n",
                    "b.sok": "paké a\n",
                }),
                ("collision", "tetep angka = 1\npaké data", {
                    "data.sok": "tetep angka = 99\n",
                }),
                ("builtin_collision", "paké data", {
                    "data.sok": "tetep panjang = 99\n",
                }),
            )
            for name, source, modules in cases:
                with self.subTest(error=name):
                    case_root = root / name
                    case_root.mkdir()
                    for filename, module_source in modules.items():
                        (case_root / filename).write_text(module_source, encoding="utf-8")
                    main = case_root / "main.sok"
                    main.write_text(source + "\n", encoding="utf-8")

                    with self.assertRaises(SOKRuntimeError):
                        self.run_reference_project(source, main)
                    native = self.run_native_project(main)
                    self.assertNotEqual(native.returncode, 0)
                    self.assertNotEqual(native.stderr, "")

    def test_native_module_loader_rejects_project_symlink_escape(self):
        with tempfile.TemporaryDirectory(prefix="sok-module-symlink-") as directory:
            root = Path(directory)
            project = root / "project"
            project.mkdir()
            outside = root / "outside.sok"
            outside.write_text('tulis "outside"\n', encoding="utf-8")
            (project / "kabur.sok").symlink_to(outside)
            main = project / "main.sok"
            source = "paké kabur"
            main.write_text(source + "\n", encoding="utf-8")

            with self.assertRaises(SOKRuntimeError):
                self.run_reference_project(source, main)
            native = self.run_native_project(main)
            self.assertNotEqual(native.returncode, 0)
            self.assertNotEqual(native.stderr, "")


if __name__ == "__main__":
    unittest.main()
