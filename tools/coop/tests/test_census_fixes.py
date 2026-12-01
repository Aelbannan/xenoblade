from __future__ import annotations

import struct
import unittest
from pathlib import Path
from unittest import mock

from tools.coop import census_fixes as cfx
from tools.coop.floatpool import census as fp_census


class ArityTests(unittest.TestCase):
    def test_arity(self):
        self.assertEqual(cfx._arity(""), 0)
        self.assertEqual(cfx._arity("void"), 0)
        self.assertEqual(cfx._arity("int a, Foo<int, char>* b, void (*cb)(int, int)"), 3)
        self.assertIsNone(cfx._arity("const char* fmt, ..."))

    def test_decl_regex_finds_free_function_decls(self):
        text = "void scnLgtRemoveLgtItem(CScnEnvLgtCtrlResList* pData);\nreturn foo(a);\n"
        names = [m.group("name") for m in cfx._DECL.finditer(text) if m.group("ret") not in cfx._KEYWORDS]
        self.assertEqual(names, ["scnLgtRemoveLgtItem"])


class FloatpoolCensusTests(unittest.TestCase):
    def test_sdata2_prefix_bytes_exact_partial_and_padding_tolerant(self):
        w0 = struct.pack(">f", 0.0)
        w1 = struct.pack(">f", 1.0)
        w2 = struct.pack(">f", 2.0)
        pad4 = b"\x00\x00\x00\x00"

        self.assertEqual(fp_census.sdata2_prefix_bytes(b"", w0), 0)
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + w1, w0 + w1), 8)
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + w1 + w2, w0 + w2 + w1), 4)
        # Retail has trailing 4-byte 8-alignment zero padding; decomp omits it -> full retail credited
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + w1 + pad4, w0 + w1), 12)
        # Decomp has trailing 4-byte zero padding; retail does not -> full retail credited
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + w1, w0 + w1 + pad4), 8)
        # Non-zero extra tail is NOT padding
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + w1 + w2, w0 + w1), 8)
        # 8+ zero bytes is NOT alignment padding (<8 bytes)
        self.assertEqual(fp_census.sdata2_prefix_bytes(w0 + pad4 + pad4, w0), 4)

    def test_floatpool_census_aggregates_units_and_splitcheck(self):
        fake_units = [
            {
                "unit": "main/kyoshin/Foo",
                "pool_only": [{"fn": "foo_a", "size": 64, "diffs": []}],
                "pool_value_diff": [],
                "sdata2_prefix_bytes": 4,
                "first_diverge_offset": 4,
                "first_user_blocker": "foo_blocker",
                "pool": {
                    ".sdata2": {
                        "retail_bytes": 16,
                        "ours_bytes": 16,
                        "bytes_equal": False,
                        "extern_labels_in_ours": ["lbl_eu_80660004"],
                        "our_literals": 2,
                        "dup_values": 0,
                        "unreferenced": [],
                    }
                },
            },
            {
                "unit": "main/kyoshin/Bar",
                "pool_only": [],
                "pool_value_diff": [],
                "sdata2_prefix_bytes": 8,
                "first_diverge_offset": None,
                "first_user_blocker": None,
                "pool": {
                    ".sdata2": {
                        "retail_bytes": 8,
                        "ours_bytes": 8,
                        "bytes_equal": True,
                        "extern_labels_in_ours": [],
                        "our_literals": 2,
                        "dup_values": 0,
                        "unreferenced": [],
                    }
                },
            },
        ]
        fake_split = {
            "dedup_groups": [{"unit": "main/kyoshin/Foo", "clean": True, "groups": []}],
            "cross_split_refs": [{"referrer": "main/kyoshin/Foo", "owner": "main/kyoshin/Bar", "labels": ["lbl_eu_80660000"]}],
        }
        with mock.patch.object(fp_census, "scan_floatpool", return_value=fake_units), \
             mock.patch.object(fp_census, "scan_splitcheck", return_value=fake_split):
            res = cfx.floatpool_census(Path("/nonexistent"))
        self.assertEqual(res["units_with_sdata2"], 2)
        self.assertEqual(res["sdata2_byte_equal"], 1)
        self.assertEqual(res["units_with_pool_only"], 1)
        self.assertEqual(res["pool_only_functions"], 1)
        self.assertEqual(res["sdata2_prefix_bytes_total"], 12)
        self.assertEqual(res["sdata2_retail_bytes_total"], 24)
        self.assertEqual(res["pool_only_units"][0]["first_user_blocker"], "foo_blocker")
        self.assertEqual(len(res["dedup_groups"]), 1)
        self.assertEqual(len(res["cross_split_refs"]), 1)


if __name__ == "__main__":
    unittest.main()
