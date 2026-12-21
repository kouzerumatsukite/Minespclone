#!/usr/bin/env python3
"""Plan and assemble Pages runtime bundles, keeping each build's real provenance."""

import argparse
import hashlib
import json
import re
import shutil
import subprocess
from pathlib import Path
from urllib.request import urlopen
from zipfile import BadZipFile, ZIP_DEFLATED, ZipFile

from paths import VERSION_H

# Existing workflow artifact names, plus the source trees specific to each runtime.
NATIVE = {
    "firmware-nosdk8266": ("platforms/nosdk8266/", "tools/builder_server.py", "tools/paths.py"),
    "firmware-nonos8266": ("platforms/nonos8266/", "platforms/nosdk8266/"),
    "firmware-arduino-esp8266": (),
    "firmware-arduino-esp32": (),
    "firmware-arduino-esp32-core2": (),
    "firmware-nosdk32": ("platforms/nosdk32/", "platforms/nosdk8266/littlefs/"),
}
WASM = {
    "engine-wasm": ("scripts/build-wasm.sh", "engine/"),
    "sim-wasm": ("scripts/build-sim.sh", "desktop/", "web/sim_main.cpp", "tests/ui/mock/"),
    "sim-nosdk-wasm": ("scripts/build_sim_nosdk.sh", "desktop/", "web/sim_main.cpp", "tests/ui/mock/"),
}
FILES = {
    "engine-wasm": ("engine.wasm",),
    "sim-wasm": ("sim.js", "sim.wasm"),
    "sim-nosdk-wasm": ("sim-nosdk.wasm",),
}
FW_STEMS = {
    "firmware-nosdk8266": [f"nosdk_{m}mhz_f{f}" for m in (52, 80, 115, 160, 173, 231, 320) for f in (80, 40, 20)],
    "firmware-nonos8266": [f"nonos_{m}mhz_f{f}" for m in (80, 160) for f in (80, 40, 20)],
    "firmware-arduino-esp8266": [f"arduino_{m}mhz" for m in (80, 160)],
    "firmware-arduino-esp32": [f"esp32_{m}mhz" for m in (80, 160, 240)],
    "firmware-arduino-esp32-core2": [f"esp32_core2_{m}mhz" for m in (80, 160, 240)],
    "firmware-nosdk32": [f"nosdk32_{m}mhz" for m in (80, 160, 240)],
}
GROUPS = tuple(NATIVE) + tuple(WASM)
TAG = re.compile(r"pages-bundles-[0-9]+-[0-9]+")
SHA = re.compile(r"[0-9a-f]{64}")
COMMIT = re.compile(r"[0-9a-f]{40}")
VERSION = re.compile(rb'(?m)^(#define MINESPCLONE_VERSION ")(V[0-9a-z]+)(")')
LIMIT = 160 * 1024 * 1024  # per release bundle; prevents unbounded downloads/extraction


def digest(data):
    return hashlib.sha256(data).hexdigest()


def file_digest(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def matches(path, prefixes):
    return any(path.startswith(p) if p.endswith("/") else path == p for p in prefixes)


def fingerprints():
    src = subprocess.check_output(["git", "ls-files", "-z"]).decode().split("\0")
    common = ("firmware/", "tools/pages_bundles.py")
    # Include each native build recipe, not deploy-only edits or other targets' recipes.
    static = Path(".github/workflows/static.yml").read_bytes()
    out = {}
    for group in GROUPS:
        if group in NATIVE:
            sections = dict(re.findall(rb"(?ms)^  ([a-z0-9-]+):\n(.*?)(?=^  [a-z0-9-]+:\n|\Z)", static))
            recipe = sections[("build-" + group.removeprefix("firmware-")).encode()]
            inputs = (*common, *NATIVE[group])
        else:
            recipe = Path(".github/workflows/build-wasm.yaml").read_bytes()
            inputs = (*common, *WASM[group])
        items = {"recipe": digest(recipe)}
        for path in src:
            if matches(path, inputs):
                data = Path(path).read_bytes()
                if path == VERSION_H:
                    # This ID is generated on every site release. Keep hashing every other byte.
                    data = VERSION.sub(rb'\g<1>BUILD_VERSION\3', data)
                items[path] = digest(data)
        out[group] = digest(json.dumps(items, sort_keys=True).encode())
    return out


def artifact_files(group):
    if group in FILES:
        return set(FILES[group]), set()
    stems = [f"minespclone_{s}" for s in FW_STEMS[group]]
    return {f"{s}.bin" for s in stems}, {f"{s}.zip" for s in stems}


def json_write(path, data):
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def inspect_bundle(path, group, key, dest=None):
    required, optional = artifact_files(group)
    with ZipFile(path) as z:
        entries = z.infolist()
        names = {i.filename for i in entries}
        if (len(entries) != len(names) or not (required | {"bundle.json"}) <= names
                or names - required - optional - {"bundle.json"}
                or sum(i.file_size for i in entries) > LIMIT
                or any(i.file_size == 0 for i in entries)
                or z.getinfo("bundle.json").file_size > 4096):
            raise ValueError("unexpected or missing bundle members")
        meta = json.loads(z.read("bundle.json"))
        if (meta.get("key") != key or meta.get("group") != group
                or not re.fullmatch(r"V[0-9a-z]+", meta.get("version", ""))
                or not COMMIT.fullmatch(meta.get("commit", ""))):
            raise ValueError("bundle provenance mismatch")
        if dest is not None:
            dest.mkdir(parents=True, exist_ok=True)
            for name in names - {"bundle.json"}:
                with z.open(name) as source, (dest / name).open("wb") as target:
                    shutil.copyfileobj(source, target)
        elif z.testzip() is not None:
            raise ValueError("corrupt bundle")
    return meta


def download(url, dst, expected_size):
    with urlopen(url, timeout=30) as source, dst.open("wb") as target:
        remaining = expected_size
        while chunk := source.read(min(1024 * 1024, remaining + 1)):
            remaining -= len(chunk)
            if remaining < 0:
                raise ValueError("bundle exceeds recorded length")
            target.write(chunk)
        if remaining:
            raise ValueError("truncated bundle")


def make_plan(keys, previous, registry, out, force=False):
    out.mkdir(parents=True, exist_ok=True)
    plan = {}
    for group, key in keys.items():
        plan[group] = {"key": key}
        entry = previous.get(group)
        if force or not isinstance(entry, dict) or entry.get("key") != key:
            continue
        tag, sha, size = (entry.get(k) for k in ("tag", "sha256", "size"))
        if (not isinstance(tag, str) or not TAG.fullmatch(tag)
                or not isinstance(sha, str) or not SHA.fullmatch(sha)
                or type(size) is not int or not 0 < size <= LIMIT):
            continue
        dst = out / f"{group}.zip"
        try:
            download(f"{registry}/{tag}/{group}.zip", dst, size)
            if file_digest(dst) != sha:
                raise ValueError("release bundle hash mismatch")
            inspect_bundle(dst, group, key)
        except (OSError, ValueError, BadZipFile, TypeError, AttributeError, RuntimeError, NotImplementedError) as exc:
            dst.unlink(missing_ok=True)
            print(f"{group}: reusable release bundle unavailable ({exc}); rebuild")
        else:
            plan[group].update(tag=tag, sha256=sha, size=size)
    json_write(out / "plan.json", plan)
    return plan


def current_version():
    return VERSION.search(Path(VERSION_H).read_bytes()).group(2).decode()


def assemble(plan, artifacts, fresh, web, tag, commit, site_version):
    if set(plan) != set(GROUPS) or not TAG.fullmatch(tag) or not COMMIT.fullmatch(commit):
        raise ValueError("invalid Pages build plan")
    fresh.mkdir(parents=True, exist_ok=True)
    prebuilt = web / "prebuilt"
    prebuilt.mkdir(parents=True, exist_ok=True)
    catalog = {}
    native = {}
    for group, entry in plan.items():
        key = entry["key"]
        saved = artifacts / "pages-build-plan" / f"{group}.zip"
        if "tag" in entry:
            if saved.stat().st_size != entry["size"] or file_digest(saved) != entry["sha256"]:
                raise ValueError(f"corrupt handoff: {group}")
            archive = saved
            catalog[group] = entry
        else:
            archive = fresh / f"{group}.zip"
            required, optional = artifact_files(group)
            source = artifacts / group
            with ZipFile(archive, "w", ZIP_DEFLATED) as z:
                z.writestr("bundle.json", json.dumps({
                    "group": group, "key": key, "version": site_version, "commit": commit,
                }))
                for name in sorted(required | optional):
                    path = source / name
                    if name in required or path.is_file():
                        z.write(path, name)
            catalog[group] = {"tag": tag, "key": key, "sha256": file_digest(archive), "size": archive.stat().st_size}
        info = inspect_bundle(archive, group, key, prebuilt if group in NATIVE else web)
        print(f"{group}: {'reused' if archive == saved else 'built'} ({info['version']}, {info['commit'][:12]})")
        if group in NATIVE:
            native[group.removeprefix("firmware-").replace("-", "_")] = info
    json_write(prebuilt / "build-bundles.json", {"schema": 1, "groups": catalog})
    return native


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    sub = ap.add_subparsers(dest="command", required=True)
    p = sub.add_parser("plan")
    p.add_argument("--repository", required=True)
    p.add_argument("--output", type=Path, required=True)
    p.add_argument("--github-output", type=Path, required=True)
    p.add_argument("--force", action="store_true")
    p = sub.add_parser("assemble")
    p.add_argument("--artifacts", type=Path, required=True)
    p.add_argument("--fresh", type=Path, required=True)
    p.add_argument("--web", type=Path, default=Path("web"))
    p.add_argument("--tag", required=True)
    p.add_argument("--commit", required=True)
    p.add_argument("--provenance", type=Path, required=True)
    args = ap.parse_args()
    if args.command == "plan":
        if not re.fullmatch(r"[a-zA-Z0-9_.-]+/[a-zA-Z0-9_.-]+", args.repository):
            raise ValueError("invalid GitHub repository")
        owner, repo = args.repository.split("/")
        previous = {}
        if not args.force:
            try:
                url = f"https://{owner.lower()}.github.io/{repo}/web/prebuilt/build-bundles.json"
                with urlopen(url, timeout=10) as response:
                    catalog = json.loads(response.read(65537))
                if catalog.get("schema") == 1 and isinstance(catalog.get("groups"), dict):
                    previous = catalog["groups"]
            except (OSError, ValueError, AttributeError) as exc:
                print(f"No usable Pages bundle catalog ({exc}); bootstrap from source.")
        registry = f"https://github.com/{args.repository}/releases/download"
        plan = make_plan(fingerprints(), previous, registry, args.output, args.force)
        with args.github_output.open("a") as f:
            for group, entry in plan.items():
                rebuild = "tag" not in entry
                result = "build" if rebuild else "reuse"
                print(f"{group}: {result}")
                f.write(f"{group}={str(rebuild).lower()}\n")
    else:
        plan = json.loads((args.artifacts / "pages-build-plan" / "plan.json").read_text())
        info = assemble(plan, args.artifacts, args.fresh, args.web, args.tag, args.commit, current_version())
        json_write(args.provenance, info)


if __name__ == "__main__":
    main()
