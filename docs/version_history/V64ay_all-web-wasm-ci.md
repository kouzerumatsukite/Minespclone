# V64ay — Build all web WebAssembly targets in CI

**Timestamp:** 2026-12-21 02:12 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

The reusable WebAssembly workflow builds and smoke-tests all three runtimes.
It can run directly on relevant pull requests or on demand. Pages invokes
the same workflow, downloads its artifacts from that run, and checks that
all five required runtime files are present before packaging.

Tracked binaries remain available for local previews; deployment no longer
uses the checked-in copies. The WASI JavaScript host is source, not a compiler
output, and continues to ship from the repository.

## Validation
- Workflow syntax and build dependencies checked.
