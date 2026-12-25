#!/usr/bin/env python3
"""Generate SOK compiler module interfaces from top-level function declarations."""
from __future__ import annotations
import argparse
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
COMPILER = ROOT / "compiler"
OUTPUT = COMPILER / "module_interfaces.sok"
FUNCTION = re.compile(r"^fungsi\s+([^\s(]+)\s*\(", re.MULTILINE)
MODULES = ("lexer", "parser", "semantic", "verifier", "bytecode", "native", "sokbc_binary", "sokbc_serialize", "sokbc_pipeline", "pipeline")

def discover() -> dict[str, list[str]]:
    interfaces: dict[str, list[str]] = {}
    for module in MODULES:
        source = (COMPILER / f"{module}.sok").read_text(encoding="utf-8")
        names = FUNCTION.findall(source)
        if len(names) != len(set(names)):
            raise SystemExit(f"duplicate top-level function in compiler/{module}.sok")
        interfaces[module] = names
    interfaces["module_interfaces"] = ["module_exports"]
    return interfaces

def render(interfaces: dict[str, list[str]]) -> str:
    lines = [
        "# GENERATED FILE — do not edit by hand.",
        "# Regenerate with: python tools/generate_compiler_interfaces.py",
        "# Top-level functions are the current implicit module export contract.",
        "",
        "fungsi module_exports(ngaran) {",
    ]
    for module, names in interfaces.items():
        values = ", ".join(f'"{name}"' for name in names)
        lines.append(f'    mun ngaran == "{module}" {{ balikeun [{values}] }}')
    lines.extend(["    balikeun []", "}",""])
    return "\n".join(lines)

def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    expected = render(discover())
    if args.check:
        actual = OUTPUT.read_text(encoding="utf-8") if OUTPUT.exists() else ""
        if actual != expected:
            print("compiler/module_interfaces.sok is stale; regenerate it")
            return 1
        print("compiler module interfaces are up to date")
        return 0
    OUTPUT.write_text(expected, encoding="utf-8")
    print("generated compiler/module_interfaces.sok")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
