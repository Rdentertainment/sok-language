#!/usr/bin/env python3
"""Write a deterministic provenance manifest for the multi-generation SOK compiler bootstrap."""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import platform
import shlex
import subprocess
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


def tool_version(command: str) -> str:
    try:
        result = subprocess.run(
            [*shlex.split(command), "--version"],
            check=False,
            capture_output=True,
            text=True,
            timeout=10,
        )
    except (OSError, subprocess.TimeoutExpired):
        return "unavailable"
    output = (result.stdout or result.stderr).strip()
    return output.splitlines()[0] if output else "unavailable"


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler-dir", type=Path, required=True)
    parser.add_argument("--runtime-binary", type=Path, required=True)
    parser.add_argument("--source-commit", required=True)
    parser.add_argument("--stage1-driver", type=Path, required=True)
    parser.add_argument("--stage2-dir", type=Path, required=True)
    parser.add_argument("--stage3-dir", type=Path, required=True)
    parser.add_argument("--stage4-dir", type=Path, required=True)
    parser.add_argument("--stage5-dir", type=Path, required=True)
    parser.add_argument("--stage6-dir", type=Path, required=True)
    parser.add_argument("--stage2-driver", type=Path, required=True)
    parser.add_argument("--stage3-driver", type=Path, required=True)
    parser.add_argument("--stage4-driver", type=Path, required=True)
    parser.add_argument("--stage5-driver", type=Path, required=True)
    parser.add_argument("--stage6-driver", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    if len(args.source_commit) != 40 or any(
        character not in "0123456789abcdef" for character in args.source_commit.lower()
    ):
        parser.error("--source-commit must be a full 40-character Git commit SHA")

    if not args.runtime_binary.is_file():
        parser.error(f"native runtime binary does not exist: {args.runtime_binary}")

    modules = []
    for name in MODULES:
        source = args.compiler_dir / f"{name}.sok"
        stage1 = (
            args.stage1_driver
            if name == "compile_native"
            else args.compiler_dir / f"{name}.sokbc"
        )
        stages = {
            "stage2": args.stage2_dir / f"{name}.sokbc",
            "stage3": args.stage3_dir / f"{name}.sokbc",
            "stage4": args.stage4_dir / f"{name}.sokbc",
            "stage5": args.stage5_dir / f"{name}.sokbc",
            "stage6": args.stage6_dir / f"{name}.sokbc",
        }
        artifacts = [source, stage1, *stages.values()]
        for artifact in artifacts:
            if not artifact.is_file():
                parser.error(f"required bootstrap artifact is missing: {artifact}")

        hashes = {
            "source_sha256": sha256(source),
            "stage1_bytecode_sha256": sha256(stage1),
            "stage2_bytecode_sha256": sha256(stages["stage2"]),
            "stage3_bytecode_sha256": sha256(stages["stage3"]),
            "stage4_bytecode_sha256": sha256(stages["stage4"]),
            "stage5_bytecode_sha256": sha256(stages["stage5"]),
            "stage6_bytecode_sha256": sha256(stages["stage6"]),
        }
        if hashes["stage1_bytecode_sha256"] != hashes["stage2_bytecode_sha256"]:
            parser.error(f"stage-2 bytecode differs from stage 1 for {name}")
        if hashes["stage2_bytecode_sha256"] != hashes["stage3_bytecode_sha256"]:
            parser.error(f"stage-3 bytecode differs from stage 2 for {name}")
        if hashes["stage3_bytecode_sha256"] != hashes["stage4_bytecode_sha256"]:
            parser.error(f"stage-4 bytecode differs from stage 3 for {name}")
        if hashes["stage4_bytecode_sha256"] != hashes["stage5_bytecode_sha256"]:
            parser.error(f"stage-5 bytecode differs from stage 4 for {name}")
        if hashes["stage5_bytecode_sha256"] != hashes["stage6_bytecode_sha256"]:
            parser.error(f"stage-6 bytecode differs from stage 5 for {name}")

        modules.append({"name": name, **hashes, "fixed_point_verified": True})

    driver_paths = {
        "stage2": args.stage2_driver,
        "stage3": args.stage3_driver,
        "stage4": args.stage4_driver,
        "stage5": args.stage5_driver,
        "stage6": args.stage6_driver,
    }
    driver_hashes = {name: sha256(path) for name, path in driver_paths.items()}
    for stage, path in driver_paths.items():
        if driver_hashes[stage] != sha256(
            {"stage2": args.stage2_dir, "stage3": args.stage3_dir, "stage4": args.stage4_dir, "stage5": args.stage5_dir, "stage6": args.stage6_dir}[stage]
            / "compile_native.sokbc"
        ):
            parser.error(f"{stage} driver does not match its compiler-tree module artifact")
    if len(set(driver_hashes.values())) != 1:
        parser.error("compiler driver changed across stage-2 through stage-6 rebuilds")

    manifest = {
        "schema_version": 6,
        "bootstrap_kind": "sok-compiler-fixed-point-rebuild",
        "source_commit": args.source_commit,
        "runtime": {
            "kind": "native-C11-execution-substrate",
            "binary_sha256": sha256(args.runtime_binary),
        },
        "toolchain": {
            "python_version": platform.python_version(),
            "python_implementation": platform.python_implementation(),
            "platform": platform.platform(),
            "c_compiler_command": os.environ.get("CC", "cc"),
            "c_compiler_version": tool_version(os.environ.get("CC", "cc")),
            "make_version": tool_version("make"),
        },
        "bytecode_format_version": 1,
        "self_hosting": True,
        "self_hosting_scope": (
            "SOK-written compiler self-hosts its complete nine-file source tree within "
            "the owner-approved frozen bootstrap subset; native C11 VM/codec remain "
            "the trusted execution substrate; no full language-parity or self-hosted-runtime claim."
        ),
        "gate_b1_status": "passed",
        "gate_b1_verified_on": "2026-12-23",
        "gate_b1_conformance_inventory": "tests/conformance/bootstrap_compiler_subset.json",
        "compiler_fixed_point_verified": True,
        "stage1_compiler": "native-host-seed",
        "stage2_compiler": "SOK-bytecode-driver with stage-1 modules",
        "stage3_compiler": "SOK-bytecode-driver with stage-2 modules",
        "stage4_compiler": "SOK-bytecode-driver with stage-3 modules",
        "stage5_compiler": "SOK-bytecode-driver with stage-4 modules",
        "stage6_compiler": "SOK-bytecode-driver with stage-5 modules",
        "module_count": len(modules),
        "modules": modules,
        "driver_chain": {
            "stage1_seed_sha256": sha256(args.stage1_driver),
            "stage2_sha256": driver_hashes["stage2"],
            "stage3_sha256": driver_hashes["stage3"],
            "stage4_sha256": driver_hashes["stage4"],
            "stage5_sha256": driver_hashes["stage5"],
            "stage6_sha256": driver_hashes["stage6"],
            "stage2_stage3_stage4_stage5_stage6_identical": True,
        },
        "runtime_boundary": [
            "native VM executes the SOK-written compiler",
            "native bytecode decoder and encoder",
            "native runtime services",
            "native stage-1 seed artifact production only",
        ],
        "release_gate_status": (
            "Gate B1 passed for the owner-approved frozen bootstrap compiler subset; "
            "SOK 1.0 remains NO-GO until the normative SPECIFICATION.md audit "
            "and final release-candidate gates pass"
        ),
    }
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n",
        encoding="utf-8",
    )
    print(f"bootstrap manifest written: {args.output}")
    print(
        f"verified {len(modules)} compiler modules across stages 1–6; "
        "stage-2 through stage-6 outputs are byte-identical"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
