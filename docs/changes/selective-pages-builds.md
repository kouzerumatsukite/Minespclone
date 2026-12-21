---
title: Reuse unchanged firmware and WASM when deploying Pages
summary: HTML, CSS and docs changes can deploy without recompiling firmware or browser runtimes; Pages verifies durable CI bundles and preserves their original build versions.
---
The Pages workflow still runs after automatic version assignment. It pins a single source revision, then checks the input fingerprint of each of the six firmware and three WASM targets. If the deployed catalog points to a matching GitHub Release bundle and its length, SHA-256, archive contents, and build metadata verify, the compiler job is skipped. Changed or missing targets build from source. A failed build blocks deployment rather than silently publishing stale binaries.

The first deployment seeds the bundle catalog. After that, a Render Lab HTML or CSS edit and its automatic version bump can reuse all nine bundles. Shared engine source changes rebuild all dependent targets. Native and WASM recipe changes rebuild affected targets. Keep the input lists in `tools/pages_bundles.py` current when moving build inputs. The generated version define is excluded from those fingerprints, but other changes to the version header are not. If needed, dispatch the Pages workflow on main with **force_rebuild** to rebuild every bundle (for example after a runner/toolchain refresh).

New bundles are attached to a versioned Pages CI prerelease, not left only in expiring Actions storage. For a web-only deploy there is no new bundle release. Each firmware manifest entry records its actual compiled version and source commit, and the merged ESP32 emulator entries also identify the source build supplying the bootloader. The top-level manifest version and commit identify the Pages site. Deleting an old bundle is safe for the currently served site, but any affected target will rebuild on the next deploy.

The PR NoSDK IRAM check keeps its existing job name but avoids installing the toolchain or compiling when its inputs did not change. The main host/JS parity checks are unchanged.

## Validation
- Local workflow lint and planner/assembly tests: HTML-only reuse, target-specific changes, forced rebuild, missing/corrupt bundle fallback, and mixed-version Pages contents.
- GitHub Release publication and the first production Pages deployment are verified only after merge.
