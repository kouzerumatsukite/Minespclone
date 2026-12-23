#!/usr/bin/env python3
"""Assign version IDs to merged changelog fragments (docs/changes/*.md).

PRs no longer pick a version number. Each PR adds one fragment file; after the merge,
.github/workflows/version-bump.yml runs this script on main, which for every fragment:
  1. takes the next ID (V63ia -> V63ib ... V63iz -> V63ja), or the fragment's own `version:`,
  2. writes docs/version_history/<ID>_<fragment name>.md (the fragment body),
  3. puts a summary entry on top of docs/CHANGELOG.md with a WITA timestamp,
  4. bumps MINESPCLONE_VERSION in the firmware version header,
  5. updates the Last updated / Version lines of docs/DEVELOPMENT.md,
  6. replaces the placeholder VNEXT everywhere in the tree with the new ID,
  7. deletes the fragment.

Usage (repo root):
  python3 tools/release_bump.py            apply (what the workflow runs)
  python3 tools/release_bump.py --dry-run  print what would happen, change nothing
  python3 tools/release_bump.py --check    validate fragments only (tests/ui/run.sh, PR check)
  python3 tools/release_bump.py --now "2026-12-17 18:30"   fixed WITA time (tests)

Fragment format (docs/changes/README.md has the full text):
  ---
  title: Grey Settings in the ordinary menu
  summary: One or two lines for CHANGELOG.md.
  version: V64a            (optional; only to start a new series)
  ---
  Markdown body = the version_history note.
"""
import datetime
import os
import re
import subprocess
import sys

if __package__:
    from .paths import ROOT, VERSION_H
else:
    from paths import ROOT, VERSION_H

CHANGES = "docs/changes"
CHANGELOG = "docs/CHANGELOG.md"
DEVELOPMENT = "docs/DEVELOPMENT.md"
HISTORY = "docs/version_history"
PLACEHOLDER = "VNEXT"
WITA = datetime.timezone(datetime.timedelta(hours=8))
VERSION_RE = re.compile(r"^V(\d+)([a-z]*)$")
NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.-]*\.md$")
# Files that talk about the placeholder itself, and trees that never hold it.
PLACEHOLDER_SKIP_FILES = {"tools/release_bump.py", "docs/changes/README.md", "AGENTS.md", "docs/MAP.md", "docs/MAP-TREE.md",
                          "tools/gen_code_map.py", "web/docs_index.json",
                          "CLAUDE.md", "tests/cpp/release_bump_test.sh", ".github/workflows/version-bump.yml"}
# .github: the workflow's token may not push changes to workflow files, so a placeholder there failed every
# bump push from PR 63 on ("refusing to allow a GitHub App to create or update workflow ... without `workflows`
# permission"). Write a real ID or plain words in workflow files instead.
# Archived research evidence must keep original bytes and Git blob hashes.
PLACEHOLDER_SKIP_DIRS = {".git", ".github", "node_modules", "build", "out", "research-archive"}
TEXT_EXT = {".h", ".hpp", ".c", ".cpp", ".ino", ".js", ".mjs", ".html", ".css", ".md", ".py", ".sh",
            ".bat", ".txt", ".json", ".yml", ".yaml", ".ld", ".s", ".S"}


def p(rel):
    return os.path.join(ROOT, rel)


def read(rel):
    with open(p(rel), encoding="utf-8", newline="") as f:
        return f.read()


def write(rel, text):
    with open(p(rel), "w", encoding="utf-8", newline="") as f:
        f.write(text)


def next_version(v):
    """V63hz -> V63ia, V63z -> V63aa, V64 -> V64a."""
    m = VERSION_RE.match(v)
    if not m:
        raise ValueError("not a version ID: %r" % v)
    num, suf = m.group(1), m.group(2)
    if not suf:
        return "V%sa" % num
    digits = [ord(c) - 97 for c in suf]
    i = len(digits) - 1
    while i >= 0:
        if digits[i] < 25:
            digits[i] += 1
            break
        digits[i] = 0
        i -= 1
    if i < 0:
        digits.insert(0, 0)
    return "V%s%s" % (num, "".join(chr(97 + d) for d in digits))


def current_version():
    m = re.search(r'#define MINESPCLONE_VERSION "(V[0-9a-z]+)"', read(VERSION_H))
    if not m:
        raise SystemExit("[bump] MINESPCLONE_VERSION not found in " + VERSION_H)
    return m.group(1)


def parse_fragment(rel):
    text = read(rel).replace("\r\n", "\n")
    errors = []
    if not text.startswith("---\n"):
        return None, ["%s: must start with a '---' header block" % rel]
    end = text.find("\n---\n", 4)
    if end < 0:
        return None, ["%s: header block has no closing '---'" % rel]
    meta = {}
    for line in text[4:end].split("\n"):
        if not line.strip():
            continue
        if ":" not in line:
            errors.append("%s: header line without 'key:': %r" % (rel, line))
            continue
        k, v = line.split(":", 1)
        meta[k.strip().lower()] = v.strip()
    body = text[end + 5:].strip("\n")
    for key in ("title", "summary"):
        if not meta.get(key):
            errors.append("%s: missing '%s:'" % (rel, key))
    unknown = set(meta) - {"title", "summary", "version"}
    if unknown:
        errors.append("%s: unknown header keys %s" % (rel, ", ".join(sorted(unknown))))
    if meta.get("version") and not VERSION_RE.match(meta["version"]):
        errors.append("%s: version %r is not like V64a" % (rel, meta["version"]))
    if not body:
        errors.append("%s: empty body (it becomes the version_history note)" % rel)
    if not NAME_RE.match(os.path.basename(rel)):
        errors.append("%s: file name: letters, digits, '-', '_' and '.' only" % rel)
    return {"path": rel, "title": meta.get("title", ""), "summary": meta.get("summary", ""),
            "version": meta.get("version", ""), "body": body}, errors


def fragment_paths():
    d = p(CHANGES)
    if not os.path.isdir(d):
        return []
    return [CHANGES + "/" + n for n in os.listdir(d) if n.endswith(".md") and n != "README.md"]


def added_time(rel):
    """Commit time that added the fragment (merge order); file name breaks ties."""
    try:
        out = subprocess.run(["git", "log", "--diff-filter=A", "--format=%ct", "-1", "--", rel],
                             cwd=ROOT, capture_output=True, text=True, check=True).stdout.strip()
        return int(out or 0)
    except (OSError, subprocess.CalledProcessError, ValueError):
        return 0


def replace_placeholder(new_version, dry):
    changed = []
    for dirpath, dirnames, filenames in os.walk(ROOT):
        dirnames[:] = [d for d in dirnames if d not in PLACEHOLDER_SKIP_DIRS]
        for n in filenames:
            full = os.path.join(dirpath, n)
            rel = os.path.relpath(full, ROOT).replace(os.sep, "/")
            if rel in PLACEHOLDER_SKIP_FILES or rel.startswith(CHANGES + "/"):
                continue
            if os.path.splitext(n)[1] not in TEXT_EXT:
                continue
            try:
                text = read(rel)
            except (UnicodeDecodeError, OSError):
                continue
            if PLACEHOLDER in text:
                changed.append(rel)
                if not dry:
                    write(rel, text.replace(PLACEHOLDER, new_version))
    return changed


def apply(frag, old, new, stamp, dry):
    title = frag["title"].replace(PLACEHOLDER, new)
    summary = frag["summary"].replace(PLACEHOLDER, new)
    stem = os.path.splitext(os.path.basename(frag["path"]))[0]
    note_rel = "%s/%s_%s.md" % (HISTORY, new, stem)
    note_name = os.path.basename(note_rel)
    body = frag["body"].replace(PLACEHOLDER, new)
    note = "# %s — %s\n\n**Timestamp:** %s WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)\n\n%s\n" % (
        new, title, stamp, body)
    entry = "# %s — %s\n**Timestamp:** %s WITA (UTC+08:00)\n%s\nDetails: [%s](version_history/%s)\n\n" % (
        new, title, stamp, summary, note_name, note_name)

    vh = read(VERSION_H)
    vh2 = vh.replace('#define MINESPCLONE_VERSION "%s"' % old, '#define MINESPCLONE_VERSION "%s"' % new, 1)

    dev = read(DEVELOPMENT)
    dev2 = re.sub(r"(- \*\*Last updated:\*\* )[^\n]*", lambda m: m.group(1) + stamp + " WITA (UTC+08:00)", dev, count=1)
    head = "- **Version:** **%s** (" % old
    if head in dev2:
        dev2 = dev2.replace(head, "- **Version:** **%s** (%s + %s; %s: " % (new, old, title, old), 1)
    else:
        dev2 = re.sub(r"(- \*\*Version:\*\* )\*\*V[0-9a-z]+\*\*",
                      lambda m: "%s**%s** (%s + %s)" % (m.group(1), new, old, title), dev2, count=1)

    print("[bump] %s -> %s: %s (%s)" % (old, new, title, frag["path"]))
    print("[bump]   note %s, changelog entry, %s, %s" % (note_rel, VERSION_H, DEVELOPMENT))
    if dry:
        return
    if os.path.exists(p(note_rel)):
        raise SystemExit("[bump] %s already exists" % note_rel)
    write(note_rel, note)
    write(CHANGELOG, entry + read(CHANGELOG))
    write(VERSION_H, vh2)
    write(DEVELOPMENT, dev2)
    os.remove(p(frag["path"]))


def main(argv):
    dry = "--dry-run" in argv
    check = "--check" in argv
    now = None
    if "--now" in argv:
        now = argv[argv.index("--now") + 1]
    frags, errors = [], []
    for rel in fragment_paths():
        f, e = parse_fragment(rel)
        errors += e
        if f:
            frags.append(f)
    if errors:
        for e in errors:
            print("[bump] " + e)
        return 1
    if check:
        print("[bump] %d changelog fragment(s) OK" % len(frags))
        return 0
    if not frags:
        print("[bump] no fragments in %s, nothing to do" % CHANGES)
        return 0
    frags.sort(key=lambda f: (added_time(f["path"]), f["path"]))
    stamp = now or datetime.datetime.now(WITA).strftime("%Y-%m-%d %H:%M")
    version = current_version()
    assigned = []
    for f in frags:
        new = f["version"] or next_version(version)
        apply(f, version, new, stamp, dry)
        assigned.append(new)
        version = new
    touched = replace_placeholder(version, dry)
    if touched:
        print("[bump] %s -> %s in %s" % (PLACEHOLDER, version, ", ".join(touched)))
    print("[bump] version now %s" % version)
    out = os.environ.get("GITHUB_OUTPUT")
    if out and not dry:
        with open(out, "a") as fh:
            fh.write("version=%s\nassigned=%s\n" % (version, " ".join(assigned)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
