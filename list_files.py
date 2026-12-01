
from pathlib import Path

ROOT = Path(".")  # Change this to your project directory

IGNORE_DIRS = {
    ".git",
    "__pycache__",
    "node_modules",
    ".venv",
    "venv",
    "dist",
    "build",
}

def list_files(root: Path):
    files_by_dir = {}

    for path in root.rglob("*"):
        if not path.is_file():
            continue

        relative = path.relative_to(root)

        if any(part in IGNORE_DIRS for part in relative.parts):
            continue

        files_by_dir.setdefault(relative.parent, []).append(path)

    for directory in sorted(files_by_dir):
        print(f"\n[{directory}/]")

        for path in sorted(files_by_dir[directory]):
            size = path.stat().st_size
            print(f"  {path.name:<40} {size:>10,} bytes")

    total = sum(
        len(files) for files in files_by_dir.values()
    )

    print(f"\nTotal files: {total}")


if __name__ == "__main__":
    list_files(ROOT)
