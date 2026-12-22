---
title: Symbol dependency explorer and MAP-TREE.md
summary: `tools/symbol_deps.py` indexes functions and globals from Clang's AST for one real build (device, Render Lab or desktop) and answers what a symbol uses and what uses it; `docs/MAP-TREE.md` lists calls, globals and callers per function, and `docs/MAP.md` points to its lines as (Tn). Fixture test passes; firmware unchanged.
---
First step of engine experiment 2 (`docs/ENGINE_EXPERIMENTS_DRAFT.md`, section 2). `tools/symbol_deps.py` parses one build configuration with libclang's Python bindings, using that build's own flags: `device` (`tools/ui_capture.sh`, the whole device app on the host Arduino mock), `wasm` (`scripts/build-wasm.sh`, Render Lab) or `native` (desktop smoke). Symbols are keyed by Clang's USR with their qualified name and definition, so overloads, statics and shadowed locals stay apart. Edges are calls, global reads and writes, address taken and macros. Calls through pointers and template-dependent calls are reported unresolved, and `#if` branches that the build doesn't take are reported as skipped ranges.

- `python3 tools/symbol_deps.py query INDEX NAME --uses|--used-by --depth N [--globals]` answers one symbol.
- `python3 tools/symbol_deps.py tree` writes `docs/MAP-TREE.md`: one line per function and global of the device and Render Lab builds, with what it calls, the globals it reads and writes, and its callers.
- `tools/gen_code_map.py` adds `(Tn)` after each symbol in `docs/MAP.md`, the line of that symbol in `docs/MAP-TREE.md`.
- The version-bump workflow regenerates `docs/MAP-TREE.md` before `docs/MAP.md` on merge (`pip install libclang`; if that step fails, the old tree stays and the bump goes on).

## Validation
- `python3 tests/symbol_deps/symbol_deps_test.py`: PASS (fixture with overloads, shadowed locals, a shared global, a function-pointer call and a compile-time switch; `worldGetVoxel` callers in the Render Lab build match a text search). Skips without libclang.
- `device`, `wasm` and `native` configurations parse with 0 errors (1,588 / 677 / 510 function bodies).
- firmware: unchanged
