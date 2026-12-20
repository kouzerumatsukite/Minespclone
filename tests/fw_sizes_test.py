"""Regression checks for the nosdk8266 IRAM limit."""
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

    def test_only_iram_growth_fails(self):
        self.assertNotIn(".comment", self.before)
        for section, delta, fails in [(".text", 1, True), (".text", -1, False),
                                      (".text", 0, False), (".irom0.text", 1, False),
                                      (".data", 1, False), (".bss", 1, False)]:
            with self.subTest(section=section, delta=delta):
                current = self.before[section].copy()
                current["size"] += delta
                report, grew = compare(self.before, {**self.before, section: current})
                self.assertEqual(grew, fails)
                self.assertIn(f"| {section} |", report)

    def test_additional_iram_section_counts_padding(self):
        after = self.before | sections(".extra 4 1074819168")
        self.assertEqual(iram_used(after), 28772)
        self.assertTrue(compare(self.before, after)[1])

    def test_invalid_report_cannot_pass_as_a_reduction(self):
        for output in ("", ".text 100 1075904512"):
            with self.assertRaises(ValueError):
                compare(self.before, sections(output))
