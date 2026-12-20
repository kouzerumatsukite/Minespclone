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
git show "${1:-HEAD}:web/engine.wasm" > "$tmp/base.wasm"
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
