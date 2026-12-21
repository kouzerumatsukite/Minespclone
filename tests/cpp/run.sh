#!/usr/bin/env bash
# Run the standalone programs. tests/ui/run.sh runs the others with their
# required display variants, mock headers, sanitizers and compiler flags.
set -euo pipefail
cd "$(dirname "$0")/../.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for src in tests/cpp/*.cpp; do
  if grep -Fq " $src " tests/ui/run.sh; then continue; fi
  echo "Running $src"
  # Several programs erase ./saves. Give each its own working directory.
  dir="$tmp/$(basename "$src" .cpp)"
  mkdir "$dir"
  g++ -std=gnu++17 -O1 -I. -Iexamples/oled_2bit_test "$src" -o "$dir/test" -lm
  args=()
  if [[ $src == tests/cpp/sky_clouds_bench.cpp ]]; then args=("$dir"); fi
  (cd "$dir" && ./test "${args[@]}" >test.log 2>&1) || { cat "$dir/test.log"; exit 1; }
  if [[ $src == tests/cpp/subchunk_kinds_survey.cpp ]]; then
    (cd "$dir" && ./test inline8-check >>test.log 2>&1) || { cat "$dir/test.log"; exit 1; }
    (cd "$dir" && ./test surface-check >>test.log 2>&1) || { cat "$dir/test.log"; exit 1; }
  fi
  tail -1 "$dir/test.log"
done
bash tests/cpp/release_bump_test.sh
