#!/usr/bin/env python3
"""Write a deterministic provenance manifest for a SOK bytecode bootstrap run."""

from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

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


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler-dir", type=Path, required=True)
    parser.add_argument("--stage1-driver", type=Path, required=True)
    parser.add_argument("--stage2-dir", type=Path, required=True)
    parser.add_argument("--stage2-driver", type=Path, required=True)
    parser.add_argument("--stage3-driver", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    modules = []
    for name in MODULES:
        source = args.compiler_dir / f"{name}.sok"
        stage1 = (
            args.stage1_driver
            if name == "compile_native"
            else args.compiler_dir / f"{name}.sokbc"
        )
        stage2 = args.stage2_dir / f"{name}.sokbc"

        for artifact in (source, stage1, stage2):
            if not artifact.is_file():
                parser.error(f"required bootstrap artifact is missing: {artifact}")

        source_hash = sha256(source)
        stage1_hash = sha256(stage1)
        stage2_hash = sha256(stage2)
        if stage1_hash != stage2_hash:
            parser.error(f"stage-2 bytecode differs from stage 1 for {name}")

        modules.append(
            {
                "name": name,
                "source_sha256": source_hash,
                "stage1_bytecode_sha256": stage1_hash,
                "stage2_bytecode_sha256": stage2_hash,
                "bytecode_identical": True,
            }
        )

    stage2_driver_hash = sha256(args.stage2_driver)
    stage3_driver_hash = sha256(args.stage3_driver)
    if stage2_driver_hash != sha256(args.stage2_dir / "compile_native.sokbc"):
        parser.error("stage-2 compiler driver does not match its module artifact")
    if stage2_driver_hash != stage3_driver_hash:
        parser.error("repeated bytecode compiler generation is not deterministic")

    manifest = {
        "schema_version": 1,
        "bootstrap_kind": "bytecode-module-rebuild",
        "self_hosting": False,
        "stage1_compiler": "native-host",
        "stage2_compiler": "SOK-bytecode-driver",
        "module_count": len(modules),
        "modules": modules,
        "driver_chain": {
            "stage1_sha256": sha256(args.stage1_driver),
            "stage2_sha256": stage2_driver_hash,
            "stage3_sha256": stage3_driver_hash,
            "stage2_stage3_identical": True,
        },
        "runtime_boundary": [
            "native VM",
            "bytecode codec",
            "runtime services",
            "native stage-1 artifact production",
        ],
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    print(f"bootstrap manifest written: {args.output}")
    print(f"verified {len(modules)} compiler modules; stage-1/stage-2 bytecode identical")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
