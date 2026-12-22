"""Differential AST checks for the SOK-written expression parser."""
from __future__ import annotations

import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from sok.parser import ParseError, parse as parse_reference  # noqa: E402


def sok_string(value: str) -> str:
    return (
        '"'
        + value.replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")
        + '"'
    )


def reference_lines(source: str) -> list[str]:
    try:
        program = parse_reference(source)
        if program.kind != "block" or len(program.values[0]) != 1 or program.values[0][0].kind != "expression":
            raise AssertionError("expression differential fixture did not produce one expression statement")
        root = program.values[0][0].values[0]
    except ParseError as error:
        line = getattr(error, "line", None)
        column = getattr(error, "column", None)
        return [f"ERROR|{line}|{column}"]

    output: list[str] = []

    def visit(node) -> None:
        values = node.values
        detail = ""
        if node.kind == "literal":
            value = values[0]
            detail = "kosong" if value is None else ("leres" if value is True else ("salah" if value is False else str(value)))
        elif node.kind == "variable":
            detail = str(values[0])
        elif node.kind == "binary":
            detail = str(values[1])
        elif node.kind == "unary":
            detail = str(values[0]).lower()
        output.append(f"{node.kind}|{node.line}|{node.column}|{detail}")

        if node.kind == "binary":
            visit(values[0])
            visit(values[2])
        elif node.kind == "unary":
            visit(values[1])
        elif node.kind == "call":
            visit(values[0])
            for child in values[1]:
                visit(child)
        elif node.kind == "index":
            visit(values[0])
            visit(values[1])
        elif node.kind == "list":
            for child in values[0]:
                visit(child)
        elif node.kind == "dict":
            for key, value in values[0]:
                visit(key)
                visit(value)

    visit(root)
    return output



def compile_source(binary: Path, compiler: Path, source: Path, bytecode: Path) -> None:
    driver_bytecode = os.environ.get("SOK_COMPILER_DRIVER_BYTECODE")
    module_dir = os.environ.get("SOK_COMPILER_MODULE_DIR")
    if bool(driver_bytecode) != bool(module_dir):
        raise AssertionError(
            "SOK_COMPILER_DRIVER_BYTECODE and SOK_COMPILER_MODULE_DIR must be set together"
        )
    if driver_bytecode and module_dir:
        command = [
            str(binary), "compile-native",
            "--driver-bytecode", driver_bytecode,
            "--bytecode-modules-only", "--compiler", module_dir,
            str(source), str(bytecode),
        ]
    else:
        command = [
            str(binary), "compile-native", "--compiler", str(compiler),
            str(source), str(bytecode),
        ]
    subprocess.run(command, check=True, capture_output=True, text=True)


def vm_lines(binary: Path, compiler: Path, directory: Path, source: str, index: int) -> list[str]:
    program = (
        "paké parser\n"
        "fungsi walk(node) {\n"
        '    robah jenis = node["kind"]\n'
        '    robah detail = ""\n'
        '    mun jenis == "literal" { detail = kana_teks(node["value"]) }\n'
        '    mun jenis == "variable" { detail = node["name"] }\n'
        '    mun jenis == "binary" atawa jenis == "unary" { detail = node["operator"] }\n'
        '    tulis jenis + "|" + kana_teks(node["line"]) + "|" + kana_teks(node["column"]) + "|" + detail\n'
        '    mun jenis == "binary" {\n        walk(node["left"])\n        walk(node["right"])\n    }\n'
        '    mun jenis == "unary" {\n        walk(node["operand"])\n    }\n'
        '    mun jenis == "call" {\n        walk(node["callee"])\n        keur child dina node["arguments"] {\n            walk(child)\n        }\n    }\n'
        '    mun jenis == "index" {\n        walk(node["object"])\n        walk(node["index"])\n    }\n'
        '    mun jenis == "list" {\n        keur child dina node["items"] {\n            walk(child)\n        }\n    }\n'
        '    mun jenis == "dict" {\n        keur pair dina node["pairs"] {\n            walk(pair["key"])\n            walk(pair["value"])\n        }\n    }\n'
        '}\n'
        f"robah hasil = parse({sok_string(source)})\n"
        'mun hasil["error"] != kosong {\n'
        '    tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"])\n'
        '} lain { walk(hasil["ast"]) }\n'
    )
    source_path = directory / f"parser-{index}.sok"
    bytecode_path = directory / f"parser-{index}.sokbc"
    source_path.write_text(program, encoding="utf-8")
    compile_source(binary, compiler, source_path, bytecode_path)
    module_dir = os.environ.get("SOK_COMPILER_MODULE_DIR")
    runtime_modules = Path(module_dir).resolve() if module_dir else compiler
    completed = subprocess.run(
        [str(binary), "run-bytecode", "--stdlib", str(runtime_modules), str(bytecode_path)],
        check=True, capture_output=True, text=True,
    )
    return completed.stdout.splitlines()


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: test_sok_written_parser.py NATIVE_SOK COMPILER_SOURCE")
    binary = Path(sys.argv[1]).resolve()
    compiler_source = Path(sys.argv[2]).resolve()
    fixtures = [
        "1 + 2 * 3",
        "leres atawa salah jeung teu kosong",
        "-(12 + nilai) / 3",
        "jumlah(4, 5 + 6)",
        "[10, 20 + 1][1]",
        '{"umur": 24, "aktif": leres}',
        "foo(bar)[indeks] != 9",
        "((a + b) * (c - d))",
        "1 +",
        "(1 + 2",
        "[1, 2",
        '{"konci" 1}',
        "1 2",
    ]
    with tempfile.TemporaryDirectory(prefix="sok-parser-vm-diff-") as temporary:
        directory = Path(temporary)
        compiler = directory / "compiler"
        shutil.copytree(compiler_source, compiler)
        compile_source(binary, compiler, compiler / "parser.sok", compiler / "parser.sokbc")
        for index, source in enumerate(fixtures, start=1):
            expected = reference_lines(source)
            actual = vm_lines(binary, compiler, directory, source, index)
            if actual != expected:
                print(f"fixture {index} mismatch", file=sys.stderr)
                print(f"source: {source!r}", file=sys.stderr)
                print(f"expected: {expected!r}", file=sys.stderr)
                print(f"actual:   {actual!r}", file=sys.stderr)
                return 1
    print(f"SOK-written parser expression differential tests passed ({len(fixtures)} fixtures)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
