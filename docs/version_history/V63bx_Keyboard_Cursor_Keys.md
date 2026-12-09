# V63bx — password cursor keys

**Timestamp:** 2026-12-09 22:42 WITA (UTC+08:00)

## Pages
| Line | abc | 123 | SYM |
|---|---|---|---|
| 0 | SHOW/HIDE | SHOW/HIDE | SHOW/HIDE |
| 1 | qwertyuiop | 1234567890 | `"'*/:<>[\]` |
| 2 | asdfghjkl | @#$%&-+() | `^`{\|}~` |
| 3 | ⇧ zxcvbnm ⌫ | ⇧ _!?.,;= ⌫ | ⇧ ← → del ⌫ |
| 4 | ?123 SPACE BACK DONE | abc SPACE BACK DONE | abc SPACE BACK DONE |

## Editing
`kb::insertAt` (typing, SPACE), `kb::eraseAt(before)` (⌫), `kb::eraseAt(after)` (del), ← → move `wifi_password_cursor` within 0..length.

## Table
`struct Key { x, w, line, kind, index, pages }` (6 B, 36 keys). `pages`: `ON_ABC`, `ON_NUM`, `ON_SYM`.
