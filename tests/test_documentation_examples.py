"""Execute every fenced SOK example in the two documentation editions.

The examples are run by the Python reference interpreter. Multi-file module
examples use comment markers such as "# matematika.sok" and "# main.sok" to
materialize their virtual source files in a temporary project directory.
"""

import re
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from sok.interpreter import Interpreter


ROOT = Path(__file__).resolve().parents[1]
DOCUMENTS = (
    "en/README.md",
    "en/language-reference.md",
    "en/standard-library.md",
    "su/README.md",
    "su/katerangan-basa.md",
    "su/pustaka-baku.md",
)
SOK_FENCE = re.compile(r"```sok[ \t]*\r?\n(.*?)\r?\n```", re.DOTALL)
MODULE_MARKER = re.compile(r"^#\s+([A-Za-z_][A-Za-z0-9_]*\.sok)\s*$")


def materialize_example(source, directory):
    """Write one SOK snippet or its comment-delimited module files."""
    files = {}
    current_name = None
    current_lines = []
    preamble = []

    def finish_file():
        if current_name is not None:
            files[current_name] = "\n".join(current_lines).strip() + "\n"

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
        if "\n".join(preamble).strip():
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
    def test_all_bilingual_sok_fenced_examples_execute(self):
        executed = 0
        for relative_path in DOCUMENTS:
            document = ROOT / relative_path
            self.assertTrue(document.is_file(), f"missing documentation page: {relative_path}")
            markdown = document.read_text(encoding="utf-8")
            examples = list(SOK_FENCE.finditer(markdown))
            for index, match in enumerate(examples, start=1):
                source = match.group(1)
                with self.subTest(document=relative_path, example=index):
                    with TemporaryDirectory() as temporary:
                        directory = Path(temporary)
                        entry, program = materialize_example(source, directory)
                        output = []
                        Interpreter(output.append).run(program, source_path=entry)
                executed += 1

        self.assertGreater(executed, 0, "no fenced SOK examples were discovered")


if __name__ == "__main__":
    unittest.main()
