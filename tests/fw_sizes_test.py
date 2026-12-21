"""Regression checks for the nosdk8266 IRAM size check (fails only past 32,768 B)."""
import unittest

from tools.fw_sizes import compare, iram_used, sections


class FirmwareSizesTest(unittest.TestCase):
    def setUp(self):
        self.before = sections("""app.elf  :
section          size         addr
.text           28756   1074790400
.irom0.text    364748   1075904512
.data            1036   1073643520
.bss            12472   1073644560
.comment           72            0
Total          407084
""")

    def test_only_full_iram_fails(self):
        self.assertNotIn(".comment", self.before)
        # Growth over the baseline is reported but passes; only a build past 32,768 B fails.
        for section, delta, fails in [(".text", 1, False), (".text", 32768 - 28756, False),
                                      (".text", 32768 - 28756 + 1, True), (".text", -1, False),
                                      (".text", 0, False), (".irom0.text", 1, False),
                                      (".data", 1, False), (".bss", 1, False)]:
            with self.subTest(section=section, delta=delta):
                current = self.before[section].copy()
                current["size"] += delta
                report, overflow = compare(self.before, {**self.before, section: current})
                self.assertEqual(overflow, fails)
                self.assertIn(f"| {section} |", report)
                self.assertIn("| IRAM free (of 32768) |", report)

    def test_additional_iram_section_counts_padding(self):
        after = self.before | sections(".extra 4 1074819168")
        self.assertEqual(iram_used(after), 28772)
        self.assertFalse(compare(self.before, after)[1])
        last = self.before | sections(".extra 4 1074823164")
        self.assertEqual(iram_used(last), 32768)
        self.assertFalse(compare(self.before, last)[1])

    def test_invalid_report_cannot_pass_as_a_reduction(self):
        for output in ("", ".text 100 1075904512"):
            with self.assertRaises(ValueError):
                compare(self.before, sections(output))
