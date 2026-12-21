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
        self.compiler.mkdir()
        self.stage2.mkdir()
        self.stage1_driver = self.root / "driver1.sokbc"
        self.stage2_driver = self.root / "driver2.sokbc"
        self.stage3_driver = self.root / "driver3.sokbc"
        self.output = self.root / "manifest.json"

        for module in MODULES:
            (self.compiler / f"{module}.sok").write_text(
                f"fungsi {module}()\\n    balik 1\\n", encoding="utf-8"
            )
            bytecode = f"bytecode:{module}\\n".encode()
            if module == "compile_native":
                self.stage1_driver.write_bytes(bytecode)
            else:
                (self.compiler / f"{module}.sokbc").write_bytes(bytecode)
            (self.stage2 / f"{module}.sokbc").write_bytes(bytecode)

        driver = b"compiler-driver-bytecode\\n"
        self.stage2_driver.write_bytes(driver)
        self.stage3_driver.write_bytes(driver)

    def tearDown(self) -> None:
        self.temp.cleanup()

    def run_writer(self) -> subprocess.CompletedProcess[str]:
        return subprocess.run(
            [
                sys.executable,
                str(WRITER),
                "--compiler-dir",
                str(self.compiler),
                "--stage1-driver",
                str(self.stage1_driver),
                "--stage2-dir",
                str(self.stage2),
                "--stage2-driver",
                str(self.stage2_driver),
                "--stage3-driver",
                str(self.stage3_driver),
                "--output",
                str(self.output),
            ],
            check=False,
            capture_output=True,
            text=True,
        )

    def test_writes_deterministic_provenance_manifest(self) -> None:
        first = self.run_writer()
        self.assertEqual(first.returncode, 0, first.stderr)
        first_bytes = self.output.read_bytes()
        second = self.run_writer()
        self.assertEqual(second.returncode, 0, second.stderr)
        self.assertEqual(self.output.read_bytes(), first_bytes)

        manifest = json.loads(first_bytes)
        self.assertEqual(manifest["schema_version"], 1)
        self.assertEqual(manifest["bootstrap_kind"], "bytecode-module-rebuild")
        self.assertFalse(manifest["self_hosting"])
        self.assertEqual(manifest["module_count"], len(MODULES))
        self.assertEqual([item["name"] for item in manifest["modules"]], list(MODULES))
        self.assertTrue(all(item["bytecode_identical"] for item in manifest["modules"]))
        expected = hashlib.sha256((self.compiler / "lexer.sok").read_bytes()).hexdigest()
        self.assertEqual(manifest["modules"][0]["source_sha256"], expected)
        self.assertTrue(manifest["driver_chain"]["stage2_stage3_identical"])

    def test_rejects_stage_two_bytecode_mismatch(self) -> None:
        (self.stage2 / "semantic.sokbc").write_bytes(b"different")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stage-2 bytecode differs from stage 1 for semantic", result.stderr)

    def test_rejects_nondeterministic_driver_chain(self) -> None:
        self.stage3_driver.write_bytes(b"different-driver")
        result = self.run_writer()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("repeated bytecode compiler generation is not deterministic", result.stderr)


if __name__ == "__main__":
    unittest.main()
