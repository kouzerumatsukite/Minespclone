#!/usr/bin/env bash

ROOT="$(cd "$(dirname "$0")/.." && pwd)"

for ppm in "$ROOT"/tools/preview/*.ppm; do
    [ -f "$ppm" ] || continue
    magick "$ppm" "${ppm%.ppm}.png"
done
