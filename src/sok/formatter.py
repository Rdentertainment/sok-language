"""Conservative source formatter for SOK."""
from __future__ import annotations


def _scan_line(line: str, depth: int, quote: str | None, escaped: bool):
    """Count structural braces while ignoring strings and comments."""
    i = 0
    while i < len(line):
        char = line[i]
        if quote is not None:
            if escaped:
                escaped = False
            elif char == "\\\\":
                escaped = True
            elif char == quote:
                quote = None
            i += 1
            continue
        if char == "#":
            break
        if char in ("\\\"", "'"):
            quote = char
        elif char == "{":
            depth += 1
        elif char == "}":
            depth = max(0, depth - 1)
        i += 1
    return depth, quote, escaped


def _leading_closures(line: str) -> int:
    count = 0
    for char in line.lstrip():
        if char == "}":
            count += 1
        else:
            break
    return count


def format_source(source: str, indent_width: int = 4) -> str:
    """Normalize indentation, trailing whitespace, and the final newline.

    String contents (including multiline strings), comments, and all non-leading
    source text are preserved. Indentation follows curly-brace nesting.
    """
    if indent_width < 1:
        raise ValueError("indent_width kudu leuwih ti nol")
    if not source:
        return ""

    lines = source.splitlines()
    formatted = []
    depth = 0
    quote = None
    escaped = False

    for line in lines:
        if quote is not None:
            # A line inside a multiline string is data, not formatting.
            formatted.append(line)
            depth, quote, escaped = _scan_line(line, depth, quote, escaped)
            # Newline is part of the string; reset escape state only when the
            # preceding backslash did not consume a character on this line.
            continue

        stripped = line.strip()
        if not stripped:
            formatted.append("")
            continue

        indent = max(0, depth - _leading_closures(stripped))
        formatted.append((" " * (indent * indent_width)) + stripped)
        depth, quote, escaped = _scan_line(stripped, depth, quote, escaped)

    return "\\n".join(formatted).rstrip("\\n") + "\\n"
