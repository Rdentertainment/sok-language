"""End-to-end differential checks for the SOK-written compiler pipeline.

Each fixture is compiled by compiler/compile_native.sok through the native
runtime bridge, then executed as serialized SOKBC. Output is compared with
the Python reference interpreter.
"""
from __future__ import annotations

import math
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from sok.interpreter import Interpreter  # noqa: E402

NATIVE_BIN = ROOT / "runtime" / "native" / "build" / "sok"
COMPILER = ROOT / "compiler"

PROGRAMS = (
    ("arithmetic and precedence", "tulis 2 + 3 * 4\ntulis (20 - 5) / 3"),
    ("variables and reassignment", "robah angka = 8\nangka = angka - 3\ntulis angka"),
    ("boolean short circuit", "tulis salah jeung (1 / 0)\ntulis leres atawa (1 / 0)"),
    ("conditional branches", 'mun 4 > 2 { tulis "enya" } lain { tulis "henteu" }'),
    ("while loop", "robah i = 0\nsalila i < 3 { tulis i\ni = i + 1 }"),
    ("list iteration", "keur item dina [3, 6, 9] { tulis item }"),
    ("string iteration", 'keur hurup dina "SOK" { tulis hurup }'),
    ("list mutation and indexing", "robah data = [1, 2]\ndata[0] = 7\ntulis data[0]\ntulis panjang(data)"),
    ("dictionary indexing", 'tetep data = {"angka": [4, 8]}\ntulis data["angka"][1]'),
    ("functions and return", "fungsi tambah(a, b) { balikeun a + b }\ntulis tambah(4, 5)"),
    ("recursion", "fungsi faktorial(n) { mun n <= 1 { balikeun 1 }\nbalikeun n * faktorial(n - 1) }\ntulis faktorial(5)"),
    ("nested closure", "fungsi pembuat() {\n robah angka = 10\n fungsi tambah(x) { balikeun angka + x }\n balikeun tambah\n}\nrobah f = pembuat()\ntulis f(5)"),
    ("mutable closure capture", "fungsi pembuat() {\n robah angka = 1\n fungsi tambah() { angka = angka + 1\n balikeun angka }\n balikeun tambah\n}\nrobah f = pembuat()\ntulis f()\ntulis f()"),
    ("independent closure environments", "fungsi pembuat(awal) {\n robah angka = awal\n fungsi tambah() { angka = angka + 1\n balikeun angka }\n balikeun tambah\n}\nrobah a = pembuat(0)\nrobah b = pembuat(10)\ntulis a()\ntulis b()\ntulis a()"),
    ("dictionary builtins", 'tetep d = {"x": 1, "y": 2}\ntulis panjang(konci(d))\ntulis panjang(nilai(d))'),
)


NEGATIVE_PROGRAMS = (
    ("undefined variable", "tulis teuAya", "Variabel 'teuAya' teu kapanggih"),
    ("immutable reassignment", "tetep angka = 1\\nangka = 2", "'angka' teu bisa dirobah sabab make tetep"),
    ("duplicate declaration", "tetep angka = 1\\ntetep angka = 2", "'angka' geus dideklarasikeun dina lingkup ieu"),
    ("return outside function", "balikeun 1", "'balikeun' ngan bisa dipake di jero fungsi"),
    ("immutable loop variable", "keur item dina [1] { item = 2 }", "'item' teu bisa dirobah sabab make tetep"),
)

def reference_text(value: object) -> str:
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


def run_reference(source: str) -> list[str]:
    output: list[str] = []
    Interpreter(output=lambda value: output.append(reference_text(value))).run(source)
    return output


def run_sok_compiler(source: str, directory: Path, index: int) -> list[str]:
    source_path = directory / f"pipeline-{index}.sok"
    bytecode_path = directory / f"pipeline-{index}.sokbc"
    source_path.write_text(source + "\n", encoding="utf-8")
    driver_bytecode = os.environ.get("SOK_COMPILER_DRIVER_BYTECODE")
    module_dir = os.environ.get("SOK_COMPILER_MODULE_DIR")
    if bool(driver_bytecode) != bool(module_dir):
        raise AssertionError(
            "SOK_COMPILER_DRIVER_BYTECODE and SOK_COMPILER_MODULE_DIR must be set together"
        )
    if driver_bytecode and module_dir:
        command = [
            str(NATIVE_BIN), "compile-native",
            "--driver-bytecode", driver_bytecode,
            "--bytecode-modules-only", "--compiler", module_dir,
            str(source_path), str(bytecode_path),
        ]
    else:
        command = [
            str(NATIVE_BIN), "compile-native", "--compiler", str(COMPILER),
            str(source_path), str(bytecode_path),
        ]
    compiled = subprocess.run(
        command, check=False, capture_output=True, text=True, encoding="utf-8",
    )
    if compiled.returncode != 0:
        raise AssertionError(
            f"SOK-written compiler failed for fixture {index}:\n"
            f"stdout:\n{compiled.stdout}\nstderr:\n{compiled.stderr}\nsource:\n{source}"
        )
    executed = subprocess.run(
        [str(NATIVE_BIN), "run-bytecode", str(bytecode_path)],
        check=False, capture_output=True, text=True, encoding="utf-8",
    )
    if executed.returncode != 0:
        raise AssertionError(
            f"compiled SOKBC failed for fixture {index}:\n"
            f"stdout:\n{executed.stdout}\nstderr:\n{executed.stderr}\nsource:\n{source}"
        )
    if executed.stderr:
        raise AssertionError(f"unexpected SOKBC stderr for fixture {index}: {executed.stderr}")
    return executed.stdout.splitlines()


def assert_sok_compiler_rejects(source: str, expected_diagnostic: str, directory: Path, index: int) -> None:
    source_path = directory / f"invalid-{index}.sok"
    bytecode_path = directory / f"invalid-{index}.sokbc"
    source_path.write_text(source + "\\n", encoding="utf-8")
    driver_bytecode = os.environ.get("SOK_COMPILER_DRIVER_BYTECODE")
    module_dir = os.environ.get("SOK_COMPILER_MODULE_DIR")
    if bool(driver_bytecode) != bool(module_dir):
        raise AssertionError(
            "SOK_COMPILER_DRIVER_BYTECODE and SOK_COMPILER_MODULE_DIR must be set together"
        )
    if driver_bytecode and module_dir:
        command = [
            str(NATIVE_BIN), "compile-native",
            "--driver-bytecode", driver_bytecode,
            "--bytecode-modules-only", "--compiler", module_dir,
            str(source_path), str(bytecode_path),
        ]
    else:
        command = [
            str(NATIVE_BIN), "compile-native", "--compiler", str(COMPILER),
            str(source_path), str(bytecode_path),
        ]
    rejected = subprocess.run(
        command, check=False, capture_output=True, text=True, encoding="utf-8",
    )
    if rejected.returncode == 0:
        raise AssertionError(f"SOK-written compiler accepted invalid semantic fixture {index}: {source!r}")
    if "SOK compiler stage: semantic" not in rejected.stderr:
        raise AssertionError(
            f"fixture {index} failed outside the semantic stage: "
            f"stdout={rejected.stdout!r}, stderr={rejected.stderr!r}"
        )
    if expected_diagnostic not in rejected.stderr:
        raise AssertionError(
            f"fixture {index} missing expected diagnostic {expected_diagnostic!r}: "
            f"stderr={rejected.stderr!r}"
        )
    if bytecode_path.exists():
        raise AssertionError(f"rejected fixture {index} unexpectedly produced bytecode")


def main() -> int:
    if not NATIVE_BIN.is_file():
        raise SystemExit(f"native SOK binary not found: {NATIVE_BIN}")
    with tempfile.TemporaryDirectory(prefix="sok-written-pipeline-diff-") as temporary:
        directory = Path(temporary)
        for index, (name, source) in enumerate(PROGRAMS, start=1):
            expected = run_reference(source)
            actual = run_sok_compiler(source, directory, index)
            if actual != expected:
                print(f"fixture {index} ({name}) mismatch", file=sys.stderr)
                print(f"source: {source!r}", file=sys.stderr)
                print(f"Python reference: {expected!r}", file=sys.stderr)
                print(f"SOK-written compiler: {actual!r}", file=sys.stderr)
                return 1
        for index, (name, source, diagnostic) in enumerate(NEGATIVE_PROGRAMS, start=1):
            try:
                assert_sok_compiler_rejects(source, diagnostic, directory, index)
            except AssertionError as error:
                print(f"negative fixture {index} ({name}) failed: {error}", file=sys.stderr)
                return 1
    print(
        "SOK-written compiler pipeline differential tests passed "
        f"({len(PROGRAMS)} valid programs, {len(NEGATIVE_PROGRAMS)} semantic rejection cases)"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
