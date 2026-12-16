#!/usr/bin/env python3
"""Bundle web/simulator.html + CSS + JS + WASM into a single self-contained HTML file.

The resulting HTML runs offline from file:// or inside sandboxed previews without
needing an HTTP server to fetch sim.wasm or external stylesheets.

Usage:
    python3 tools/package_simulator_html.py
    python3 tools/package_simulator_html.py -o dist/minespclone-simulator.html
    python3 tools/package_simulator_html.py --nosdk -o dist/minespclone-sim-nosdk.html
"""

import argparse
import base64
import os
import re
import sys


def main() -> int:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    web_dir = os.path.join(repo_root, "web")

    parser = argparse.ArgumentParser(
        description="Package web/simulator.html into a single self-contained HTML file."
    )
    parser.add_argument(
        "-o",
        "--output",
        default=os.path.join(web_dir, "simulator-standalone.html"),
        help="Output HTML path (default: web/simulator-standalone.html)",
    )
    parser.add_argument(
        "--nosdk",
        action="store_true",
        help="Bundle sim-nosdk.js + sim-nosdk.wasm instead of Emscripten sim.js + sim.wasm",
    )
    parser.add_argument(
        "--title",
        default=None,
        help="Optional custom <title> for the packaged HTML",
    )
    args = parser.parse_args()

    js_name = "sim-nosdk.js" if args.nosdk else "sim.js"
    wasm_name = "sim-nosdk.wasm" if args.nosdk else "sim.wasm"

    required = [
        ("simulator.html", os.path.join(web_dir, "simulator.html")),
        ("theme.css", os.path.join(web_dir, "theme.css")),
        ("simulator.css", os.path.join(web_dir, "simulator.css")),
        (js_name, os.path.join(web_dir, js_name)),
        (wasm_name, os.path.join(web_dir, wasm_name)),
    ]
    missing = [name for name, path in required if not os.path.isfile(path)]
    if missing:
        print(f"error: missing required files in web/: {', '.join(missing)}", file=sys.stderr)
        if args.nosdk:
            print("hint: build the WASI simulator first with: bash build_sim_nosdk.sh", file=sys.stderr)
        else:
            print("hint: build the Emscripten simulator first with: bash build-sim.sh", file=sys.stderr)
        return 1

    html = open(os.path.join(web_dir, "simulator.html"), "r", encoding="utf-8").read()
    theme_css = open(os.path.join(web_dir, "theme.css"), "r", encoding="utf-8").read()
    sim_css = open(os.path.join(web_dir, "simulator.css"), "r", encoding="utf-8").read()
    sim_js = open(os.path.join(web_dir, js_name), "r", encoding="utf-8").read()
    wasm_b64 = base64.b64encode(
        open(os.path.join(web_dir, wasm_name), "rb").read()
    ).decode("ascii")

    # Prevent literal </script> inside bundled JS from prematurely closing the tag.
    sim_js_safe = sim_js.replace("</script>", "<\\/script>")

    if args.title:
        html = re.sub(r"<title>.*?</title>", f"<title>{args.title}</title>", html, count=1, flags=re.S)

    # Inline theme.css and simulator.css in place of <link> tags.
    html = re.sub(
        r'<link\s+rel="stylesheet"\s+href="theme\.css"\s*>\s*<link\s+rel="stylesheet"\s+href="simulator\.css"\s*>',
        lambda _: f"<style>\n{theme_css}\n{sim_css}\n</style>",
        html,
        count=1,
    )

    # Replace relative sibling-page nav links with a standalone label.
    mode_label = "Standalone · WASI nosdk" if args.nosdk else "Standalone · Offline Bundle"
    html = re.sub(
        r"<nav>.*?</nav>",
        f'<nav><span class="muted">{mode_label}</span></nav>',
        html,
        count=1,
        flags=re.S,
    )

    # Inject embedded WASM payload and simulator runtime right before the main <script>.
    bundle_scripts = (
        f'<script>window.__MINESPCLONE_WASM_B64__ = "{wasm_b64}"; window.__MINESPCLONE_NOSDK__ = {"true" if args.nosdk else "false"};</script>\n'
        f"<script>\n{sim_js_safe}\n</script>\n"
        "<script>"
    )
    marker = "<script>"
    idx = html.find(marker)
    if idx < 0:
        print("error: could not locate <script> block in web/simulator.html", file=sys.stderr)
        return 1
    html = html[:idx] + bundle_scripts + html[idx + len(marker):]

    out_path = os.path.abspath(args.output)
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(html)

    size_kb = os.path.getsize(out_path) / 1024.0
    print(f"Packaged {out_path} ({size_kb:.1f} KiB, runtime={js_name}, wasm={wasm_name})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
