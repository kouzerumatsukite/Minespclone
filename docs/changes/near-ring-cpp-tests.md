---
title: C++ tests follow the 11-row Chunk Loading page and Skip Buried
summary: Follow-up to V64cg (Near Ring, Skip Buried): `menu_pages_test` expects the Chunk Loading page's 11 rows with Near Ring and Skip Buried before Back, and `streaming_failure_test` keeps Skip Buried off because it checks that the whole window streams back in. Tests only; `bash tests/cpp/run.sh` passes again.
---
V64cg added two rows to Settings > Engine > Chunk Loading and stopped prefetching buried ground. `tests/ui/run.sh` was
updated in that PR, but `tests/cpp/run.sh` (the second step of the host test job) still checked a 9-row page and
expected every subchunk of the window to come back after a repair.

- `tests/cpp/menu_pages_test.cpp`: 11 rows; Swap Guard, Near Ring, Skip Buried, Back at rows 7..10, the two new rows
  adjust a value.
- `tests/cpp/streaming_failure_test.cpp`: `newWorld()` turns `RES_F_BURIED` off, as `gen_jobs_test` does, since its
  checks count every subchunk of the window as resident.

## Validation
- `bash tests/cpp/run.sh`, `bash tests/ui/run.sh`, `pages_bundles_test.py`, `release_bump.py --dry-run`: pass.
