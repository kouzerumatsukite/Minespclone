import re
from pathlib import Path

html = Path("scene.js").read_text(encoding="utf-8")

patterns = [
    r'<script\b[^>]*>',
    r'<link\b[^>]*>',
    r'<img\b[^>]*>',
    r'<iframe\b[^>]*>',
    r'fetch\s*\([^)]*\)',
    r'WebAssembly\.[\w]+',
]

for pattern in patterns:
    print(f"\n--- {pattern} ---")
    for match in re.finditer(pattern, html, re.I):
        print(match.group(0))