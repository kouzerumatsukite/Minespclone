# R6E1 hardening (#168)

Continues Sol's R6E1 (`f4621ef`, fixture `67c1d5f`) on a new branch. The format does not change, Sol's branch is untouched. Evidence level: host file API only (level 2). No espemu LittleFS run or hardware.

## Why

Testers and Claude's review of the R6C1 prototype (PR #170, superseded by this work) found these classes of problems: a read error treated as a torn tail, a silently dropped corrupted last edit, and gaps in the verifier. R6E1 has no salvage scan, so it never mistook an unreadable file for a torn one and never dropped a damaged complete frame; every probe below confirms that. Its suite was thin, so the hardening adds the tests and two small code fixes.

## Code changes (tools/sol_r64_eof.h)

- `append()` trims a torn suffix only when the file is **longer** than the last valid end. A shorter file is treated as damage and the append fails without touching the file (before: truncate on any size mismatch).
- `compact()` of a file that was never created returns **true** and creates nothing, like R55 (before: false). If only a `.bak` exists it still returns false, because that state needs an append or read to recover.
- Fail-closed behavior is unchanged: any damaged transaction in the validated window refuses the whole region, there is no salvage.

## New suite: tools/claude_r64_eof_suite.cpp

`g++ -std=c++17 -O2 tools/claude_r64_eof_suite.cpp -o r6e1-suite && ./r6e1-suite NEW_EMPTY_DIRECTORY` runs 17,283 cases, about 30 s.

- Every byte of the last transaction flipped (4 patterns) and every byte of whole images flipped (2 patterns) for 3, 31, 32 and 33 edits: 0 wrong and 0 old-value answers. 7,616 of 12,552 whole-image flips refused the region, the rest were in superseded bytes before the last checkpoint that no read touched.
- Read or seek error at every ordinal, transient and persistent, during append, read and compaction, on 3, 31 and 33 edit images: a failed append never changes the file, nothing acknowledged is lost, a read error is never answered with a stale value.
- A failed write, sync or rename at every call of a 70-edit script that crosses two checkpoints. A failed sync drops the bytes written since the last good sync (lossy-sync model). A fault that fires must be reported, an acknowledged edit must survive, and the retry goes through the same store object, so stale in-memory state is caught.
- Byte prefixes of edits around checkpoints, then a *different, shorter* edit, then the identical retry, and a check that the torn suffix is gone (bounded open).
- Every byte prefix of the 256-key checkpoint transaction (about 1.5 KB), with the same shorter-edit and retry follow-up.
- Compaction faults at every write, sync, rename and remove: the old contents survive, a fired fault is reported, a good compaction opens by validating one transaction.
- Forged checkpoints with valid checksums: unsorted entries, offset past the checkpoint, offset inside the prefix, duplicate key. All refused, never a wrong answer.
- A store opened earlier must not extend a file that shrank behind it.
- A 500-edit random run with cold reopens and compaction, and the missing-file `compact()`.

## Does the suite catch planted faults?

The 33 planted faults of the verifier check (`/mnt/project-files/r64-verifier-check/r6e1/emut.py`) were run against this suite: **15 killed** (the original suite caught 9). Killed: lost edit, append and compaction ignoring a failed sync, payload checksum off, tail fail-closed off, tail block off, checkpoint order unchecked, no truncation of the torn tail, checkpoint omitting key 255, no periodic checkpoint, compaction dropping a key or missing its closing checkpoint, air read as absent, backward footer window too small, stale in-memory state after a failure. A further mutant, truncating on any size mismatch, is also killed.

18 survive. They remove checks that other checks already cover (footer magic and digest, footer and checkpoint bounds, header reserved bytes, record magic and length, sequence continuity, checkpoint link, replay bound, final consistency, key-self check, offset bound, period check, entry-count and length bounds). The verifier's own probes found no input where they matter either. They were not proven equivalent.

## Not covered

Real power loss, LittleFS block counts, physical flash, heap on a device, a medium that persists later bytes before earlier ones, multi-bit corruption beyond two flips per byte. Availability: one flipped byte in the replay window or footer refuses the whole region.
