"""link_gate: comparison, shrink-only ratchet, log parsing, symbols.txt dupes.

Fixture-only; the real link is never run here.
"""

from __future__ import annotations

import io
import json
import tempfile
import unittest
from contextlib import redirect_stderr, redirect_stdout
from pathlib import Path
from unittest import mock

from tools.coop import link_gate as lg

BASE = {
    "missing": ["a", "b"],
    "multiply_defined_names": ["m1"],
    "symbols_dupes": ["config/jp/symbols.txt: X"],
    "counts": {"multiply_defined": 1, "sda_reloc": 2, "elf_internal": 0},
}


def cur(**kw):
    out = {k: (list(v) if isinstance(v, list) else dict(v)) for k, v in BASE.items()}
    out.update(kw)
    return out


class CompareTest(unittest.TestCase):
    def test_identical_passes(self):
        self.assertEqual(lg.compare(BASE, cur()), ([], []))

    def test_new_missing_fails(self):
        reg, _ = lg.compare(BASE, cur(missing=["a", "b", "c"]))
        self.assertEqual(reg, ["new missing: c"])

    def test_new_multiply_defined_fails_even_at_same_count(self):
        reg, imp = lg.compare(BASE, cur(multiply_defined_names=["m2"]))
        self.assertIn("new multiply-defined: m2", reg)
        self.assertIn("retired multiply-defined: m1", imp)

    def test_count_increase_fails(self):
        c = cur(counts={"multiply_defined": 1, "sda_reloc": 3, "elf_internal": 1})
        reg, _ = lg.compare(BASE, c)
        self.assertEqual(reg, ["sda_reloc count rose 2 -> 3", "elf_internal count rose 0 -> 1"])

    def test_new_symbols_dupe_fails(self):
        reg, _ = lg.compare(BASE, cur(symbols_dupes=["config/jp/symbols.txt: X", "config/us/symbols.txt: Y"]))
        self.assertEqual(reg, ["new symbols.txt duplicate global: config/us/symbols.txt: Y"])

    def test_improvement_reported(self):
        reg, imp = lg.compare(BASE, cur(missing=["a"]))
        self.assertEqual(reg, [])
        self.assertEqual(imp, ["retired missing: b"])


class RatchetTest(unittest.TestCase):
    def test_only_shrinks(self):
        c = cur(missing=["a", "zzz"], counts={"multiply_defined": 5, "sda_reloc": 0, "elf_internal": 0})
        out = lg.ratchet(BASE, c)
        self.assertEqual(out["missing"], ["a"])  # zzz never added
        self.assertEqual(out["counts"], {"multiply_defined": 1, "sda_reloc": 0, "elf_internal": 0})
        self.assertEqual(out["symbols_dupes"], BASE["symbols_dupes"])

    def test_sha1_gate_needs_no_missing_name(self):
        self.assertFalse(lg.sha1_gate_active(BASE))
        self.assertTrue(lg.sha1_gate_active(cur(missing=[])))

    def test_gate_checks_the_image_only_when_nothing_is_missing(self):
        for missing, image, calls, code in ((["a"], [], 0, 0), ([], [], 1, 0), ([], ["main.dol is not retail's"], 1, 1)):
            clean = cur(missing=missing, multiply_defined_names=[], symbols_dupes=[],
                        counts={"multiply_defined": 0, "sda_reloc": 0, "elf_internal": 0})
            with self.subTest(missing=missing, image=image), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                (root / "build/us").mkdir(parents=True)
                baseline = root / "baseline.json"
                lg.write_baseline(clean, baseline)
                result = {k: v for k, v in clean.items() if k != "symbols_dupes"}
                out = io.StringIO()
                with mock.patch.multiple(lg, ROOT=root, BASELINE=baseline,
                                         load_baseline=lambda: json.loads(baseline.read_text()),
                                         check_symbols_dupes=lambda: [],
                                         run_link=lambda region: (dict(result), "LINK build/us/main.elf", 0)), \
                        mock.patch.object(lg, "check_image", return_value=image) as check, \
                        redirect_stdout(out), redirect_stderr(out):
                    rc = lg.gate("us", False, False, lambda fn: fn())
                self.assertEqual((check.call_count, rc), (calls, code), out.getvalue())
                self.assertEqual("byte-identical" in out.getvalue(), calls == 1 and code == 0)


class ImageDifferenceTest(unittest.TestCase):
    OWNERS = lg.Owners(
        [("a.cpp", ".text", 0x80004000, 0x80004010), ("b.cpp", ".sbss", 0x80010100, 0x80010108),
         ("c.cpp", ".sdata", 0x80010000, 0x80010010)],
        {"f": (".text", 0x80004000), "x": (".sbss", 0x80010100), "y": (".sbss", 0x80010104)})

    def test_words(self):
        retail = [(0x100, b"aaaabbbb"), (0x200, b"cccc")]
        self.assertEqual(lg.differing_words(retail, retail), [])
        self.assertEqual(lg.differing_words(retail, [(0x100, b"aaaaBBBB")]),
                         [(0x104, 0x62626262, 0x42424242), (0x200, 0x63636363, 0)])

    def test_names(self):
        self.assertEqual(self.OWNERS.name(0x80004008), "a.cpp .text, f+0x8")
        self.assertEqual(self.OWNERS.name(0x80010104), "b.cpp .sbss, y")
        self.assertEqual(self.OWNERS.name(0x80005000), "no unit, f+0x1000")

    def test_swapped_variables_are_named(self):
        # lwz r3, x@sda21 in retail, lwz r3, y@sda21 in ours (r13 = 0x80018000)
        lines = lg.describe_difference([(0x80004004, 0x806D8100, 0x806D8104)], self.OWNERS)
        self.assertIn("first at 0x80004004 (a.cpp .text, f+0x4)", lines[0])
        self.assertIn("(b.cpp .sbss, x), ours to 0x80010104 (b.cpp .sbss, y)", lines[1])
        self.assertIn("1 of them refer to b.cpp .sbss, x", lines[2])

    def test_first_moved_symbol(self):
        retail = {"x": (".sbss", 0x80010100), "y": (".sbss", 0x80010104)}
        self.assertIsNone(lg.first_moved({"x": 0x80010100, "other": 1}, retail, self.OWNERS))
        self.assertIn("2 symbol(s) have another address, the first is b.cpp .sbss, x: retail 0x80010100, ours 0x80010104",
                      lg.first_moved({"y": 0x80010100, "x": 0x80010104}, retail, self.OWNERS))

    def test_other_words_have_no_target(self):
        self.assertIsNone(self.OWNERS.small_data(0x7C0803A6))
        self.assertEqual(len(lg.describe_difference([(0x80004000, 1, 2)], self.OWNERS)), 1)


class LogParseTest(unittest.TestCase):
    LOG = "\n".join([
        "[1/1] LINK build/us/main.elf",
        "### mwldeppc.exe Linker Error:",
        "#   Small data relocation (109) in function 'f'",
        "### mwldeppc.exe Linker Error:",
        "#   'dup_sym' in a.o is multiply-defined",
        "### mwldeppc.exe Linker Error:",
        "#   ELF_linker internal error",
    ])

    def test_counts_and_names(self):
        info = lg.parse_link_log(self.LOG)
        self.assertEqual(info["counts"], {"multiply_defined": 1, "sda_reloc": 1, "elf_internal": 1})
        self.assertEqual(info["multiply_defined_names"], ["dup_sym"])

    def test_link_attempted(self):
        self.assertTrue(lg.link_attempted(self.LOG, "us"))
        self.assertFalse(lg.link_attempted("FAILED: build/us/x.o\nninja: build stopped", "us"))

    def test_make_result(self):
        r = lg.make_result({"missing": [{"symbol": "b"}, {"symbol": "a"}]}, lg.parse_link_log(""))
        self.assertEqual(r["missing"], ["a", "b"])


class DuplicateGlobalsTest(unittest.TestCase):
    TEXT = "\n".join([
        "foo = .text:0x80000000; // type:function size:0x4 scope:global",
        "bar = .text:0x80000004; // type:function size:0x4 scope:global",
        "foo = .text:0x80000008; // type:function size:0x4 scope:global",
        "@1 = .data:0x80001000; // type:object size:0x4 scope:local",
        "@1 = .data:0x80001004; // type:object size:0x4 scope:local",
        "// comment = nope",
    ])

    def test_detects_global_dupes_only(self):
        self.assertEqual(lg.duplicate_globals(self.TEXT), ["foo"])

    def test_symbols_only_against_baseline(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            (root / "config" / "us").mkdir(parents=True)
            (root / "config" / "us" / "symbols.txt").write_text(self.TEXT)
            self.assertEqual(lg.check_symbols_dupes(root), ["config/us/symbols.txt: foo"])
            base = root / "b.json"
            lg.write_baseline({"symbols_dupes": ["config/us/symbols.txt: foo"]}, base)
            orig = lg.check_symbols_dupes
            try:
                lg.check_symbols_dupes = lambda: orig(root)
                with redirect_stdout(io.StringIO()), redirect_stderr(io.StringIO()):
                    self.assertEqual(lg.symbols_only(base), 0)
                    lg.write_baseline({"symbols_dupes": []}, base)
                    self.assertEqual(lg.symbols_only(base), 1)
            finally:
                lg.check_symbols_dupes = orig


class DeadCodeOnly(unittest.TestCase):
    ROWS = [{"symbol": "malloc"}, {"symbol": "lbl_a"}, {"symbol": "f__3FooFv"}]

    @staticmethod
    def log(*names):
        return "".join(f"### mwldeppc.exe Linker Error:\n#   undefined: '{n}'\n" for n in names)

    def test_unreported_names_are_dead_code_only(self):
        self.assertEqual(lg.dead_code_only(self.ROWS, self.log("lbl_a", "lbl_a"), False),
                         {"malloc", "f__3FooFv"})

    def test_demangled_report_keeps_every_name(self):
        self.assertEqual(lg.dead_code_only(self.ROWS, self.log("lbl_a", "Foo::f()"), False), set())

    def test_incomplete_or_absent_report_keeps_every_name(self):
        capped = self.log(*["lbl_a"] * lg.MWLD_ERROR_CAP)
        for log in ("Link failed.", capped, self.log("lbl_a") + "ELF_linker internal error"):
            self.assertEqual(lg.dead_code_only(self.ROWS, log, False), set())

    def test_successful_link_leaves_nothing_missing(self):
        self.assertEqual(len(lg.dead_code_only(self.ROWS, "", True)), 3)


if __name__ == "__main__":
    unittest.main()


class CanonicalMissingTest(unittest.TestCase):
    def test_local_labels_compare_by_count_per_referrer(self):
        before = lg.canonical_missing([
            {"symbol": "@1575", "referrers": ["build/us/src/x/CfTaskMain.reloc.o"]},
            {"symbol": "@1576", "referrers": ["build/us/src/x/CfTaskMain.reloc.o"]},
            {"symbol": "lbl_eu_80000000", "referrers": ["a.o"]},
        ])
        renumbered = lg.canonical_missing([
            {"symbol": "@1581", "referrers": ["build/us/src/x/CfTaskMain.reloc.o"]},
            {"symbol": "@1584", "referrers": ["build/us/src/x/CfTaskMain.reloc.o"]},
            {"symbol": "lbl_eu_80000000", "referrers": ["a.o"]},
        ])
        self.assertEqual(before, renumbered)
        self.assertIn("@local[CfTaskMain]#2", before)

    def test_extra_local_label_is_new(self):
        base = {"missing": lg.canonical_missing([{"symbol": "@1", "referrers": ["T.o"]}])}
        cur = {"missing": lg.canonical_missing([
            {"symbol": "@1", "referrers": ["T.o"]}, {"symbol": "@2", "referrers": ["T.o"]}])}
        regress, _ = lg.compare(base, cur)
        self.assertEqual(regress, ["new missing: @local[T]#2"])
