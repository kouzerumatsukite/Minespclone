import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import pages_bundles as bundles


class PagesBundleTest(unittest.TestCase):
    def test_plan_falls_back_for_missing_or_corrupt_release(self):
        group = "engine-wasm"
        key = "a" * 64
        tag = "pages-bundles-1-1"
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            original = d / "original.zip"
            with ZipFile(original, "w") as z:
                z.writestr("bundle.json", json.dumps({"group": group, "key": key, "commit": "1" * 40, "version": "V64be"}))
                z.writestr("engine.wasm", b"wasm-test")
            entry = {"key": key, "tag": tag, "sha256": bundles.file_digest(original), "size": original.stat().st_size}
            previous = {group: entry}
            out = d / "plan"

            def download(url, dst, size):
                self.assertEqual(url, f"https://example.test/{tag}/{group}.zip")
                self.assertEqual(size, entry["size"])
                dst.write_bytes(original.read_bytes())

            with patch.object(bundles, "download", side_effect=download) as request:
                self.assertEqual(bundles.make_plan({group: key}, previous, "https://example.test", out), previous)
                request.assert_called_once()
            for cause in (FileNotFoundError(), lambda _u, dst, _s: dst.write_bytes(b"bad")):
                with patch.object(bundles, "download", side_effect=cause):
                    self.assertEqual(bundles.make_plan({group: key}, previous, "https://example.test", out), {group: {"key": key}})
                    self.assertFalse((out / f"{group}.zip").exists())
            with patch.object(bundles, "download") as request:
                bundles.make_plan({group: "b" * 64}, previous, "", out)
                bundles.make_plan({group: key}, previous, "", out, force=True)
                request.assert_not_called()

    def test_mixed_assembly_preserves_native_version_and_wasm(self):
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            artifacts = d / "artifacts"
            prior = artifacts / "pages-build-plan"
            prior.mkdir(parents=True)
            web = d / "web"
            web.mkdir()
            plan = {g: {"key": f"{i:064x}"} for i, g in enumerate(bundles.GROUPS)}
            for g in bundles.GROUPS:
                source = artifacts / g
                source.mkdir()
                for filename in bundles.artifact_files(g)[0]:
                    (source / filename).write_bytes(filename.encode())
            before = bundles.assemble(plan, artifacts, d / "release-1", web, "pages-bundles-1-1", "1" * 40, "V64be")
            self.assertEqual(before["nosdk32"]["version"], "V64be")
            catalog = json.loads((web / "prebuilt/build-bundles.json").read_text())["groups"]
            for g in plan:
                if g != "firmware-arduino-esp32-core2":
                    plan[g] = catalog[g]
                    (d / f"release-1/{g}.zip").rename(prior / f"{g}.zip")
            after = bundles.assemble(plan, artifacts, d / "release-2", web, "pages-bundles-2-1", "2" * 40, "V64bf")
            self.assertEqual(after["nosdk32"]["version"], "V64be")
            self.assertEqual(after["arduino_esp32_core2"]["version"], "V64bf")
            self.assertEqual(after["arduino_esp32_core2"]["commit"], "2" * 40)
            self.assertEqual((web / "engine.wasm").read_bytes(), b"engine.wasm")
            self.assertEqual([p.name for p in (d / "release-2").iterdir()], ["firmware-arduino-esp32-core2.zip"])

    def test_bundle_rejects_unexpected_archive_member(self):
        with tempfile.TemporaryDirectory() as d:
            archive = Path(d) / "invalid.zip"
            with ZipFile(archive, "w") as z:
                z.writestr("../outside.txt", b"unchecked")
                z.writestr("engine.wasm", b"wasm")
                z.writestr("bundle.json", b"{}")
            with self.assertRaises(ValueError):
                bundles.inspect_bundle(archive, "engine-wasm", "a" * 64, Path(d) / "unpack")
            self.assertFalse((Path(d) / "outside.txt").exists())

    def test_build_input_fingerprints_ignore_html_and_generated_version(self):
        with tempfile.TemporaryDirectory() as d:
            repo = Path(d)
            fixture = {
                ".github/workflows/static.yml": (ROOT / ".github/workflows/static.yml").read_text(),
                ".github/workflows/build-wasm.yaml": (ROOT / ".github/workflows/build-wasm.yaml").read_text(),
                "tools/pages_bundles.py": (ROOT / "tools/pages_bundles.py").read_text(),
                bundles.VERSION_H: '#define MINESPCLONE_VERSION "V64be"\n',
                "web/renderlab.html": "hello",
                "web/sim_main.cpp": "sim",
                "firmware/minespclone/src/core/engine.h": "shared",
                "platforms/nosdk32/source.c": "native",
            }
            for name, value in fixture.items():
                dest = repo / name
                dest.parent.mkdir(parents=True, exist_ok=True)
                dest.write_text(value)
            subprocess.run(["git", "init", "-q", d], check=True)
            subprocess.run(["git", "-C", d, "add", "."], check=True)
            caller = [sys.executable, "-c", "import json, pages_bundles as b; print(json.dumps(b.fingerprints()))"]
            env = {**os.environ, "PYTHONPATH": str(ROOT / "tools")}
            keys = lambda: json.loads(subprocess.check_output(caller, cwd=repo, env=env, text=True))
            original = keys()
            (repo / "web/renderlab.html").write_text("changed HTML")
            (repo / bundles.VERSION_H).write_text('#define MINESPCLONE_VERSION "V64bf"\n')
            self.assertEqual(keys(), original)
            catalog = {g: {"key": k, "tag": "pages-bundles-1-1", "size": 12, "sha256": "a" * 64}
                       for g, k in original.items()}
            with patch.object(bundles, "download"), patch.object(bundles, "file_digest", return_value="a" * 64), patch.object(bundles, "inspect_bundle"):
                self.assertEqual(bundles.make_plan(keys(), catalog, "https://example.test", repo / "reuse"), catalog)
            (repo / "platforms/nosdk32/source.c").write_text("changed native")
            variant = keys()
            self.assertEqual({k for k in original if original[k] != variant[k]}, {"firmware-nosdk32"})
            (repo / "web/sim_main.cpp").write_text("changed simulator")
            sim = keys()
            self.assertEqual({k for k in variant if variant[k] != sim[k]}, {"sim-wasm", "sim-nosdk-wasm"})
            (repo / "firmware/minespclone/src/core/engine.h").write_text("changed shared engine")
            changed = keys()
            self.assertTrue(all(changed[k] != sim[k] for k in sim))
