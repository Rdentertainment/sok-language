#!/usr/bin/env sh
set -eu

OUTPUT_DIR="${1:-site}"
ROOT_DIR="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"

rm -rf "$OUTPUT_DIR"
mkdir -p "$OUTPUT_DIR"

python -m mkdocs build --strict --config-file "$ROOT_DIR/mkdocs.en.yml" --site-dir "$OUTPUT_DIR/en"
python -m mkdocs build --strict --config-file "$ROOT_DIR/mkdocs.su.yml" --site-dir "$OUTPUT_DIR/su"
cp "$ROOT_DIR/site-root/index.html" "$OUTPUT_DIR/index.html"
cp "$ROOT_DIR/site-root/favicon.svg" "$OUTPUT_DIR/favicon.svg"
cp "$ROOT_DIR/site-root/mark.svg" "$OUTPUT_DIR/mark.svg"
cp "$ROOT_DIR/site-root/og.svg" "$OUTPUT_DIR/og.svg"
cp "$ROOT_DIR/site-root/wordmark.svg" "$OUTPUT_DIR/wordmark.svg"

test -s "$OUTPUT_DIR/index.html"
test -s "$OUTPUT_DIR/en/index.html"
test -s "$OUTPUT_DIR/su/index.html"
test -s "$OUTPUT_DIR/favicon.svg"
test -s "$OUTPUT_DIR/og.svg"
test -s "$OUTPUT_DIR/wordmark.svg"
