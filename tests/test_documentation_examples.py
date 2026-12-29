"""Execute fenced SOK examples and check outputs when explicitly documented.

The examples are run by the Python reference interpreter. Multi-file module
examples use comment markers such as "# matematika.sok" and "# main.sok" to
materialize their virtual source files in a temporary project directory.

A SOK comment of the form "# EXPECT: <JSON value>" declares one expected
value emitted by a `tulis` statement. Multiple directives declare output
values in order. Examples without directives remain execution-only checks.
"""

import json
import re
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from sok.interpreter import Interpreter


ROOT = Path(__file__).resolve().parents[1]
DOCUMENTATION_LANGUAGES = ("en", "su")
SPECIFICATION_PAGE = ROOT / "SPECIFICATION.md"


def documentation_pages():
    """Discover the normative specification and every page in both editions."""
    return (SPECIFICATION_PAGE,) + tuple(
        path
        for language in DOCUMENTATION_LANGUAGES
        for path in sorted((ROOT / language).glob("*.md"))
    )


SOK_FENCE = re.compile(r"```sok[ \\t]*\\r?\\n(.*?)\\r?\\n```", re.DOTALL)
MODULE_MARKER = re.compile(r"^#\\s+([A-Za-z_][A-Za-z0-9_]*\\.sok)\\s*$")
EXPECTED_OUTPUT_MARKER = "# EXPECT:"


def extract_expected_output(source):
    """Remove output directives from source and decode their JSON values."""
    program_lines = []
    expected = []

    for line_number, line in enumerate(source.splitlines(), start=1):
        directive = line.lstrip()
        if directive.startswith(EXPECTED_OUTPUT_MARKER):
            encoded = directive[len(EXPECTED_OUTPUT_MARKER):].strip()
            try:
                expected.append(json.loads(encoded))
            except json.JSONDecodeError as error:
                raise AssertionError(
                    f"invalid JSON output expectation on example line {line_number}: {encoded!r}"
                ) from error
        else:
            program_lines.append(line)

    return "\\n".join(program_lines), expected


def materialize_example(source, directory):
    """Write one SOK snippet or its comment-delimited module files."""
    files = {}
    current_name = None
    current_lines = []
    preamble = []

    def finish_file():
        if current_name is not None:
            files[current_name] = "\\n".join(current_lines).strip() + "\\n"

    for line in source.splitlines():
        marker = MODULE_MARKER.match(line)
        if marker:
            finish_file()
            current_name = marker.group(1)
            current_lines = []
        elif current_name is None:
            preamble.append(line)
        else:
            current_lines.append(line)

    finish_file()

    if files:
        if "\\n".join(preamble).strip():
            raise AssertionError("module example has source text before its file markers")
        for name, contents in files.items():
            (directory / name).write_text(contents, encoding="utf-8")
        entry = directory / "main.sok"
        if not entry.is_file():
            raise AssertionError("multi-file module example must define main.sok")
        return entry, entry.read_text(encoding="utf-8")

    entry = directory / "example.sok"
    entry.write_text(source, encoding="utf-8")
    return entry, source


class DocumentationExampleTests(unittest.TestCase):
    def test_expected_output_directives_are_removed_and_decoded(self):
        program, expected = extract_expected_output(
            'tulis "first"\\n# EXPECT: "first"\\n# EXPECT: 42'
        )
        self.assertEqual(program, 'tulis "first"')
        self.assertEqual(expected, ["first", 42])

    def test_specification_and_bilingual_sok_fenced_examples_execute(self):
        executed = 0
        pages = documentation_pages()
        self.assertTrue(pages, "no specification or bilingual documentation pages were discovered")
        for document in pages:
            relative_path = document.relative_to(ROOT).as_posix()
            markdown = document.read_text(encoding="utf-8")
            examples = list(SOK_FENCE.finditer(markdown))
            for index, match in enumerate(examples, start=1):
                source, expected = extract_expected_output(match.group(1))
                with self.subTest(document=relative_path, example=index):
                    with TemporaryDirectory() as temporary:
                        directory = Path(temporary)
                        entry, program = materialize_example(source, directory)
                        output = []
                        Interpreter(output.append).run(program, source_path=entry)
                        if expected:
                            self.assertEqual(output, expected)
                executed += 1

        self.assertGreater(executed, 0, "no fenced SOK examples were discovered")


if __name__ == "__main__":
    unittest.main()
