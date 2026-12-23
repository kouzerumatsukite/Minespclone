#!/usr/bin/env bash
# Host test for tools/release_bump.py: runs it on a scratch copy of the files it touches.
#   bash tests/cpp/release_bump_test.sh
set -euo pipefail
cd "$(dirname "$0")/../.."
SRC=$(pwd)
VERSION_H=$(python3 tools/paths.py)
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
fail() { echo "[release_bump_test] FAIL: $*"; exit 1; }

python3 - "$SRC" <<'PY'
import sys; sys.path.insert(0, sys.argv[1] + "/tools")
from release_bump import next_version as n
cases = {"V63ia": "V63ib", "V63hz": "V63ia", "V63z": "V63aa", "V63zz": "V63aaa", "V64": "V64a", "V64a": "V64b", "V63azz": "V63baa"}
for a, b in cases.items():
    assert n(a) == b, (a, n(a), b)
print("[release_bump_test] next_version ok")
PY

setup() {
  rm -rf "$T/r"; mkdir -p "$T/r/tools" "$T/r/docs/changes" "$T/r/docs/version_history" "$T/r/${VERSION_H%/*}" "$T/r/web"
  cp "$SRC/tools/release_bump.py" "$SRC/tools/paths.py" "$T/r/tools/"
  cp "$SRC/docs/changes/README.md" "$T/r/docs/changes/"
  printf '#ifndef MINESPCLONE_VERSION\n#define MINESPCLONE_VERSION "V63ia"\n#endif\n' > "$T/r/$VERSION_H"
  printf '# DEVELOPMENT\n\n- **Last updated:** 2026-12-17 18:12 WITA (UTC+08:00)\n- **Version:** **V63ia** (V63hz + grey; V63hz: pages)\n- **Hardware:** x\n' > "$T/r/docs/DEVELOPMENT.md"
  printf '# V63ia — Grey\n**Timestamp:** t\nold\n\n' > "$T/r/docs/CHANGELOG.md"
  printf '// VNEXT: new thing\n<script src="a.js?v=VNEXT"></script>\n' > "$T/r/web/page.html"
  mkdir -p "$T/r/docs/research-archive/visibility/history"
  printf 'Historical evidence: literal VNEXT, do not rewrite.\n' > "$T/r/docs/research-archive/visibility/history/prior.md"
  cp "$T/r/docs/research-archive/visibility/history/prior.md" "$T/archive-original.md"

}
frag() { printf -- '---\ntitle: %s\nsummary: %s\n%s---\nBody of %s, VNEXT here.\n' "$2" "sum $2" "${3:-}" "$2" > "$T/r/docs/changes/$1.md"; }

# One fragment
setup; frag one "First change"
python3 "$T/r/tools/release_bump.py" --check >/dev/null || fail "check rejected a good fragment"
python3 "$T/r/tools/release_bump.py" --now "2026-12-17 18:30" >/dev/null
grep -q '"V63ib"' "$T/r/$VERSION_H" || fail "version not bumped"
head -1 "$T/r/docs/CHANGELOG.md" | grep -q '^# V63ib — First change$' || fail "changelog head"
grep -q '^\*\*Timestamp:\*\* 2026-12-17 18:30 WITA (UTC+08:00)$' "$T/r/docs/CHANGELOG.md" || fail "changelog time"
grep -q 'Details: \[V63ib_one.md\](version_history/V63ib_one.md)' "$T/r/docs/CHANGELOG.md" || fail "details link"
grep -q 'Body of First change, V63ib here.' "$T/r/docs/version_history/V63ib_one.md" || fail "note body"
grep -q '^- \*\*Version:\*\* \*\*V63ib\*\* (V63ia + First change; V63ia: V63hz + grey; V63hz: pages)$' "$T/r/docs/DEVELOPMENT.md" || fail "DEVELOPMENT version line: $(grep Version "$T/r/docs/DEVELOPMENT.md")"
grep -q 'Last updated:\*\* 2026-12-17 18:30 WITA' "$T/r/docs/DEVELOPMENT.md" || fail "last updated"
grep -q 'V63ib: new thing' "$T/r/web/page.html" && grep -q 'a.js?v=V63ib' "$T/r/web/page.html" || fail "placeholder"
[ ! -e "$T/r/docs/changes/one.md" ] || fail "fragment not removed"
[ -e "$T/r/docs/changes/README.md" ] || fail "README removed"
grep -q VNEXT "$T/r/docs/changes/README.md" || fail "README placeholder text replaced"
cmp -s "$T/archive-original.md" "$T/r/docs/research-archive/visibility/history/prior.md" || fail "archived evidence was rewritten"
python3 "$T/r/tools/release_bump.py" | grep -q "nothing to do" || fail "second run not a no-op"
echo "[release_bump_test] one fragment ok"

# Two fragments in one push, the second starting a new series
setup; frag a-first "Alpha"; frag b-second "Beta" $'version: V64a\n'
python3 "$T/r/tools/release_bump.py" --now "2026-12-18 09:00" >/dev/null
grep -q '"V64a"' "$T/r/$VERSION_H" || fail "two: version"
[ -e "$T/r/docs/version_history/V63ib_a-first.md" ] && [ -e "$T/r/docs/version_history/V64a_b-second.md" ] || fail "two: notes"
head -1 "$T/r/docs/CHANGELOG.md" | grep -q '^# V64a — Beta' || fail "two: newest on top"
grep -q '^- \*\*Version:\*\* \*\*V64a\*\* (V63ib + Beta; V63ib: V63ia + Alpha; V63ia:' "$T/r/docs/DEVELOPMENT.md" || fail "two: chain"
grep -q 'a.js?v=V64a' "$T/r/web/page.html" || fail "two: placeholder gets the last ID"
echo "[release_bump_test] two fragments ok"

# Bad fragments are rejected and nothing changes
setup; printf 'title: no header\n' > "$T/r/docs/changes/bad.md"
if python3 "$T/r/tools/release_bump.py" --check >/dev/null; then fail "missing header accepted"; fi
setup; printf -- '---\ntitle: x\nversion: 64a\n---\nbody\n' > "$T/r/docs/changes/bad.md"
out=$(python3 "$T/r/tools/release_bump.py" || true)
echo "$out" | grep -q "missing 'summary:'" && echo "$out" | grep -q "is not like V64a" || fail "bad fields: $out"
grep -q '"V63ia"' "$T/r/$VERSION_H" || fail "bad fragment still bumped"
echo "[release_bump_test] bad fragments rejected"
echo "[release_bump_test] PASS"
