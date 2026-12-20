"""Differential checks for the SOK-written lexer against the Python reference lexer."""
from pathlib import Path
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


def reference_lines(source: str) -> list[str]:
    try:
        tokens = Lexer(source).scan()
    except LexerError as error:
        return [f"ERROR|{error.line}|{error.column}"]
    return [f"{token.kind}|{token.line}|{token.column}" for token in tokens]


def native_lines(binary: Path, stdlib: Path, source: str) -> list[str]:
    program = (
        "paké lexer\n"
        f"robah hasil = scan({sok_string(source)})\n"
        'mun hasil["error"] == kosong {\n'
        '    keur token dina hasil["tokens"] {\n'
        '        tulis token["kind"] + "|" + kana_teks(token["line"]) + "|" + kana_teks(token["column"])\n'
        "    }\n"
        "} lain {\n"
        '    tulis "ERROR|" + kana_teks(hasil["error"]["line"]) + "|" + kana_teks(hasil["error"]["column"])\n'
        "}\n"
    )
    with tempfile.TemporaryDirectory(prefix="sok-lexer-diff-") as directory:
        source_path = Path(directory) / "main.sok"
        source_path.write_text(program, encoding="utf-8")
        completed = subprocess.run(
            [str(binary), "run", "--stdlib", str(stdlib), str(source_path)],
            check=True,
            capture_output=True,
            text=True,
        )
        return completed.stdout.splitlines()


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: test_sok_written_lexer.py NATIVE_SOK COMPILER_STDLIB")
    binary = Path(sys.argv[1]).resolve()
    stdlib = Path(sys.argv[2]).resolve()
    fixtures = [
        'robah total = 12.5\npaké matematika\ntulis "halo"\na == b != c <= d >= e # comment\n',
        "tulis 'a\\nb'\ntulis \"escaped\\\\quote\"\n",
        'tulis "é"\r\ntulis 42\r\n',
        "tulis @",
        "tulis 'string teu ditutup",
    ]
    for index, source in enumerate(fixtures, start=1):
        expected = reference_lines(source)
        actual = native_lines(binary, stdlib, source)
        if actual != expected:
            print(f"fixture {index} mismatch", file=sys.stderr)
            print(f"source: {source!r}", file=sys.stderr)
            print(f"expected: {expected!r}", file=sys.stderr)
            print(f"actual:   {actual!r}", file=sys.stderr)
            return 1
    print(f"SOK-written lexer differential tests passed ({len(fixtures)} fixtures)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
