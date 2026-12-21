#!/usr/bin/env python3
"""Package the Acode plugin with plugin.json at the ZIP root."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

ROOT = Path(__file__).resolve().parents[1]
PLUGIN = ROOT / "acode-plugin"
OUTPUT = ROOT / "dist" / "sok-language-acode.zip"
FILES = ("plugin.json", "main.js", "README.md")

OUTPUT.parent.mkdir(parents=True, exist_ok=True)
with ZipFile(OUTPUT, "w", ZIP_DEFLATED) as archive:
    for name in FILES:
        path = PLUGIN / name
        if not path.is_file():
            raise SystemExit(f"missing Acode plugin file: {path}")
        archive.write(path, arcname=name)
print(OUTPUT)
