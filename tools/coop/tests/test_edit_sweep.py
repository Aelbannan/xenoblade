"""Unit tests for edit_sweep (no compiler needed)."""
from __future__ import annotations

import unittest

from tools.coop import edit_sweep as sweep

FUNCTION = """void cf::CThing::step(int kind) {
    int count = mCount;
    if (kind != 0) {
        reset();
        const Elem* from = &mElems[count];
        Elem* to = find(kind);
        for (u32 i = 0; i < 4; i++) {
            to[i] = from[i];
        }
    }
}"""
SOURCE = f"""void step(int kind);
// void cf::CThing::step( in a comment
{FUNCTION}

int plain(int a) {{
    return a;
}}
"""


class TestEditSweep(unittest.TestCase):
    def by_label(self, *kinds: str) -> dict[str, str]:
        return dict(sweep.edits(FUNCTION, list(kinds)))

    def test_symbols(self):
        self.assertEqual(sweep.class_and_name("step__Q22cf6CThingFi"), ("CThing", "step"))
        self.assertEqual(sweep.class_and_name("__dt__6CThingFv"), ("CThing", "~CThing"))
        self.assertEqual(sweep.class_and_name("plain"), (None, "plain"))

    def test_find_function(self):
        begin, end = sweep.find_function(SOURCE, "step__Q22cf6CThingFi")
        self.assertEqual(SOURCE[begin:end], FUNCTION)
        begin, end = sweep.find_function(SOURCE, "plain")
        self.assertEqual(SOURCE[begin:end], "int plain(int a) {\n    return a;\n}")
        self.assertIsNone(sweep.find_function(SOURCE, "gone__6CThingFv"))
        self.assertIsNone(sweep.find_function(SOURCE + SOURCE, "plain"))

    def test_lift(self):
        texts = self.by_label("lift")
        lifted = texts["lift Elem* to@5"]
        self.assertIn("{\n    Elem* to;\n    int count = mCount;\n", lifted)
        self.assertIn("\n        to = find(kind);\n", lifted)
        self.assertIn("for (i = 0; i < 4", texts["lift loop u32 i"])

    def test_block_lifts_a_group(self):
        text = self.by_label("block")["block own@2 from,to"]
        self.assertIn("if (kind != 0) {\n        const Elem* from;\n        Elem* to;\n        reset();\n", text)
        self.assertIn("\n        from = &mElems[count];\n", text)

    def test_long(self):
        texts = self.by_label("long")
        self.assertIn("    s32 count = mCount;", texts["long count@1"])
        self.assertTrue(all("step(int kind)" in text for text in texts.values()))

    def test_type_const_inline(self):
        self.assertIn("for (u16 i = 0", self.by_label("type")["type u32->u16 i@6"])
        self.assertIn("        Elem* from =", self.by_label("const")["const Elem* from"])
        self.assertIn("    const int count = mCount;", self.by_label("const")["const const int count"])
        written = FUNCTION.replace("reset();", "count++;")
        self.assertNotIn("const const int count", dict(sweep.edits(written, ["const"])))
        self.assertIn("to[i] = (&mElems[count])[i];", self.by_label("inline")["inline from@4"])


if __name__ == "__main__":
    unittest.main()
