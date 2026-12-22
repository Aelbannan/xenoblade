"""Shrink-only gate for units marked Matching (tools/coop/complete_unit_gate.py). No build."""

from __future__ import annotations

import unittest

from tools.coop import complete_unit_gate as cg


class CompleteUnitGateTest(unittest.TestCase):
    def test_open_functions_counts_a_missing_score_as_open(self):
        unit = {"functions": [{"name": "done", "fuzzy_match_percent": 100.0},
                              {"name": "near", "fuzzy_match_percent": 99.99},
                              {"name": "absent"}]}
        self.assertEqual(cg.open_functions(unit), ["absent", "near"])

    def test_new_reason_in_a_baselined_unit_is_a_regression(self):
        regress, improve = cg.compare({"u": ["fn:a"]}, {"u": ["fn:a", "data:.data"]})
        self.assertEqual(len(regress), 1)
        self.assertIn("data:.data", regress[0])
        self.assertEqual(improve, [])

    def test_newly_flagged_unfinished_unit_fails(self):
        self.assertEqual(len(cg.compare({}, {"u": ["size"]})[0]), 1)

    def test_ratchet_only_removes(self):
        base = {"u": ["fn:a", "size"], "v": ["fn:b"]}
        self.assertEqual(cg.ratchet(base, {"u": ["size", "fn:new"], "w": ["fn:c"]}), {"u": ["size"]})


if __name__ == "__main__":
    unittest.main()
