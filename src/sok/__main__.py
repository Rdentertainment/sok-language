"""Command-line entry point: python -m sok file.sok."""
import argparse
import sys
from pathlib import Path

from .interpreter import Interpreter


def main():
    parser = argparse.ArgumentParser(
        prog="sok", description="Run a SOK source file"
    )
    parser.add_argument("file", help="Path to a .sok source file")
    args = parser.parse_args()
    path = Path(args.file)

    try:
        source = path.read_text(encoding="utf-8")
        Interpreter().run(source)
    except (OSError, UnicodeError, Exception) as exc:
        print(f"SOK error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
