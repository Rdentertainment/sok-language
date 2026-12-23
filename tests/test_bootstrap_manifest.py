from __future__ import annotations

import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path


REPO_ROOT = Path(__file__).resolve().parents[1]
WRITER = REPO_ROOT / "tools" / "write_bootstrap_manifest.py"
MODULES = (
    "lexer",
    "parser",
    "semantic",
    "verifier",
    "bytecode",
    "native",
    "pipeline",
    "module_interfaces",
    "compile_native",
)


class BootstrapManifestTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.compiler = self.root / "compiler"
        self.stage2 = self.root / "stage2"
        self.stage3 = self.root / "stage3"
        self.stage4 = self.root / "stage4"
        self.stage5 = self.root / "stage5"
        self.stage6 = self.root / "stage6"
        for directory in (self.compiler, self.stage2, self.stage3, self.stage4, self.stage5, self.stage6):
            directory.mkdir()
        self.source_commit = "a" * 40
        self.stage1_driver = self.root / "driver1.sokbc"
        self.stage2_driver = self.stage2 / "compile_native.sokbc"
        self.stage3_driver = self.stage3 / "compile_native.sokbc"
        self.stage4_driver = self.stage4 / "compile_native.sokbc"
        self.stage5_driver = self.stage5 / "compile_native.sokbc"
        self.stage6_driver = self.stage6 / "compile_native.sokbc"
        self.output = self.root / "manifest.json"
        self.runtime_binary = self.root / "sok-native"
        self.runtime_binary.write_bytes(b"native-runtime-binary")

        for module in MODULES:
            (self.compiler / f"{module}.sok").write_text(
                f"fungsi {module}()\\n    balik 1\\n", encoding="utf-8"
            )
            bytecode = f"bytecode:{module}\\n".encode()
            if module == "compile_native":
                self.stage1_driver.write_bytes(bytecode)
            else:
                (self.compiler / f"{module}.sokbc").write_bytes(bytecode)
            for directory in (self.stage2, self.stage3, self.stage4, self.stage5, self.stage6):
                (directory / f"{module}.sokbc").write_bytes(bytecode)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def run_writer(self) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [
                sys.executable,
                str(WRITER),
                "--compiler-dir",
                str(self.compiler),
                "--runtime-binary",
                str(self.runtime_binary),
                "--source-commit",
                self.source_commit,
                "--stage1-driver",
                str(self.stage1_driver),
                "--stage2-dir",
                str(self.stage2),
                "--stage3-dir",
                str(self.stage3),
                "--stage4-dir",
                str(self.stage4),
                "--stage5-dir",
                str(self.stage5),
                "--stage6-dir",
                str(self.stage6),
                "--stage2-driver",
                str(self.stage2_driver),
                "--stage3-driver",
                str(self.stage3_driver),
                "--stage4-driver",
                str(self.stage4_driver),
                "--stage5-driver",
                str(self.stage5_driver),
                "--stage6-driver",
                str(self.stage6_driver),
                "--output",
                str(self.output),
            ],
            check=False,
            capture_output=True,
            text=True,
        )

    def test_writes_deterministic_fixed_point_manifest(self) -> None:
        first = self.run_writer()
        self.assertEqual(first.returncode, 0, first.stderr)
        first_bytes = self.output.read_bytes()
        second = self.run_writer()
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertEqual(self.output.read_bytes(), first_bytes)

        manifest = json.loads(first_bytes)
        self.assertEqual(manifest["schema_version"], 6)
        self.assertEqual(manifest["bootstrap_kind"], "sok-compiler-fixed-point-rebuild")
        self.assertEqual(manifest["source_commit"], self.source_commit)
        self.assertEqual(manifest["runtime"]["kind"], "native-C11-execution-substrate")
        self.assertEqual(manifest["runtime"]["binary_sha256"], hashlib.sha256(self.runtime_binary.read_bytes()).hexdigest())
        self.assertEqual(manifest["bytecode_format_version"], 2)
        self.assertTrue(manifest["self_hosting"])
        self.assertIn("nine-file source tree", manifest["self_hosting_scope"])
        self.assertEqual(manifest["gate_b1_status"], "passed")
        self.assertEqual(manifest["gate_b1_verified_on"], "2026-12-23")
        self.assertEqual(
            manifest["gate_b1_conformance_inventory"],
            "tests/conformance/bootstrap_compiler_subset.json",
        )
        self.assertIn("final release-candidate gates pass", manifest["release_gate_status"])
        self.assertTrue(manifest["compiler_fixed_point_verified"])
        self.assertEqual(manifest["module_count"], len(MODULES))
        self.assertEqual([item["name"] for item in manifest["modules"]], list(MODULES))
        self.assertTrue(all(item["fixed_point_verified"] for item in manifest["modules"]))
        expected = hashlib.sha256((self.compiler / "lexer.sok").read_bytes()).hexdigest()
        self.assertEqual(manifest["modules"][0]["source_sha256"], expected)
        self.assertTrue(manifest["driver_chain"]["stage2_stage3_stage4_stage5_stage6_identical"])

    def test_rejects_stage_two_bytecode_mismatch(self) -> None:
        (self.stage2 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-2 bytecode differs from stage 1 for semantic", result.stderr)

    def test_rejects_stage_three_bytecode_mismatch(self) -> None:
        (self.stage3 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-3 bytecode differs from stage 2 for semantic", result.stderr)

    def test_rejects_stage_four_bytecode_mismatch(self) -> None:
        (self.stage4 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-4 bytecode differs from stage 3 for semantic", result.stderr)

    def test_rejects_stage_five_bytecode_mismatch(self) -> None:
        (self.stage5 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-5 bytecode differs from stage 4 for semantic", result.stderr)

    def test_rejects_stage_six_bytecode_mismatch(self) -> None:
        (self.stage6 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-6 bytecode differs from stage 5 for semantic", result.stderr)

    def test_rejects_driver_argument_that_does_not_match_stage_tree(self) -> None:
        external_driver = self.root / "external-driver.sokbc"
        external_driver.write_bytes(b"different-driver")
        self.stage4_driver = external_driver
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage4 driver does not match its compiler-tree module artifact", result.stderr)


if __name__ == "__main__":
    unittest.main()
