#!/usr/bin/env sh
set -eu

OUTPUT_DIR="${1:-site}"
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"

rm -rf "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"

python -m mkdocs build --strict --config-file "$ROOT_DIR/en/mkdocs.yml" --site-dir "$OUTPUT_DIR/en"
python -m mkdocs build --strict --config-file "$ROOT_DIR/su/mkdocs.yml" --site-dir "$OUTPUT_DIR/su"
cp "$ROOT_DIR/site-root/index.html" "$OUTPUT_DIR/index.html"

test -s "$OUTPUT_DIR/index.html"
test -s "$OUTPUT_DIR/en/index.html"
test -s "$OUTPUT_DIR/su/index.html"
