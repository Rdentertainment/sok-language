"""Differential AST checks for SOK-written statement and block parsing."""
from __future__ import annotations

import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from sok.parser import ParseError, parse as parse_reference  # noqa: E402


def sok_string(value: str) -> str:
    return (
        '"'
        + value.replace("\\", "\\\\").replace('"', '\\"')
        .replace("\n", "\\n").replace("\r", "\\r").replace("\t", "\\t")
        + '"'
    )


def reference_lines(source: str) -> list[str]:
    try:
        root = parse_reference(source)
    except ParseError as error:
        return [f"ERROR|{error.line}|{error.column}"]

    output: list[str] = []

    def visit(node, depth: int = 0) -> None:
        values = node.values
        detail = ""
        if node.kind == "literal":
            value = values[0]
            detail = "kosong" if value is None else (
                "leres" if value is True else ("salah" if value is False else str(value))
            )
        elif node.kind in ("variable", "import"):
            detail = str(values[0])
        elif node.kind == "binary":
            detail = str(values[1])
        elif node.kind == "unary":
            detail = str(values[0]).lower()
        elif node.kind == "declare":
            detail = str(values[0]) + "|" + ("leres" if values[2] else "salah")
        elif node.kind in ("assign", "for", "function"):
            detail = str(values[0])
        line = 0 if depth == 0 and node.kind == "block" else node.line
        column = 0 if depth == 0 and node.kind == "block" else node.column
        output.append(f"{node.kind}|{line}|{column}|{detail}")

        if node.kind == "block":
            for child in values[0]:
                visit(child, depth + 1)
        elif node.kind in ("print", "return", "expression"):
            if values[0] is not None:
                visit(values[0], depth + 1)
        elif node.kind in ("declare", "assign"):
            visit(values[1], depth + 1)
        elif node.kind == "if":
            visit(values[0], depth + 1)
            visit(values[1], depth + 1)
            if values[2] is not None:
                visit(values[2], depth + 1)
        elif node.kind == "while":
            visit(values[0], depth + 1)
            visit(values[1], depth + 1)
        elif node.kind == "for":
            visit(values[1], depth + 1)
            visit(values[2], depth + 1)
        elif node.kind == "function":
            for parameter in values[1]:
                output.append(f"parameter|0|0|{parameter}")
            visit(values[2], depth + 1)
        elif node.kind == "index_assign":
            visit(values[0], depth + 1)
            visit(values[1], depth + 1)
            visit(values[2], depth + 1)
        elif node.kind == "binary":
            visit(values[0], depth + 1)
            visit(values[2], depth + 1)
        elif node.kind == "unary":
            visit(values[1], depth + 1)
        elif node.kind == "call":
            visit(values[0], depth + 1)
            for child in values[1]:
                visit(child, depth + 1)
        elif node.kind == "index":
            visit(values[0], depth + 1)
            visit(values[1], depth + 1)
        elif node.kind == "list":
            for child in values[0]:
                visit(child, depth + 1)
        elif node.kind == "dict":
            for key, value in values[0]:
                visit(key, depth + 1)
                visit(value, depth + 1)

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
        "fungsi walk(node, depth) {\n"
        '    robah jenis = node["kind"]\n'
        '    robah detail = ""\n'
        '    robah garis = node["line"]\n'
        '    robah kolom = node["column"]\n'
        '    mun depth == 0 jeung jenis == "block" {\n'
        "        garis = 0\n"
        "        kolom = 0\n"
        "    }\n"
        '    mun jenis == "literal" {\n        detail = kana_teks(node["value"])\n    }\n'
        '    mun jenis == "variable" atawa jenis == "import" {\n        detail = node["name"]\n    }\n'
        '    mun jenis == "binary" atawa jenis == "unary" {\n        detail = node["operator"]\n    }\n'
        '    mun jenis == "declare" {\n        detail = node["name"] + "|" + kana_teks(node["mutable"])\n    }\n'
        '    mun jenis == "assign" atawa jenis == "for" atawa jenis == "function" {\n        detail = node["name"]\n    }\n'
        '    tulis jenis + "|" + kana_teks(garis) + "|" + kana_teks(kolom) + "|" + detail\n'
        '    mun jenis == "block" {\n        keur child dina node["statements"] {\n            walk(child, depth + 1)\n        }\n    }\n'
        '    mun jenis == "print" atawa jenis == "expression" {\n        walk(node["value"], depth + 1)\n    }\n'
        '    mun jenis == "return" {\n        mun node["value"] != kosong {\n            walk(node["value"], depth + 1)\n        }\n    }\n'
        '    mun jenis == "declare" atawa jenis == "assign" {\n        walk(node["value"], depth + 1)\n    }\n'
        '    mun jenis == "if" {\n        walk(node["condition"], depth + 1)\n        walk(node["then"], depth + 1)\n        mun node["else"] != kosong {\n            walk(node["else"], depth + 1)\n        }\n    }\n'
        '    mun jenis == "while" {\n        walk(node["condition"], depth + 1)\n        walk(node["body"], depth + 1)\n    }\n'
        '    mun jenis == "for" {\n        walk(node["iterable"], depth + 1)\n        walk(node["body"], depth + 1)\n    }\n'
        '    mun jenis == "function" {\n        keur parameter dina node["parameters"] {\n            tulis "parameter|0|0|" + parameter\n        }\n        walk(node["body"], depth + 1)\n    }\n'
        '    mun jenis == "index_assign" {\n        walk(node["target"]["object"], depth + 1)\n        walk(node["target"]["index"], depth + 1)\n        walk(node["value"], depth + 1)\n    }\n'
        '    mun jenis == "binary" {\n        walk(node["left"], depth + 1)\n        walk(node["right"], depth + 1)\n    }\n'
        '    mun jenis == "unary" {\n        walk(node["operand"], depth + 1)\n    }\n'
        '    mun jenis == "call" {\n        walk(node["callee"], depth + 1)\n        keur child dina node["arguments"] {\n            walk(child, depth + 1)\n        }\n    }\n'
        '    mun jenis == "index" {\n        walk(node["object"], depth + 1)\n        walk(node["index"], depth + 1)\n    }\n'
        '    mun jenis == "list" {\n        keur child dina node["items"] {\n            walk(child, depth + 1)\n        }\n    }\n'
        '    mun jenis == "dict" {\n        keur pair dina node["pairs"] {\n            walk(pair["key"], depth + 1)\n            walk(pair["value"], depth + 1)\n        }\n    }\n'
        "}\n"
        f"robah hasil = parse_program({sok_string(source)})\n"
        'mun hasil["error"] != kosong {\n'
        '    tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"])\n'
        "} lain {\n"
        '    walk(hasil["ast"], 0)\n'
        "}\n"
    )
    source_path = directory / f"statement-{index}.sok"
    bytecode_path = directory / f"statement-{index}.sokbc"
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
        raise SystemExit("usage: test_sok_written_statements.py NATIVE_SOK COMPILER_SOURCE")
    binary = Path(sys.argv[1]).resolve()
    compiler = Path(sys.argv[2]).resolve()
    fixtures = [
        "paké math\nrobah total = 2 + 3\ntetep pajeg = 1\ntulis total + pajeg",
        "mun leres {\n tulis 1\n} lain {\n tulis 2\n}",
        "salila salah {\n robah j = 0\n}",
        "keur item dina [1, 2] {\n tulis item\n}",
        "fungsi tambah(a, b) {\n balikeun a + b\n}\ntulis tambah(2, 3)",
        "robah x = 1\nx = x + 1\nx",
        "robah data = [1, 2]\ndata[0] = 3",
        "mun leres {\n mun salah {\n tulis 1\n }\n}",
        "balikeun",
        "tulis 1\ntulis 2",
    ]
    with tempfile.TemporaryDirectory(prefix="sok-statement-vm-diff-") as temporary:
        directory = Path(temporary)
        for index, source in enumerate(fixtures, start=1):
            expected = reference_lines(source)
            actual = vm_lines(binary, compiler, directory, source, index)
            if actual != expected:
                print(f"fixture {index} mismatch", file=sys.stderr)
                print(f"source: {source!r}", file=sys.stderr)
                print(f"expected: {expected!r}", file=sys.stderr)
                print(f"actual:   {actual!r}", file=sys.stderr)
                return 1
    print(f"SOK-written parser statement differential tests passed ({len(fixtures)} fixtures)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
