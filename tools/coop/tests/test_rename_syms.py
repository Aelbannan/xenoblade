"""Regression: tools/coop/faithful/rename_syms.py must keep targets.json valid JSON
when a new name contains a backslash (e.g. __sinit_\\CTagProcessor_cpp)."""

from __future__ import annotations

import importlib.util
import json
import os
import tempfile
import unittest
from pathlib import Path

_spec = importlib.util.spec_from_file_location(
    "rename_syms", Path(__file__).resolve().parents[1] / "faithful" / "rename_syms.py")
rename_syms = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(rename_syms)


class RenameSymsTest(unittest.TestCase):
    def test_backslash_name_roundtrips(self):
        data = {"targets": [{"symbol": "sinit_8012BA00"}, {"symbol": "other"}]}
        n = rename_syms.rename_targets(data, [("sinit_8012BA00", "__sinit_\\CTagProcessor_cpp")])
        self.assertEqual(n, 1)
        text = json.dumps(data, indent=2, ensure_ascii=False)
        self.assertEqual(json.loads(text)["targets"][0]["symbol"], "__sinit_\\CTagProcessor_cpp")

    def test_names_may_change_places(self):
        text = "up__1AFv = .text:0x1; // a\ndown__1AFv = .text:0x2; // b\nup__1AFv = .text:0x3;\nfoo = .data:0x4;\n"
        out, n = rename_syms.rename_symbols(
            text, [("up__1AFv", "down__1AFv"), ("down__1AFv", "up__1AFv"), ("gone", "x")])
        self.assertEqual(n, 2)
        self.assertEqual(out, "down__1AFv = .text:0x1; // a\nup__1AFv = .text:0x2; // b\n"
                              "up__1AFv = .text:0x3;\nfoo = .data:0x4;\n")

    def test_exact_match_only(self):
        data = {"targets": [{"symbol": "foo_bar"}, {"name": "foo"}]}
        self.assertEqual(rename_syms.rename_targets(data, [("foo", "baz")]), 1)
        self.assertEqual(data["targets"][0]["symbol"], "foo_bar")
        self.assertEqual(data["targets"][1]["name"], "baz")

    def test_label_follows_the_symbol(self):
        for old, new, label in (
            ("f__1AFv", "g__Q22cf1AFPCQ22ml5CVec3Ul", "cf::A::g(const ml::CVec3*, unsigned long)"),
            ("get__1AFv", "get__1ACFv", "A::get() const"),
            ("fn_1", "__ct__Q22cf1AFi", "cf::A::A(int)"),
            ("fn_2", "__dt__Q22cf1AFv", "cf::A::~A()"),
            ("fn_3", "__as__1AFRC1A", "A::operator=(const A&)"),
            ("fn_4", "@84@OnFileEvent__1AFP10CEventFile", "@84@OnFileEvent__1AFP10CEventFile"),
            ("sinit_8012BA00", "__sinit_\\A_cpp", "__sinit_\\A_cpp"),
            ("fn_5", "OSInit", "OSInit"),
        ):
            data = {"targets": [{"symbol": old, "function": "old_label"}]}
            self.assertEqual(rename_syms.rename_targets(data, [(old, new)]), 1)
            self.assertEqual(data["targets"][0], {"symbol": new, "function": label})

    def test_label_of_other_rows_is_left_alone_and_none_is_added(self):
        data = {"targets": [{"symbol": "a"}, {"symbol": "b", "function": "old_label"}]}
        rename_syms.rename_targets(data, [("a", "c")])
        self.assertEqual(data["targets"], [{"symbol": "c"}, {"symbol": "b", "function": "old_label"}])

    def test_refresh_labels(self):
        data = {"targets": [{"symbol": "f__1AFv", "function": "old_label"},
                            {"symbol": "OSInit", "function": "OSInit"}, {"symbol": "x"}]}
        self.assertEqual(rename_syms.refresh_labels(data), 1)
        self.assertEqual(data["targets"][0]["function"], "A::f()")
        self.assertNotIn("function", data["targets"][2])

    def test_main_updates_us_eu_and_leaves_untouched_jp_and_targets_unwritten(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            for reg, body in (
                ("us", "lbl_eu_80520000 = .data:0x80520000; // type:object\nfn_old = .text:0x80001000;\n"),
                ("eu", "lbl_eu_80520000 = .data:0x80520000; // type:object\nfn_old = .text:0x80001000;\n"),
                ("jp", "__vt__6CAlpha = .data:0x80524000; // type:object\n"),
            ):
                p = root / "config" / reg / "symbols.txt"
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(body, encoding="utf-8")
            tpath = root / "tools" / "coop" / "targets.json"
            tpath.parent.mkdir(parents=True, exist_ok=True)
            tpath.write_text('{"targets": [{"symbol": "fn_old"}]}\n', encoding="utf-8")
            jp_p = root / "config" / "jp" / "symbols.txt"
            jp_mtime = jp_p.stat().st_mtime_ns
            t_mtime = tpath.stat().st_mtime_ns

            old_cwd = os.getcwd()
            try:
                os.chdir(root)
                # Data-only rename updates US & EU, does not rewrite untouched JP or targets.json
                rename_syms.main(["lbl_eu_80520000=__vt__6CAlpha"])
                self.assertIn("__vt__6CAlpha = .data:0x80520000;", (root / "config/us/symbols.txt").read_text())
                self.assertIn("__vt__6CAlpha = .data:0x80520000;", (root / "config/eu/symbols.txt").read_text())
                self.assertEqual(jp_p.stat().st_mtime_ns, jp_mtime)
                self.assertEqual(tpath.stat().st_mtime_ns, t_mtime)

                # Function rename composes on top and updates US, EU, and targets.json
                rename_syms.main(["fn_old=fn_new"])
                self.assertIn("fn_new = .text:0x80001000;", (root / "config/us/symbols.txt").read_text())
                self.assertIn("fn_new = .text:0x80001000;", (root / "config/eu/symbols.txt").read_text())
                self.assertEqual(tpath.read_text(), '{"targets": [{"symbol": "fn_new"}]}\n')

                # Malformed argument exits non-zero
                with self.assertRaises(SystemExit):
                    rename_syms.main(["no_equals_sign"])
            finally:
                os.chdir(old_cwd)


if __name__ == "__main__":
    unittest.main()
