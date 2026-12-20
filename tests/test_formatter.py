import unittest
from tempfile import TemporaryDirectory
from pathlib import Path

from sok.formatter import format_source
from sok.__main__ import main


class SOKFormatterTests(unittest.TestCase):
    def test_normalizes_nested_block_indentation(self):
        source = 'fungsi conto(){\ntulis "a"\nmun leres {\ntulis "b"\n}\n}'
        expected = 'fungsi conto(){\n    tulis "a"\n    mun leres {\n        tulis "b"\n    }\n}\n'
        self.assertEqual(format_source(source), expected)

    def test_preserves_comments_and_string_contents(self):
        source = 'mun leres {\n# komentar { teu meunang nambah depth\ntulis "a  # { teks" # komentar }\n}'
        expected = 'mun leres {\n    # komentar { teu meunang nambah depth\n    tulis "a  # { teks" # komentar }\n}\n'
        self.assertEqual(format_source(source), expected)

    def test_preserves_multiline_string_content(self):
        source = 'tulis "baris kahiji\n    baris kadua\nbaris katilu"\ntulis 1'
        self.assertEqual(format_source(source), source + '\n')

    def test_blank_lines_and_final_newline_are_stable(self):
        source = 'tulis 1  \n\n  tulis 2'
        expected = 'tulis 1\n\ntulis 2\n'
        self.assertEqual(format_source(source), expected)

    def test_formatting_is_idempotent(self):
        source = 'mun leres {\ntulis 1\nmun salah {\ntulis 2\n}\n}'
        once = format_source(source)
        self.assertEqual(format_source(once), once)

    def test_indent_width_must_be_positive(self):
        with self.assertRaises(ValueError):
            format_source('tulis 1', 0)

    def test_cli_check_and_write(self):
        with TemporaryDirectory() as directory:
            path = Path(directory) / "conto.sok"
            path.write_text('mun leres {\ntulis 1\n}', encoding="utf-8")
            self.assertEqual(main(["format", str(path), "--check"]), 1)
            self.assertEqual(main(["format", str(path)]), 0)
            self.assertEqual(main(["format", str(path), "--check"]), 0)
