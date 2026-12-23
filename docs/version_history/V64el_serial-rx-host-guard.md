# V64el — GPIO3 serial-RX restore only on real Xtensa hardware

**Timestamp:** 2026-12-24 05:54 WITA (UTC+08:00), merge time (assigned by tools/release_bump.py)

PR 186 fixed USB serial input on the board but its raw register write ran on the host and crashed the simulator and host tests.
