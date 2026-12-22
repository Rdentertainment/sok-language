"""Differential AST checks for SOK-written statement and block parsing."""
from __future__ import annotations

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
        elif node.kind in ("declare",):
            detail = f"{values[0]}|{str(values[2]).lower()}"
        elif node.kind in ("assign",):
            detail = str(values[0])
        elif node.kind == "for":
            detail = str(values[0])
        elif node.kind == "function":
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


def vm_lines(binary: Path, compiler_source: Path, directory: Path, source: str, index: int) -> list[str]:
    program = (
        "paké parser\n"
        "fungsi walk(node, depth) {\n"
        '    robah jenis = node["kind"]\n'
        '    robah detail = ""\n'
        '    robah garis = node["line"]\n'
        '    robah kolom = node["column"]\n'
        '    mun depth == 0 jeung jenis == "block" { garis = 0 kolom = 0 }\n'
        '    mun jenis == "literal" { detail = kana_teks(node["value"]) }\n'
        '    mun jenis == "variable" atawa jenis == "import" { detail = node["name"] }\n'
        '    mun jenis == "binary" atawa jenis == "unary" { detail = node["operator"] }\n'
        '    mun jenis == "declare" { detail = node["name"] + "|" + kana_teks(node["mutable"]) }\n'
        '    mun jenis == "assign" atawa jenis == "for" atawa jenis == "function" { detail = node["name"] }\n'
        '    tulis jenis + "|" + kana_teks(garis) + "|" + kana_teks(kolom) + "|" + detail\n'
        '    mun jenis == "block" { keur child dina node["statements"] { walk(child, depth + 1) } }\n'
        '    mun jenis == "parameter" { tulis "parameter|0|0|" + node["name"] }\n'
        '    mun jenis == "print" atawa jenis == "expression" { walk(node["value"], depth + 1) }\n'
        '    mun jenis == "return" { mun node["value"] != kosong { walk(node["value"], depth + 1) } }\n'
        '    mun jenis == "declare" atawa jenis == "assign" { walk(node["value"], depth + 1) }\n'
        '    mun jenis == "if" { walk(node["condition"], depth + 1) walk(node["then"], depth + 1) mun node["else"] != kosong { walk(node["else"], depth + 1) } }\n'
        '    mun jenis == "while" { walk(node["condition"], depth + 1) walk(node["body"], depth + 1) }\n'
        '    mun jenis == "for" { walk(node["iterable"], depth + 1) walk(node["body"], depth + 1) }\n'
        '    mun jenis == "function" { keur parameter dina node["parameters"] { tulis "parameter|0|0|" + parameter } walk(node["body"], depth + 1) }\n'
        '    mun jenis == "index_assign" { walk(node["target"]["object"], depth + 1) walk(node["target"]["index"], depth + 1) walk(node["value"], depth + 1) }\n'
        '    mun jenis == "binary" { walk(node["left"], depth + 1) walk(node["right"], depth + 1) }\n'
        '    mun jenis == "unary" { walk(node["operand"], depth + 1) }\n'
        '    mun jenis == "call" { walk(node["callee"], depth + 1) keur child dina node["arguments"] { walk(child, depth + 1) } }\n'
        '    mun jenis == "index" { walk(node["object"], depth + 1) walk(node["index"], depth + 1) }\n'
        '    mun jenis == "list" { keur child dina node["items"] { walk(child, depth + 1) } }\n'
        '    mun jenis == "dict" { keur pair dina node["pairs"] { walk(pair["key"], depth + 1) walk(pair["value"], depth + 1) } }\n'
        '}\n'
        f"robah hasil = parse_program({sok_string(source)})\n"
        'mun hasil["error"] != kosong { tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"]) } lain { walk(hasil["ast"], 0) }\n'
    )
    source_path = directory / f"statement-{index}.sok"
    bytecode_path = directory / f"statement-{index}.sokbc"
    source_path.write_text(program, encoding="utf-8")
    subprocess.run(
        [str(binary), "compile-native", "--compiler", str(compiler_source), str(source_path), str(bytecode_path)],
        check=True, capture_output=True, text=True,
    )
    completed = subprocess.run(
        [str(binary), "run-bytecode", "--stdlib", str(compiler_source), str(bytecode_path)],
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
