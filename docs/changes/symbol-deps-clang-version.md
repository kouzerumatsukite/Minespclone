---
title: MAP-TREE.md rebuild uses clang headers matching libclang
summary: The merge workflow's MAP-TREE.md step failed on V64df because the runner's clang 21 headers don't parse with libclang 18; symbol_deps.py now picks the clang headers of libclang's own major version, and the workflow installs that clang when missing.
---
On the V64df merge, `python3 tools/symbol_deps.py tree` stopped in the version-bump workflow with 20 errors such as "function-like macro '__INT32_C' is not defined" in `/usr/lib/llvm-21/lib/clang/21/include/stdint.h`. The pip `libclang` wheel (18.1.1) has no compiler headers, and the tool borrowed them from the runner's default clang 21. The step is `continue-on-error`, so the bump went through, and `docs/MAP.md` still points at the correct lines of the committed `docs/MAP-TREE.md`. That tree only stays current while each PR commits it.

- `tools/symbol_deps.py` now reads libclang's major version and uses the resource headers of `clang-<major>` (or `/usr/lib/llvm-<major>`). If none is installed, it warns and uses the first clang it finds.
- `.github/workflows/version-bump.yml` installs `clang-<major>` when it is missing before running the tree step.

## Validation
- `python3 tests/symbol_deps/symbol_deps_test.py`: PASS (libclang 18 with `/usr/lib/llvm-18/lib/clang/18`)
- firmware: unchanged
