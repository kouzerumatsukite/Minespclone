# V63df — /files handler test fixtures back in git

- **Timestamp:** 2026-12-10 15:49 WITA (UTC+08:00)
- **Cause:** `.gitignore` `*.r55` matched `tests/files/fixtures/w0/*.r55`; checkouts lacked them, so `handlers_test` read a 48 B file at offset 100.
- **Fix:** `.gitignore` negation for the fixtures; fixtures restored; clear failure message in `handlers_test.cpp`.
- **Validation:** source ✅ · host tests ✅ · firmware compile ⬜ · hardware ⬜.
