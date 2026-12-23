"""Keep the owner-approved bootstrap compiler boundary and fixture inventory in sync."""

import ast
import json
from pathlib import Path
import unittest

ROOT = Path(__file__).resolve().parents[2]
INVENTORY = ROOT / "tests" / "conformance" / "bootstrap_compiler_subset.json"


def assignment_list_size(tree: ast.AST, name: str, *, inside_main: bool = False) -> int:
    scope = tree
    if inside_main:
        scope = next(
            node for node in tree.body
            if isinstance(node, ast.FunctionDef) and node.name == "main"
        )
    for node in ast.walk(scope):
        if isinstance(node, ast.Assign) and any(
            isinstance(target, ast.Name) and target.id == name for target in node.targets
        ):
            if isinstance(node.value, (ast.List, ast.Tuple)):
                return len(node.value.elts)
    raise AssertionError(f"could not find literal list assignment for {name}")


class BootstrapCompilerInventoryTests(unittest.TestCase):
    def test_inventory_is_owner_approved_and_explicit(self):
        data = json.loads(INVENTORY.read_text(encoding="utf-8"))
        self.assertEqual(data["schema_version"], 1)
        self.assertEqual(data["status"], "owner_approved_frozen")
        self.assertEqual(data["approved_on"], "2026-12-23")
        for key in (
            "compiler_pipeline", "lexical_scope", "expression_scope",
            "statement_scope", "semantic_checks", "explicit_exclusions",
            "fixture_counts", "fixture_sources",
        ):
            self.assertIn(key, data)

    def test_declared_fixture_counts_match_executable_harnesses(self):
        counts = json.loads(INVENTORY.read_text(encoding="utf-8"))["fixture_counts"]
        sources = {
            "compiler_positive": ("tests/test_sok_written_compiler.py", "PROGRAMS", False),
            "compiler_negative_semantic": ("tests/test_sok_written_compiler.py", "NEGATIVE_PROGRAMS", False),
            "lexer": ("tests/test_sok_written_lexer.py", "fixtures", True),
            "expression_parser": ("tests/test_sok_written_parser.py", "fixtures", True),
            "statement_parser": ("tests/test_sok_written_statements.py", "fixtures", True),
        }
        for key, (path, variable, inside_main) in sources.items():
            with self.subTest(fixture_set=key):
                tree = ast.parse((ROOT / path).read_text(encoding="utf-8"), filename=path)
                self.assertEqual(
                    assignment_list_size(tree, variable, inside_main=inside_main),
                    counts[key],
                )


if __name__ == "__main__":
    unittest.main()
