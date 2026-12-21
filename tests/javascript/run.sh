#!/usr/bin/env bash
# Run from a scratch tree. Older tests expect to sit beside the web assets
# and write images to the current directory. Newer tests import ../../web.
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/tests/javascript"
ln -s "$PWD/web" "$tmp/web"
ln -s ../../web "$tmp/tests/javascript/web"
cp web/*.{js,wasm,html} tests/javascript/*.js "$tmp/tests/javascript/"
base_ref=${1:-HEAD}
if git cat-file -e "$base_ref:web/engine.wasm" 2>/dev/null; then
  git show "$base_ref:web/engine.wasm" > "$tmp/base.wasm"
else
  # Generated WASM is intentionally not committed; use the freshly rebuilt engine.
  cp web/engine.wasm "$tmp/base.wasm"
fi
for path in tests/javascript/*.js; do
  echo "Running $path"
  test_file=${path##*/}
  args=()
  case "$test_file" in
    cross_version_test.js|diagnostic_rgb888_test.js|v60[de]_parity_test.js|visit_rgb_test.js)
      args=("$tmp/base.wasm") ;;
  esac
  (cd "$tmp/tests/javascript" && node "$test_file" "${args[@]}")
done
