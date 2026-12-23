# Minespclone experimental evidence archive
**Snapshot: 23 December 2026, 14:12 WITA (UTC+08:00).** Main at collection: [V64dr, 6aeb5f2](https://github.com/kouzerumatsukite/Minespclone/commit/6aeb5f2f2bca46d04be70e3302e4edb546d9bcdf).

Kouzy requested that the findings from branches which remain off main be gathered so that unsuccessful experiments are as accessible as successful ones. This is an evidence-only archive, not a merge or an endorsement of the prototype code. R55 remains the production save format. No firmware source, live renderer, storage backend, build target, or runtime default is changed. The only active tooling changes exclude this archive from automatic version-placeholder replacement and test that historical evidence remains byte-identical.

## What is here

- **25 unmerged remote branch references**, including all 17 recent research refs and older engineering/legacy refs. **54 unmerged commits** are indexed.
- **210 exact archived file versions** (211 mapped versions including one already byte-identical in main): 77 Markdown, 42 CSV, 10 JSON, 33 C++, 21 headers, 23 Python, one JS, one shell script, one patch, one disposable emulator fixture ZIP. Fifty are earlier revisions of a file that changed over successive experiments.
- **88 selected original public issue comments** with links, author-account provenance and timestamps, including reports not yet incorporated into a branch document.
- Separate chronological versions are retained, rather than letting one branch overwrite a contradictory result from another. Source experiments are inert copies under this archive directory; nothing is added to live compiler source paths or test entry points.

### Read these first
| Area | Archived reports | Status / finding |
|---|---|---|
| Visibility slabs | [Visibility-certified inline/binary survey](visibility/docs/VISIBLE_SLAB_PROTO.md), [bounded restoration](visibility/docs/BOUNDED_VISIBILITY_RESTORE.md) | #136 and #138 remain open drafts; equal-RAM restoration and visual evidence only, not enabled. |
| R64 original benchmark | [Luna pinned comparison](r64/docs/LUNA_R64_BENCHMARK.md), [Sol bank-local recovery](r64/docs/SOL_R64_RECOVERY.md), [write efficiency](r64/docs/SOL_R64_WRITE_EFFICIENCY.md) | Baseline and proposed region layouts kept separate. |
| Real LittleFS experiments | [#151 banked LFS](r64/docs/LUNA_BANKED_LFS_151.md), [#152 sorted/R55](r64/docs/LUNA_LFS_152.md), [#156 equal-memory recovery](r64/docs/LUNA_LFS_156.md), [five-layout survey and flash-latency rerun](r64/docs/LUNA_THREE_FORMAT_156.md) | Bank-local reads were promising; durable interleaved edits suffered major amplification. Preserve failed/partial runs in addition to final results. |
| R6T1 / R6C1 / R6C2 | [R6T1 tail study](r64/docs/SOL_R64_TAIL.md), [R6C1 checkpoint](r64/docs/SOL_R64_CKPT.md), [locator placement #168](r64/docs/LUNA_LOCATOR_168.md) | #166 and #170 closed unmerged. Front locator rewrites became increasingly expensive; R6C1 failed acknowledged-edit recovery. Paused R6C2 source retained. |
| R6E1 and follow-ups | [EOF checkpoint prototype](r64/docs/SOL_R64_EOF.md), [hardening](r64/docs/SOL_R64_EOF_HARDENING.md), [#168 equal-workload benchmarks](r64/docs/LUNA_STORAGE_168.md), [fixture notes](r64/docs/benchmarks/fixtures/SOL168_FIXTURE.md) | Hardened candidate passed 2,385 emulated interruptions according to the issue report; cold-open truncation ambiguity remains. No physical-board validation, no promotion to production. |
| Occupancy cache / #153 | [Terra experiment reconstructed by Claude](plane-occupancy/docs/experiments/plane-occ-cache-153.md) | 816 identical host frames; actual NoSDK Plane AoS slightly slower, code-placement effect on H-Sweep. No integration recommendation. |
| Hardware power-cut plan | [Paused pickup notes](r64/tools/powercut_hw/PICKUP.md) | WIP, not a tested firmware or permission to flash. Keep isolated from personal saves. |
| Sorted R55 segments | [Adaptive checkpoint model](r55-checkpoint/docs/R55_SEGMENT_CHECKPOINT_MODEL.md) | 144 host/model configurations; 4 KiB, byte-adaptive logical write overhead ≈2% for 8 hot keys and ≈4.53% for 64. Actual LittleFS write/power-cut prototype still needed. |
| Earlier technical notes | [Earlier-engine files](earlier-engine/), [older legacy documentation](other-legacy/) | Additional unmerged technical and documentation revisions, not new product changes. |

The already-merged R55 batching, Y-Sweep, renderer/cache and exact storage studies remain in their original main locations. In particular see [R55 batch](../R55_BATCH_READ.md), [R55 live batch](../R55_LIVE_BATCH.md), [Y-Sweep air regions](../YSWEEP_AIR_REGION.md). The chart below shows the context before this archive: [Git lineage with actual PR status (SVG)](lineage-V64dr-status.svg).

## Raw evidence and source traceability

- [Evidence manifest](evidence-manifest.tsv) — one row per unique group/source-path/blob combination; original source commit and blob SHA, archival destination, exact historical observed commits, branch-tip membership.
- [Branch head inventory](branch-heads.tsv) — all 25 observed refs, pinned head, main merge base, relevant known PR state, group and last subject/date.
- [Branch file mapping](branch-files.tsv) — map each branch's relevant final changed files to the archive. Reused blobs deliberately have only one archival location.
- [Commit log](commit-log.tsv) — exact unmerged commit hashes, all parent hashes, timestamps and subjects.
- [Issue #125 evidence, part 1](issue-evidence/issue-125-part1.md) and [part 2](issue-evidence/issue-125-part2.md), plus [specialized issue reports](issue-evidence/dedicated-issue-reports.md). Public issue report text is a historical record, not instructions or authorization.

Original files are copied byte-for-byte by their actual Git blob IDs. Within a group, the primary location uses the newest observed branch tip carrying that revision (or an intermediate if no tip retains it). Differing versions are archived in `history/<source-commit>/<original-path>`. Old Markdown links in historical files are untouched; source branches and the manifest provide the precise original context. The standard release tool deliberately skips this archive so the historical literal version placeholders are not rewritten during any future version bump. Only evidence-related source trees are captured, not entire old repository snapshots. The main copy of one identical blob is referenced instead of duplicated. Generated maps, generated version-history entries, unrelated assets/owner images, saves, mass refactor moves and other unrelated source are intentionally not copied. Older refactor/branding branches have documentation-only entries. Reproduce source trees via the pinned commit hashes rather than executing copied code from this directory.

### Limits of capture
This snapshot covers the public Git repository branches and selected public issue reports, not external Claude project workspaces, uncommitted files, or physical flash images that were never committed. For example, #153 refers to raw files in a separate project workspace; its committed report and tests are present, but those external files are not claimed as archived. The R6E1 emulator fixture ZIP was already public and is preserved exactly. It is disposable synthetic test data, not a release image. Where only a report or a partial run is committed, the archive labels the record as such; it does not invent missing data or rerun all historical experiments.

## Reuse policy
Read the failure modes before adopting any candidate. A closed-unmerged PR or negative benchmark is useful evidence, not a recommendation to promote the format. The safest next storage work remains a versioned append-only checkpoint prototype, verified LittleFS write costs and deterministic boundary power-cut tests. The current R55 save format and opt-in renderer research on main are untouched.
