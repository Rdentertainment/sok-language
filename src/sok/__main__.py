"""Command-line entry point for SOK files, formatting, and the interactive shell."""
import argparse
import sys
from pathlib import Path

from .formatter import format_source
from .interpreter import Interpreter


def _delimiters_open(source):
    """Return whether a multiline submission still has an open delimiter."""
    pairs = {"(": ")", "[": "]", "{": "}"}
    stack = []
    quote = None
    escaped = False
    for line in source.splitlines():
        i = 0
        while i < len(line):
            char = line[i]
            if quote:
                if escaped:
                    escaped = False
                elif char == "\\\\":
                    escaped = True
                elif char == quote:
                    quote = None
                i += 1
                continue
            if char in ('"', "'"):
                quote = char
            elif char == "#":
                break
            elif char in pairs:
                stack.append(pairs[char])
            elif char in (")", "]", "}"):
                if stack and stack[-1] == char:
                    stack.pop()
            i += 1
    return bool(stack) or quote is not None


def run_repl(input_fn=input, output_fn=print, error_fn=None):
    """Run an interactive session; injectable I/O keeps the shell testable."""
    if error_fn is None:
        error_fn = lambda message: print(message, file=sys.stderr)
    interpreter = Interpreter(output_fn)
    buffer = []
    output_fn("SOK — Sunda Objektif Kreatif")
    output_fn("Ketik 'keluar' atawa 'exit' pikeun kaluar.")
    while True:
        try:
            line = input_fn("... " if buffer else "sok> ")
        except EOFError:
            if buffer:
                error_fn("SOK error: input teu lengkep.")
            break
        if not buffer and line.strip() in ("keluar", "exit"):
            break
        if not buffer and not line.strip():
            continue
        buffer.append(line)
        source = "\\n".join(buffer)
        if _delimiters_open(source):
            continue
        try:
            interpreter.run(source)
        except Exception as exc:
            error_fn(f"SOK error: {exc}")
        buffer.clear()
    return 0


def _format_command(argv):
    parser = argparse.ArgumentParser(prog="sok format", description="Rapihkeun kode sumber SOK")
    parser.add_argument("file", help="Path ka file .sok")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="Pariksa format tanpa ngarobah file")
    mode.add_argument("--stdout", action="store_true", help="Tampilkeun hasil ka terminal tanpa ngarobah file")
    args = parser.parse_args(argv)
    path = Path(args.file)
    try:
        original = path.read_text(encoding="utf-8")
        formatted = format_source(original)
        if args.check:
            if original != formatted:
                print(f"{path}: can rapih; jalankeun 'sok format {path}'", file=sys.stderr)
                return 1
            print(f"{path}: geus rapih")
            return 0
        if args.stdout:
            sys.stdout.write(formatted)
            return 0
        path.write_text(formatted, encoding="utf-8")
        print(f"{path}: geus dirapihkeun")
        return 0
    except (OSError, UnicodeError, ValueError) as exc:
        print(f"SOK format error: {exc}", file=sys.stderr)
        return 1


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    if argv and argv[0] == "format":
        return _format_command(argv[1:])

    parser = argparse.ArgumentParser(
        prog="sok", description="Run a SOK source file or start the interactive shell"
    )
    parser.add_argument("file", nargs="?", help="Path to a .sok source file")
    args = parser.parse_args(argv)
    if args.file is None:
        return run_repl()
    path = Path(args.file).resolve()
    try:
        source = path.read_text(encoding="utf-8")
        Interpreter().run(source, source_path=path)
    except Exception as exc:
        print(f"SOK error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
