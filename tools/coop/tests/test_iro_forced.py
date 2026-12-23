"""Unit tests for iro_forced (no compiler needed)."""
from __future__ import annotations

import unittest

from tools.coop import iro_forced as f


class TestIroForced(unittest.TestCase):
    def test_patched_replaces_only_the_check(self):
        image = b"\x90" * 7 + f.GATE + b"\x11\x22"
        on = f.patched(image, "on")
        self.assertEqual(on, image[:7] + b"\xb0\x01\xc3" + image[10:])
        self.assertEqual(f.patched(image, "off")[7:10], b"\x30\xc0\xc3")

    def test_patched_refuses_a_missing_or_ambiguous_check(self):
        for image in (b"\x90" * 40, f.GATE * 2):
            with self.assertRaises(ValueError):
                f.patched(image, "on")

    def test_judge(self):
        for shape, exact, state in (
            ((32, 23), (43, 21), "off"),  # clearly nearer by shape
            ((0, 0), (5, 0), "off"),      # exact match
            ((0, 2), (7, 111), "on"),     # shape gap too small, exact distance decides
            ((14, 14), (30, 36), "?"),    # less than a fifth
            ((3, 3), (3, 3), "?"),
        ):
            with self.subTest(shape=shape, exact=exact):
                self.assertEqual(f.judge(dict(zip(("on", "off"), shape)), dict(zip(("on", "off"), exact))), state)


if __name__ == "__main__":
    unittest.main()
