"""Unit tests for tools.coop.land.checkpoint.compare (address-keyed report-compare)."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop.land import checkpoint


def _fn(name: str, pct: float | None = 100.0, addr: object = None) -> dict:
    entry: dict = {"name": name}
    if pct is not None:
        entry["fuzzy_match_percent"] = pct
    if addr is not None:
        entry["metadata"] = {"virtual_address": addr}
    return entry


def _report(units: list[dict], measures: dict | None = None) -> dict:
    return {
        "measures": measures
        if measures is not None
        else {
            "matched_functions": 10,
            "fuzzy_match_percent": 85.5,
            "matched_data_percent": 53.25,
        },
        "units": units,
    }


class CheckpointCompareTests(unittest.TestCase):
    def _run_compare(self, base_data: dict, new_data: dict) -> tuple[bool, list[str]]:
        with tempfile.TemporaryDirectory() as tmp:
            base_path = Path(tmp) / "base.json"
            new_path = Path(tmp) / "new.json"
            base_path.write_text(json.dumps(base_data), encoding="utf-8")
            new_path.write_text(json.dumps(new_data), encoding="utf-8")
            return checkpoint.compare(base_path, new_path)

    def test_rename_same_address_is_not_lost_and_emits_info(self):
        addr = str(0x801BE17C)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("OldName__Fv", 100.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("NewName__3FooFv", 100.0, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines), lines)
        info = [l for l in lines if l.startswith("INFO ")]
        self.assertEqual(len(info), 1)
        self.assertIn("OldName__Fv -> NewName__3FooFv", info[0])
        self.assertIn("0x801be17c", info[0])

    def test_name_swap_between_addresses_is_not_lost(self):
        # Mirrors cp49 CMenuKizunaTalk::OnFileEvent: 90.3% fn took the old name of a 100% thunk.
        addr_body = str(0x801BDBD0)
        addr_thunk = str(0x801BE17C)
        base = _report([
            {
                "name": "main/kyoshin/menu/CMenuKizunaTalk",
                "functions": [
                    _fn("handleKizunaFileEvent", 90.30303, addr_body),
                    _fn("OnFileEvent", 100.0, addr_thunk),
                ],
            }
        ])
        new = _report([
            {
                "name": "main/kyoshin/menu/CMenuKizunaTalk",
                "functions": [
                    _fn("OnFileEvent", 90.30303, addr_body),
                    _fn("@108@OnFileEvent", 100.0, addr_thunk),
                ],
            }
        ])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines), lines)
        info = [l for l in lines if l.startswith("INFO ")]
        self.assertEqual(len(info), 2)
        self.assertTrue(any("handleKizunaFileEvent -> OnFileEvent" in l for l in info))
        self.assertTrue(any("OnFileEvent -> @108@OnFileEvent" in l for l in info))

    def test_unit_move_same_address_is_not_lost_and_emits_info(self):
        addr = str(0x8045F5B4)
        base = _report([{"name": "main/monolib/src/lib/OldUnit", "functions": [_fn("createRegion", 100.0, addr)]}])
        new = _report([{"name": "main/monolib/src/lib/CLibLayout", "functions": [_fn("createRegion", 100.0, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines), lines)
        info = [l for l in lines if l.startswith("INFO ")]
        self.assertEqual(len(info), 1)
        self.assertIn("main/monolib/src/lib/OldUnit -> main/monolib/src/lib/CLibLayout", info[0])
        self.assertIn("createRegion", info[0])

    def test_unit_move_and_rename_same_address_is_not_lost(self):
        addr = str(0x80471450)
        base = _report([{"name": "main/lod/OldUnit", "functions": [_fn("oldFn", 100.0, addr)]}])
        new = _report([{"name": "main/lod/NewUnit", "functions": [_fn("newFn", 100.0, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines), lines)
        info = [l for l in lines if l.startswith("INFO ")]
        self.assertEqual(len(info), 1)
        self.assertIn("main/lod/OldUnit -> main/lod/NewUnit", info[0])
        self.assertIn("oldFn -> newFn", info[0])

    def test_real_drop_at_same_address_is_lost(self):
        addr = str(0x80123400)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("bar", 100.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("bar", 94.5, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertFalse(ok)
        lost = [l for l in lines if l.startswith("LOST ")]
        self.assertEqual(len(lost), 1)
        self.assertIn("main/kyoshin/Foo::bar", lost[0])
        self.assertIn("0x80123400", lost[0])
        self.assertIn("94.5", lost[0])

    def test_real_drop_with_rename_at_same_address_is_lost(self):
        addr = str(0x80123400)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("oldBar", 100.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Bar", "functions": [_fn("newBar", 88.0, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertFalse(ok)
        lost = [l for l in lines if l.startswith("LOST ")]
        self.assertEqual(len(lost), 1)
        self.assertIn("main/kyoshin/Foo::oldBar", lost[0])
        self.assertIn("88.0", lost[0])
        self.assertIn("main/kyoshin/Bar::newBar", lost[0])

    def test_absent_address_is_lost(self):
        addr = str(0x80123400)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("gone", 100.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Foo", "functions": []}])

        ok, lines = self._run_compare(base, new)
        self.assertFalse(ok)
        lost = [l for l in lines if l.startswith("LOST ")]
        self.assertEqual(len(lost), 1)
        self.assertIn("main/kyoshin/Foo::gone", lost[0])
        self.assertIn("missing", lost[0])

    def test_unpaired_drop_at_same_address_is_lost(self):
        addr = str(0x80123400)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("bar", 100.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("bar", None, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertFalse(ok)
        lost = [l for l in lines if l.startswith("LOST ")]
        self.assertEqual(len(lost), 1)
        self.assertIn("0.0", lost[0])

    def test_non_100_drop_is_not_lost(self):
        addr = str(0x80123400)
        base = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("partial", 95.0, addr)]}])
        new = _report([{"name": "main/kyoshin/Foo", "functions": [_fn("partial", 80.0, addr)]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines))

    def test_no_address_falls_back_to_name(self):
        base = _report([
            {"name": "main/a", "functions": [_fn("stay", 100.0), _fn("drop", 100.0), _fn("renamed", 100.0)]},
            {"name": "main/b", "functions": [_fn("stay", 100.0)]},
        ])
        new = _report([
            {"name": "main/a", "functions": [_fn("stay", 100.0), _fn("drop", 75.0), _fn("renamed_new", 100.0)]},
            {"name": "main/b", "functions": [_fn("stay", 100.0)]},
        ])

        ok, lines = self._run_compare(base, new)
        self.assertFalse(ok)
        lost = [l for l in lines if l.startswith("LOST ")]
        self.assertEqual(
            lost,
            [
                "LOST main/a::drop -> 75.0",
                "LOST main/a::renamed -> missing",
            ],
        )

    def test_no_address_same_name_100_passes(self):
        base = _report([{"name": "main/a", "functions": [_fn("noAddrFn", 100.0)]}])
        new = _report([{"name": "main/a", "functions": [_fn("noAddrFn", 100.0)]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertFalse(any(l.startswith("LOST ") for l in lines))
        self.assertFalse(any(l.startswith("INFO ") for l in lines))

    def test_address_format_normalization(self):
        base = _report([{"name": "main/a", "functions": [_fn("old", 100.0, "2147500032")]}])
        new = _report([{"name": "main/a", "functions": [_fn("new", 100.0, "0x80004000")]}])

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok, "\n".join(lines))
        self.assertTrue(any("INFO rename 0x80004000" in l for l in lines))

    def test_measures_and_data_summary_preserved(self):
        base = _report(
            [],
            measures={
                "matched_functions": 16203,
                "fuzzy_match_percent": 85.79,
                "matched_data_percent": 53.89,
            },
        )
        new = _report(
            [],
            measures={
                "matched_functions": 16209,
                "fuzzy_match_percent": 85.81,
                "matched_data_percent": 54.02,
            },
        )

        ok, lines = self._run_compare(base, new)
        self.assertTrue(ok)
        self.assertEqual(
            lines[:3],
            [
                "matched_functions 16203 -> 16209",
                "fuzzy 85.79 -> 85.81",
                "matched_data_percent 53.89 -> 54.02",
            ],
        )


class Sdata2PrefixRatchetTests(unittest.TestCase):
    def test_gains_and_equal_pass(self) -> None:
        base = {"main/a": 8, "main/b": 16}
        new = {"main/a": 16, "main/b": 16}
        ok, lines = checkpoint.compare_sdata2_prefix(base, new)
        self.assertTrue(ok)
        self.assertIn("sdata2_prefix_bytes 24 -> 32 (+8, 1 improved, 0 dropped)", lines[0])
        self.assertTrue(any("GAIN main/a 8 -> 16 (+8)" in l for l in lines))

    def test_drop_fails_unless_split_shrank_retail_slice(self) -> None:
        base = {"main/a": 24, "main/split_unit": 32}
        new = {"main/a": 16, "main/split_unit": 16}
        ok, lines = checkpoint.compare_sdata2_prefix(
            base,
            new,
            retail_sizes={"main/a": 24, "main/split_unit": 16},
        )
        self.assertFalse(ok)
        drops = [l for l in lines if l.startswith("DROP ")]
        self.assertEqual(drops, ["DROP main/a 24 -> 16 (-8)"])

    def test_finished_unit_counts_in_full(self) -> None:
        from tools.coop.floatpool import census

        sections = {"t": b"\1" * 16, "raw": b"\1" * 4 + b"\2" * 28}
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            (root / "t").touch()
            (root / "raw").touch()
            unit = {"target_path": "t", "base_path": "raw"}
            (root / "objdiff.json").write_text(json.dumps({"units": [
                {**unit, "name": "main/done", "metadata": {"complete": True}},
                {**unit, "name": "main/open", "metadata": {"complete": False}},
            ]}))
            with mock.patch.object(census, "_read_section_bytes", lambda p, sec=".sdata2": sections[p.name]):
                prefix, retail = checkpoint._measure_sdata2_prefix(root)
        self.assertEqual(prefix, {"main/done": 16, "main/open": 4})
        self.assertEqual(retail, {"main/done": 16, "main/open": 16})


class LinkedDataTests(unittest.TestCase):
    def test_finished_units_in_full_and_open_ones_by_proof(self) -> None:
        def unit(total: str, matched: str | None, complete: bool) -> dict:
            measures = {"total_data": total}
            if matched is not None:
                measures["matched_data"] = matched
            return {"measures": measures, "metadata": {"complete": complete}}

        units = [unit("100", "40", True), unit("50", "20", False), unit("30", None, False), {"name": "no data"}]
        self.assertEqual(checkpoint.linked_data({"units": units}), (120, 180))


if __name__ == "__main__":
    unittest.main()
