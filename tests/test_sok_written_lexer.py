"""Differential checks for the SOK-written lexer against the Python reference lexer."""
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
        .replace("\n", "\\n")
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


def reference_lines(source: str) -> list[str]:
    try:
        tokens = Lexer(source).scan()
    except LexerError as error:
        return [f"ERROR|{error.line}|{error.column}"]
    return [
        f"{token.kind}|{token.line}|{token.column}|{display_value(token.value)}"
        for token in tokens
    ]


def vm_lines(binary: Path, compiler: Path, directory: Path, source: str, index: int) -> list[str]:
    program = (
        "paké lexer\n"
        f"robah hasil = scan({sok_string(source)})\n"
        'mun hasil["error"] == kosong {\n'
        '    keur token dina hasil["tokens"] {\n'
        '        robah nilai = kana_teks(token["value"])\n'
        '        robah aman = ""\n'
        '        robah j = 0\n'
        '        salila j < panjang(nilai) {\n'
        '            robah karakter = nilai[j]\n'
        '            mun karakter == "\\n" { aman = aman + "~n~" }\n'
        '            mun karakter == "\\r" { aman = aman + "~r~" }\n'
        '            mun karakter == "\\t" { aman = aman + "~t~" }\n'
        '            mun karakter != "\\n" jeung karakter != "\\r" jeung karakter != "\\t" { aman = aman + karakter }\n'
        '            j = j + 1\n'
        '        }\n'
        '        tulis token["kind"] + "|" + kana_teks(token["line"]) + "|" + kana_teks(token["column"]) + "|" + aman\n'
        '    }\n'
        '} lain {\n'
        '    tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"])\n'
        '}\n'
    )
    source_path = directory / ("fixture-" + str(index) + ".sok")
    bytecode_path = directory / ("fixture-" + str(index) + ".sokbc")
    source_path.write_text(program, encoding="utf-8")
    subprocess.run([str(binary), "compile-native", "--compiler", str(compiler), str(source_path), str(bytecode_path)], check=True, capture_output=True, text=True)
    completed = subprocess.run([str(binary), "run-bytecode", "--stdlib", str(compiler), str(bytecode_path)], check=True, capture_output=True, text=True)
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
        "tulis @",
        "tulis 'string teu ditutup",
        "tulis tetep robah mun lain salila keur dina fungsi paké balikeun leres salah kosong jeung atawa teu",
        "+ - * / % ( ) { } [ ] , = == < <= > >= ! != :",
        "_foo foo_2 abc123\n# comment only\n\trobah x = 7",
        "tulis 'baris kahiji\nbaris kadua'\ntulis 9",
        "12 0 987654 3.14 0.25",
    ]
    with tempfile.TemporaryDirectory(prefix="sok-lexer-vm-diff-") as temporary:
        directory = Path(temporary)
        compiler = directory / "compiler"
        shutil.copytree(compiler_source, compiler)
        # The standalone bytecode VM has no source-module fallback.
        subprocess.run([str(binary), "compile-native", "--compiler", str(compiler), str(compiler / "lexer.sok"), str(compiler / "lexer.sokbc")], check=True, capture_output=True, text=True)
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
