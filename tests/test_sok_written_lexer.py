"""Differential checks for the SOK-written lexer against the Python reference lexer."""
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "src"))
from sok.lexer import Lexer, LexerError  # noqa: E402


def sok_string(value: str) -> str:
    escaped = (
        value.replace("\\", "\\\\")
        .replace('"', '\\"')
        .replace("\n", "\n")
        .replace("\r", "\\r")
        .replace("\t", "\\t")
    )
    return '"' + escaped + '"'


def display_value(value: object) -> str:
    if value is True:
        return "leres"
    if value is False:
        return "salah"
    if value is None:
        return "kosong"
    return str(value).replace("\n", "~n~").replace("\r", "~r~").replace("\t", "~t~")


def source_lexeme(source: str, token: object, line_starts: list[int]) -> str:
    """Recover the exact source spelling using the reference token's start position."""
    if token.kind == "EOF":
        return ""
    offset = line_starts[token.line - 1] + token.column - 1
    if token.kind == "NEWLINE":
        return source[offset:offset + 1]
    if token.kind == "STRING":
        quote = source[offset]
        end = offset + 1
        while end < len(source):
            if source[end] == "\\":
                end += 2
                continue
            if source[end] == quote:
                return source[offset:end + 1]
            end += 1
        return source[offset:end]
    if token.kind == "NUMBER":
        end = offset
        while end < len(source) and source[end].isdigit():
            end += 1
        if end < len(source) and source[end] == "." and end + 1 < len(source) and source[end + 1].isdigit():
            end += 1
            while end < len(source) and source[end].isdigit():
                end += 1
        return source[offset:end]
    if token.kind == "IDENT" or token.kind in {
        "TULIS", "TETEP", "ROBAH", "MUN", "LAIN", "SALILA", "KEUR",
        "DINA", "FUNGSI", "IMPORT", "BALIKEUN", "TRUE", "FALSE", "NULL",
        "JEUNG", "ATAWA", "TEU",
    }:
        end = offset
        while end < len(source) and (source[end].isalnum() or source[end] == "_"):
            end += 1
        return source[offset:end]
    if token.kind in {"==", "!=", "<=", ">="}:
        return source[offset:offset + 2]
    return source[offset:offset + 1]


def reference_lines(source: str) -> list[str]:
    try:
        tokens = Lexer(source).scan()
    except LexerError as error:
        return [f"ERROR|{error.line}|{error.column}"]
    line_starts = [0]
    line_starts.extend(index + 1 for index, char in enumerate(source) if char == "\n")
    return [
        f"{token.kind}|{token.line}|{token.column}|{display_value(token.value)}|"
        f"{display_value(source_lexeme(source, token, line_starts))}"
        for token in tokens
    ]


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
        'fungsi amankeun(teks) {\n'
        '    robah aman = ""\n'
        '    robah j = 0\n'
        '    salila j < panjang(teks) {\n'
        '        robah karakter = teks[j]\n'
        '        mun karakter == "\\n" { aman = aman + "~n~" }\n'
        '        mun karakter == "\\r" { aman = aman + "~r~" }\n'
        '        mun karakter == "\\t" { aman = aman + "~t~" }\n'
        '        mun karakter != "\\n" jeung karakter != "\\r" jeung karakter != "\\t" { aman = aman + karakter }\n'
        '        j = j + 1\n'
        '    }\n'
        '    balikeun aman\n'
        '}\n'
        "paké lexer\n"
        f"robah hasil = scan({sok_string(source)})\n"
        'mun hasil["error"] == kosong {\n'
        '    keur token dina hasil["tokens"] {\n'
        '        robah nilai = kana_teks(token["value"])\n'
        '        robah leksim = kana_teks(token["lexeme"])\n'
        '        tulis token["kind"] + "|" + kana_teks(token["line"]) + "|" + kana_teks(token["column"]) + "|" + amankeun(nilai) + "|" + amankeun(leksim)\n'
        '    }\n'
        '} lain {\n'
        '    tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"])\n'
        '}\n'
    )
    source_path = directory / ("fixture-" + str(index) + ".sok")
    bytecode_path = directory / ("fixture-" + str(index) + ".sokbc")
    source_path.write_text(program, encoding="utf-8")
    compile_source(binary, compiler, source_path, bytecode_path)
    module_dir = os.environ.get("SOK_COMPILER_MODULE_DIR")
    runtime_modules = Path(module_dir).resolve() if module_dir else compiler
    completed = subprocess.run([str(binary), "run-bytecode", "--stdlib", str(runtime_modules), str(bytecode_path)], check=True, capture_output=True, text=True)
    return completed.stdout.splitlines()


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: test_sok_written_lexer.py NATIVE_SOK COMPILER_SOURCE")
    binary = Path(sys.argv[1]).resolve()
    compiler_source = Path(sys.argv[2]).resolve()
    fixtures = [
        "",
        'robah total = 12.5\npaké matematika\ntulis "halo"\na == b != c <= d >= e # comment\n',
        'tulis \'a\\nb\'\ntulis "escaped\\\\quote"\n',
        'tulis "é"\r\ntulis 42\r\n',
        "tulis 'é🙂' tulis 1",
        "tulis éclair",
        "tulis λ",
        "tulis ١",
        "tulis ²",
        "tulis @",
        "tulis 'string teu ditutup",
        "tulis tetep robah mun lain salila keur dina fungsi paké balikeun leres salah kosong jeung atawa teu",
        "+ - * / % ( ) { } [ ] , = == < <= > >= ! != :",
        "_foo foo_2 abc123\n# comment only\n\trobah x = 7",
        "tulis 'baris kahiji\nbaris kadua'\ntulis 9",
        "tulis 'escaped\\" + "\n" + "newline'\ntulis 1",
        "12 0 987654 3.14 0.25",
        """tulis 'kutip \\'jero'\ntulis "kutip \\"jero"\ntulis 0007 1.25""",
    ]
    with tempfile.TemporaryDirectory(prefix="sok-lexer-vm-diff-") as temporary:
        directory = Path(temporary)
        compiler = directory / "compiler"
        shutil.copytree(compiler_source, compiler)
        # The standalone bytecode VM has no source-module fallback.
        # Compile the lexer with the selected compiler driver. In the stage-5
        # bootstrap test this must use the bootstrapped driver and bytecode-only
        # module loading, never the native seed compiler.
        compile_source(binary, compiler, compiler / "lexer.sok", compiler / "lexer.sokbc")
        for index, source in enumerate(fixtures, start=1):
            expected = reference_lines(source)
            actual = vm_lines(binary, compiler, directory, source, index)
            if actual != expected:
                print(f"fixture {index} mismatch", file=sys.stderr)
                print(f"source: {source!r}", file=sys.stderr)
                print(f"expected: {expected!r}", file=sys.stderr)
                print(f"actual:   {actual!r}", file=sys.stderr)
                return 1
    print(f"SOK-written lexer bytecode-VM differential tests passed ({len(fixtures)} fixtures)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
