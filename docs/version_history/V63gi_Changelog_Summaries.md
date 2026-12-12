# V63gi — Changelog: summaries only
**Timestamp:** 2026-12-12 17:59 WITA (UTC+08:00)
Owner's request: the changelog holds summaries; the details are in each version's own file, linked from the entry.
- 78 entries (V63ax–V63br and V63ef–V63gh) whose full text was already in their `docs/version_history/` file are now a heading, the timestamp, one summary line and a `Details:` link. Nine summaries cut mid-sentence were rewritten by hand; V63gc got one.
- 75 entries whose version file differs from the changelog text were left as they are (trimming them could lose details); entries that already had a link were not touched.
- Checks: all 254 headings kept in order; 217 Details links, every target exists; the release timestamp index at the end unchanged. `docs/CHANGELOG.md` 375,692 B → about 272 KB.
- `docs/DEVELOPMENT.md` records the rule (summary + link for every new entry).
- No firmware change except the version string.
- Validation: docs; host tests `tests/ui/run.sh` rc=0.
