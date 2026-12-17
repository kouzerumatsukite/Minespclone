#!/usr/bin/env python3
"""Generate web/docs_index.json listing every Markdown (.md) file in the repository."""

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SKIP_DIRS = {".git", ".builder_cache", "node_modules", "build", "__pycache__"}
GROUP_ORDER = {
    "Root": 0,
    "docs": 1,
    "nosdk8266": 2,
    "nonos8266": 3,
    "desktop": 4,
    "web": 5,
    "tools": 6,
    "examples": 7,
    "docs/version_history": 99,
}


def extract_title(md_path: Path) -> str:
    try:
        with md_path.open("r", encoding="utf-8", errors="replace") as f:
            for _ in range(25):
                line = f.readline()
                if not line:
                    break
                s = line.strip()
                if s.startswith("# "):
                    return s[2:].strip()
    except Exception:
        pass
    return md_path.stem


def main():
    items = []
    for p in sorted(ROOT.rglob("*.md")):
        rel = p.relative_to(ROOT)
        if any(part in SKIP_DIRS for part in rel.parts):
            continue
        rel_str = rel.as_posix()
        parent = rel.parent.as_posix()
        group = "Root" if parent == "." else parent
        items.append({
            "path": rel_str,
            "name": rel.name,
            "title": extract_title(p),
            "group": group,
        })

    items.sort(key=lambda x: (GROUP_ORDER.get(x["group"], 50), x["group"].lower(), x["path"].lower()))
    out = ROOT / "web" / "docs_index.json"
    out.write_text(json.dumps({"count": len(items), "docs": items}, indent=1) + "\n", encoding="utf-8")
    print(f"Wrote {len(items)} docs to {out}")


if __name__ == "__main__":
    main()
