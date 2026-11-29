"""Unit tests for tools/coop/retire_unit_rules.py."""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import retire_unit_rules as R  # noqa: E402


class TestSplitsHelpers(unittest.TestCase):
    def test_parse_splits_and_trim_preserves_case_and_extra(self) -> None:
        text = (
            "Sections:\n"
            "\t.text       type:code align:32\n\n"
            "RVL_SDK/src/revolution/bte/stack/btu/btu_init.c:\n"
            "\t.text       start:0x802DF0E0 end:0x802DF158 align:16\n"
            "\t.sdata2     start:0x80669780 end:0x80669788\n"
            "monolib/src/scn/CScn_80496B0C.cpp:\n"
            "\t.data\tstart:0x8056e9a8 end:0x8056e9e8\n"
        )
        units, slices = R.parse_splits(text)
        self.assertEqual(len(slices), 3)
        btu_s2 = units["RVL_SDK/src/revolution/bte/stack/btu/btu_init.c"][".sdata2"]
        self.assertEqual(btu_s2["start"], 0x80669780)
        self.assertEqual(btu_s2["end"], 0x80669788)
        self.assertEqual(
            R.format_splits_trim_line(btu_s2["line"], 0x80669786),
            "\t.sdata2     start:0x80669780 end:0x80669786",
        )
        btu_txt = units["RVL_SDK/src/revolution/bte/stack/btu/btu_init.c"][".text"]
        self.assertEqual(
            R.format_splits_trim_line(btu_txt["line"], 0x802DF14C),
            "\t.text       start:0x802DF0E0 end:0x802DF14C align:16",
        )
        scn_data = units["monolib/src/scn/CScn_80496B0C.cpp"][".data"]
        self.assertEqual(
            R.format_splits_trim_line(scn_data["line"], 0x8056E9E3),
            "\t.data\tstart:0x8056e9a8 end:0x8056e9e3",
        )

    def test_format_splits_trim_rejects_bad_line(self) -> None:
        with self.assertRaises(ValueError):
            R.format_splits_trim_line("not a range line", 0x80000000)


class TestSymbolsHelpers(unittest.TestCase):
    def test_parse_and_rename_symbol_line(self) -> None:
        text = (
            "lbl_eu_80569330 = .data:0x80569330; // type:object size:0xB0 scope:global\n"
            "lbl_eu_80663680 = .sdata:0x80663680; // type:object size:0x8 scope:local\n"
        )
        by_name, by_sec = R.parse_symbols(text)
        self.assertIn("lbl_eu_80569330", by_name)
        self.assertEqual(by_name["lbl_eu_80569330"]["address"], 0x80569330)
        self.assertEqual(by_name["lbl_eu_80569330"]["size"], 0xB0)
        self.assertEqual(len(by_sec[".data"]), 1)
        renamed = R.format_symbols_rename_line(
            by_name["lbl_eu_80569330"]["line"],
            "lbl_eu_80569330",
            "__vt__Q34nw4r3g3d12AnmObjChrRes",
        )
        self.assertEqual(
            renamed,
            "__vt__Q34nw4r3g3d12AnmObjChrRes = .data:0x80569330; // type:object size:0xB0 scope:global",
        )

    def test_format_symbols_rename_mismatch_raises(self) -> None:
        with self.assertRaises(ValueError):
            R.format_symbols_rename_line("foo = .data:0x80000000;", "bar", "baz")


class TestExactRenameClassifier(unittest.TestCase):
    def setUp(self) -> None:
        self.sym_by_name = {
            "lbl_eu_80569330": {
                "name": "lbl_eu_80569330",
                "section": ".data",
                "address": 0x80569330,
                "size": 0xB0,
                "lineno": 10,
                "line": "lbl_eu_80569330 = .data:0x80569330; // type:object size:0xB0",
            },
            "__vt__AlreadyDone": {
                "name": "__vt__AlreadyDone",
                "section": ".data",
                "address": 0x80560000,
                "size": 0x20,
                "lineno": 2,
                "line": "__vt__AlreadyDone = .data:0x80560000; // type:object size:0x20",
            },
            "@2212": {
                "name": "@2212",
                "section": ".data",
                "address": 0x80540000,
                "size": 0x18,
                "lineno": 5,
                "line": "@2212 = .data:0x80540000; // type:object size:0x18",
            },
        }
        self.decomp_syms = {
            "__vt__Q34nw4r3g3d12AnmObjChrRes": {"sec": ".data", "value": 0x0, "size": 0xB0, "bind": 1},
            "__vt__AlreadyDone": {"sec": ".data", "value": 0x0, "size": 0x20, "bind": 1},
            "BTU_str_hw_error": {"sec": ".data", "value": 0x0, "size": 0x18, "bind": 1},
            "__RTTI__9CDeviceGX": {"sec": ".data", "value": 0x0, "size": 0x8, "bind": 2},
        }
        self.retail_syms = {
            "lbl_eu_80569330": {"sec": ".data", "value": 0x0, "size": 0xB0, "bind": 1},
            "@2212": {"sec": ".data", "value": 0x0, "size": 0x18, "bind": 0},
        }

    def test_safe_symtxt(self) -> None:
        res = R.classify_exact_rename_pair(
            "__vt__Q34nw4r3g3d12AnmObjChrRes",
            "lbl_eu_80569330",
            sym_by_name=self.sym_by_name,
            decomp_syms=self.decomp_syms,
            retail_syms=self.retail_syms,
            src_mentions={},
        )
        self.assertEqual(res["status"], "SAFE_SYMTXT")
        self.assertEqual(res["address"], "0x80569330")
        self.assertTrue(res["new_line"].startswith("__vt__Q34nw4r3g3d12AnmObjChrRes = "))

    def test_stale(self) -> None:
        res = R.classify_exact_rename_pair(
            "__vt__AlreadyDone",
            "lbl_eu_OLD",
            sym_by_name=self.sym_by_name,
            decomp_syms=self.decomp_syms,
            retail_syms=self.retail_syms,
            src_mentions={},
        )
        self.assertEqual(res["status"], "STALE")

    def test_standin_rejected(self) -> None:
        res = R.classify_exact_rename_pair(
            "BTU_str_hw_error",
            "@2212",
            sym_by_name=self.sym_by_name,
            decomp_syms=self.decomp_syms,
            retail_syms=self.retail_syms,
            src_mentions={},
        )
        self.assertEqual(res["status"], "STANDIN_SRC")

    def test_new_referenced_in_real_src_rejected(self) -> None:
        res = R.classify_exact_rename_pair(
            "__vt__Q34nw4r3g3d12AnmObjChrRes",
            "lbl_eu_80569330",
            sym_by_name=self.sym_by_name,
            decomp_syms=self.decomp_syms,
            retail_syms=self.retail_syms,
            src_mentions={"lbl_eu_80569330": ["src/other.cpp"]},
        )
        self.assertEqual(res["status"], "NEW_IN_REAL_SRC")

    def test_rtti_collision_rejected(self) -> None:
        res = R.classify_exact_rename_pair(
            "__RTTI__9CDeviceGX",
            "lbl_eu_80569330",
            sym_by_name=self.sym_by_name,
            decomp_syms=self.decomp_syms,
            retail_syms=self.retail_syms,
            src_mentions={"__RTTI__9CDeviceGX": ["libs/monolib/include/hdr.hpp"]},
        )
        self.assertEqual(res["status"], "RTTI_COLLISION")


class TestPadTrimClassifier(unittest.TestCase):
    def setUp(self) -> None:
        self.sl = {
            "unit": "foo.c",
            "section": ".sdata2",
            "start": 0x80669780,
            "end": 0x80669788,
            "lineno": 42,
            "line": "\t.sdata2     start:0x80669780 end:0x80669788",
        }

    def test_pure_zero_tail_is_trimmable_with_overlapping_sym_size(self) -> None:
        syms = [
            {
                "name": "BT_BD_ANY",
                "section": ".sdata2",
                "address": 0x80669780,
                "size": 8,
                "lineno": 99,
                "line": "BT_BD_ANY = .sdata2:0x80669780; // type:object size:0x8 scope:global",
            }
        ]
        res = R.is_trimmable_pad(b"hello\x00\x00\x00", b"hello\x00", self.sl, syms)
        self.assertTrue(res["trimmable"])
        self.assertEqual(res["new_end"], "0x80669786")
        self.assertEqual(res["new_line"], "\t.sdata2     start:0x80669780 end:0x80669786")
        self.assertEqual(len(res["overlapping_sym_sizes"]), 1)
        self.assertEqual(
            res["overlapping_sym_sizes"][0]["new_line"],
            "BT_BD_ANY = .sdata2:0x80669780; // type:object size:0x6 scope:global",
        )

    def test_format_symbols_size_line(self) -> None:
        line = "BT_BD_ANY = .sdata2:0x80669780; // type:object size:0x10 scope:global"
        self.assertEqual(
            R.format_symbols_size_line(line, 0xC),
            "BT_BD_ANY = .sdata2:0x80669780; // type:object size:0xc scope:global",
        )
        with self.assertRaises(ValueError):
            R.format_symbols_size_line("no_size = .data:0x80000000;", 4)

    def test_nonzero_tail_rejected(self) -> None:
        res = R.is_trimmable_pad(b"hello\x00\x01\x00", b"hello\x00", self.sl, [])
        self.assertFalse(res["trimmable"])

    def test_symbol_in_tail_rejected(self) -> None:
        syms = [{"name": "lbl_tail", "address": 0x80669786}]
        res = R.is_trimmable_pad(b"hello\x00\x00\x00", b"hello\x00", self.sl, syms)
        self.assertFalse(res["trimmable"])

    def test_prefix_mismatch_rejected(self) -> None:
        res = R.is_trimmable_pad(b"hellX\x00\x00\x00", b"hello\x00", self.sl, [])
        self.assertFalse(res["trimmable"])


class TestGeneratedPlanContract(unittest.TestCase):
    def test_plan_json_if_present_matches_schema(self) -> None:
        plan_path = Path("/tmp/xb/postproc/plan.json")
        if not plan_path.is_file():
            self.skipTest("dry-run plan.json not generated yet")
        plan = json.loads(plan_path.read_text())
        self.assertEqual(plan["schema"], R.SCHEMA)
        self.assertTrue(plan["dry_run"])
        s = plan["summary"]
        self.assertEqual(sum(s["class_counts"].values()), s["total_unit_rules"])
        self.assertEqual(s["class_counts"]["A"], len(plan["class_a_entries"]))
        self.assertEqual(
            s["total_unit_rules"] - s["class_counts"]["A"],
            len(plan["non_class_a"]),
        )
        for entry in plan["class_a_entries"]:
            self.assertEqual(entry["unit_rules_edit"]["action"], "delete_entry")
            for se in entry["symbols_edits"]:
                self.assertIn("=", se["rename_syms_arg"])
            for spe in entry["splits_edits"]:
                self.assertNotEqual(spe["old_line"], spe["new_line"])


if __name__ == "__main__":
    unittest.main()
