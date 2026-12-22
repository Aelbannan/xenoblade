from __future__ import annotations

import json
import unittest

from tools.coop.json_layout import dump_like


class DumpLikeTest(unittest.TestCase):
    def test_keeps_layout_and_final_newline(self):
        data = {"targets": [{"symbol": "__sinit_\\A_cpp", "note": "\u2014"}]}
        compact = json.dumps(data, ensure_ascii=False)
        indented = json.dumps(data, indent=2, ensure_ascii=False)
        for raw in (compact, compact + "\n", indented, indented + "\n"):
            self.assertEqual(dump_like(raw, data), raw)


if __name__ == "__main__":
    unittest.main()
