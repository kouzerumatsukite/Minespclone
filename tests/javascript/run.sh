#!/usr/bin/env bash
# Run from a scratch tree. Older tests expect to sit beside the web assets
# and write images to the current directory. Newer tests import ../../web.
#
# Usage: bash tests/javascript/run.sh [BASE]
#   BASE is the engine the cross-version and parity tests compare against:
#   - a path to an engine.wasm built from the base commit (what CI passes), or
#   - a git ref whose tree still holds web/engine.wasm (from before Refactor v2 Phase 2), or
#   - nothing: HEAD, which no longer holds web/engine.wasm.
#   With no base engine the tests compare the fresh engine with itself, which cannot
#   catch a renderer change, so REQUIRE_BASE_ENGINE=1 (set in CI) makes that an error.
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/tests/javascript"
ln -s "$PWD/web" "$tmp/web"
ln -s ../../web "$tmp/tests/javascript/web"
cp web/*.{js,wasm,html} tests/javascript/*.js "$tmp/tests/javascript/"
base=${1:-HEAD}
if [ -f "$base" ]; then
  cp "$base" "$tmp/base.wasm"
  echo "Base engine: $base"
elif git cat-file -e "$base:web/engine.wasm" 2>/dev/null; then
  git show "$base:web/engine.wasm" > "$tmp/base.wasm"
  echo "Base engine: web/engine.wasm at $base"
elif [ "${REQUIRE_BASE_ENGINE:-0}" = 1 ]; then
  echo "No base engine.wasm for '$base': build one from the base commit and pass its path." >&2
  exit 1
else
  echo "WARNING: no base engine.wasm for '$base'; cross-version and parity tests compare the engine with itself." >&2
  cp web/engine.wasm "$tmp/base.wasm"
fi
for path in tests/javascript/*.js; do
  echo "Running $path"
  test_file=${path##*/}
  args=()
  case "$test_file" in
    renderlab_night_test.js)
      args=("$tmp/tests/javascript/engine.wasm" "$tmp/base.wasm") ;;
    cross_version_test.js|diagnostic_rgb888_test.js|v60[de]_parity_test.js|visit_rgb_test.js)
      args=("$tmp/base.wasm") ;;
  esac
  (cd "$tmp/tests/javascript" && node "$test_file" "${args[@]}")
done
