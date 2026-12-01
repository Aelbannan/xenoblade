"""Unit tests for tools/coop/census_auto_inline.py using synthetic relocation lists."""

from __future__ import annotations

import io
import json
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from dataclasses import dataclass
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[3]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import census_auto_inline as cai  # noqa: E402
from tools.coop.lib.project import ObjdiffUnit  # noqa: E402

R_PPC_ADDR16_LO = 4
R_PPC_ADDR16_HA = 6
R_PPC_EMB_SDA21 = 109


@dataclass(frozen=True)
class FakeReloc:
    relocation_type: int
    symbol: str
    offset: int = 0
    addend: int = 0


@dataclass(frozen=True)
class FakeFunc:
    name: str
    size: int
    relocations: tuple[FakeReloc, ...] = ()


class AutoInlineCensusTests(unittest.TestCase):
    def test_detects_inlined_same_tu_helper_defined_and_undefined(self) -> None:
        retail = [
            FakeFunc(
                "caller_a",
                200,
                (
                    FakeReloc(cai.R_PPC_REL24, "helper_defined"),
                    FakeReloc(cai.R_PPC_REL24, "helper_defined"),  # two call sites
                    FakeReloc(cai.R_PPC_REL24, "helper_stripped"),
                    FakeReloc(cai.R_PPC_REL24, "helper_still_called"),
                    FakeReloc(cai.R_PPC_REL24, "external_sprintf"),
                ),
            ),
            FakeFunc("helper_defined", 40, (FakeReloc(cai.R_PPC_REL24, "external_sprintf"),)),
            FakeFunc("helper_stripped", 24),
            FakeFunc("helper_still_called", 32),
        ]
        decomp = [
            FakeFunc(
                "caller_a",
                260,
                (
                    FakeReloc(cai.R_PPC_REL24, "helper_still_called"),
                    FakeReloc(cai.R_PPC_REL24, "external_sprintf"),
                ),
            ),
            FakeFunc("helper_defined", 40),
            # helper_stripped absent (e.g. static helper inlined everywhere and stripped)
            FakeFunc("helper_still_called", 32),
        ]

        rows = cai.find_auto_inlines_in_unit(
            "main/kyoshin/CSkipTimer",
            retail,
            decomp,
            match_percents={"caller_a": 80.0},
        )

        self.assertEqual(len(rows), 2)
        by_helper = {r.helper: r for r in rows}
        self.assertEqual(set(by_helper), {"helper_defined", "helper_stripped"})

        r_def = by_helper["helper_defined"]
        self.assertEqual(r_def.unit, "main/kyoshin/CSkipTimer")
        self.assertEqual(r_def.caller, "caller_a")
        self.assertTrue(r_def.helper_defined_in_our_object)
        self.assertEqual(r_def.caller_match_pct, 80.0)
        self.assertEqual(r_def.unmatched_bytes, 40.0)
        self.assertEqual(r_def.retail_call_count, 2)
        self.assertEqual(r_def.helper_size, 40)

        r_strip = by_helper["helper_stripped"]
        self.assertFalse(r_strip.helper_defined_in_our_object)
        self.assertEqual(r_strip.retail_call_count, 1)
        self.assertEqual(r_strip.helper_size, 24)

    def test_ignores_non_rel24_self_calls_and_external_symbols(self) -> None:
        retail = [
            FakeFunc(
                "caller_x",
                100,
                (
                    FakeReloc(cai.R_PPC_REL24, "caller_x"),  # self-recursion
                    FakeReloc(cai.R_PPC_REL24, "ext_not_in_tu"),  # external
                    FakeReloc(R_PPC_ADDR16_HA, "helper_fnptr"),  # function pointer load, not call
                    FakeReloc(R_PPC_ADDR16_LO, "helper_fnptr"),
                    FakeReloc(R_PPC_EMB_SDA21, "helper_fnptr"),
                ),
            ),
            FakeFunc("helper_fnptr", 20),
        ]
        decomp = [
            FakeFunc("caller_x", 100, ()),
            FakeFunc("helper_fnptr", 20),
        ]

        rows = cai.find_auto_inlines_in_unit(
            "main/kyoshin/Unit",
            retail,
            decomp,
            match_percents={"caller_x": 50.0},
        )
        self.assertEqual(rows, [])

    def test_mangling_drift_is_not_reported_as_inlined(self) -> None:
        retail = [
            FakeFunc(
                "caller_m",
                120,
                (
                    FakeReloc(cai.R_PPC_REL24, "shortHelper"),
                    FakeReloc(cai.R_PPC_REL24, "mangledHelper__FPv"),
                    FakeReloc(cai.R_PPC_REL24, "doubleMangled__Fv"),
                ),
            ),
            FakeFunc("shortHelper", 32),
            FakeFunc("mangledHelper__FPv", 32),
            FakeFunc("doubleMangled__Fv", 32),
        ]
        decomp = [
            FakeFunc(
                "caller_m",
                120,
                (
                    FakeReloc(cai.R_PPC_REL24, "shortHelper__FP10CSkipTimer"),
                    FakeReloc(cai.R_PPC_REL24, "mangledHelper"),
                    FakeReloc(cai.R_PPC_REL24, "doubleMangled__Fv__FPv"),
                ),
            ),
            FakeFunc("shortHelper__FP10CSkipTimer", 32),
            FakeFunc("mangledHelper", 32),
            FakeFunc("doubleMangled__Fv", 32),
        ]

        rows = cai.find_auto_inlines_in_unit(
            "main/kyoshin/Unit",
            retail,
            decomp,
            match_percents={"caller_m": 60.0},
        )
        self.assertEqual(rows, [])

    def test_thunk_symbols_are_not_mispaired_to_targets(self) -> None:
        retail = [
            FakeFunc("@208@__dt__3FooFv", 8, (FakeReloc(cai.R_PPC_REL24, "__dt__3FooFv"),)),
            FakeFunc("__dt__3FooFv", 120),
        ]
        decomp = [
            # Thunk missing in decomp; target exists
            FakeFunc("__dt__3FooFv", 120),
        ]
        rows = cai.find_auto_inlines_in_unit(
            "main/nw4r/Foo",
            retail,
            decomp,
            match_percents={"@208@__dt__3FooFv": 0.0},
        )
        self.assertEqual(rows, [])

    def test_stub_and_matched_filters(self) -> None:
        retail = [
            FakeFunc("stub_caller", 400, (FakeReloc(cai.R_PPC_REL24, "helper_h"),)),
            FakeFunc("matched_caller", 200, (FakeReloc(cai.R_PPC_REL24, "helper_h"),)),
            FakeFunc("real_caller", 200, (FakeReloc(cai.R_PPC_REL24, "helper_h"),)),
            FakeFunc("helper_h", 40),
        ]
        decomp = [
            FakeFunc("stub_caller", 4, ()),
            FakeFunc("matched_caller", 200, (FakeReloc(cai.R_PPC_REL24, "alias_wrapper"),)),
            FakeFunc("real_caller", 240, ()),
            FakeFunc("helper_h", 40),
        ]
        pcts = {"stub_caller": 1.0, "matched_caller": 100.0, "real_caller": 75.0}

        default_rows = cai.find_auto_inlines_in_unit("main/u", retail, decomp, match_percents=pcts)
        self.assertEqual([r.caller for r in default_rows], ["real_caller"])

        with_stubs = cai.find_auto_inlines_in_unit(
            "main/u", retail, decomp, match_percents=pcts, include_stubs=True
        )
        self.assertEqual([r.caller for r in with_stubs], ["stub_caller", "real_caller"])

        with_all = cai.find_auto_inlines_in_unit(
            "main/u",
            retail,
            decomp,
            match_percents=pcts,
            include_stubs=True,
            include_matched=True,
        )
        self.assertEqual(
            [r.caller for r in with_all],
            ["stub_caller", "real_caller", "matched_caller"],
        )

    def test_ranking_by_unmatched_bytes_and_formatting(self) -> None:
        retail = [
            FakeFunc("small_low_pct", 100, (FakeReloc(cai.R_PPC_REL24, "h1"),)),  # 90 unmatched
            FakeFunc("big_high_pct", 1000, (FakeReloc(cai.R_PPC_REL24, "h2"),)),  # 200 unmatched
            FakeFunc("mid_mid_pct", 400, (FakeReloc(cai.R_PPC_REL24, "h1"),)),  # 200 unmatched (tie)
            FakeFunc("h1", 20),
            FakeFunc("h2", 20),
        ]
        decomp = [
            FakeFunc("small_low_pct", 120),
            FakeFunc("big_high_pct", 1020),
            FakeFunc("mid_mid_pct", 420),
            FakeFunc("h1", 20),
        ]
        pcts = {"small_low_pct": 10.0, "big_high_pct": 80.0, "mid_mid_pct": 50.0}

        rows = cai.sort_rows(
            cai.find_auto_inlines_in_unit("main/kyoshin/Rank", retail, decomp, match_percents=pcts)
        )
        self.assertEqual(
            [(r.caller, r.unmatched_bytes, r.helper_defined_in_our_object) for r in rows],
            [
                ("big_high_pct", 200.0, False),
                ("mid_mid_pct", 200.0, True),
                ("small_low_pct", 90.0, True),
            ],
        )

        table = cai.format_table(rows, top=2)
        lines = table.splitlines()
        self.assertEqual(len(lines), 3)  # header + top 2
        self.assertIn("big_high_pct", lines[1])
        self.assertIn(" no ", lines[1])
        self.assertIn("mid_mid_pct", lines[2])
        self.assertIn("yes ", lines[2])

        payload = cai.build_payload(
            rows,
            region="us",
            report_path=Path("/repo/build/us/report.json"),
            repo_root=Path("/repo"),
            units_scanned=1,
            unit_globs=["kyoshin/*"],
            include_stubs=False,
            include_matched=False,
        )
        encoded = json.loads(json.dumps(payload))
        self.assertEqual(encoded["row_count"], 3)
        self.assertEqual(encoded["helper_defined_yes"], 2)
        self.assertEqual(encoded["helper_defined_no"], 1)
        self.assertEqual(encoded["rows"][0]["caller"], "big_high_pct")

    def test_unit_glob_matching_and_cli_json_output(self) -> None:
        self.assertTrue(cai.unit_matches_globs("main/kyoshin/CSkipTimer", None))
        self.assertTrue(cai.unit_matches_globs("main/kyoshin/CSkipTimer", ["*CSkipTimer*"]))
        self.assertTrue(cai.unit_matches_globs("main/kyoshin/CSkipTimer", ["kyoshin/CSkipTimer"]))
        self.assertTrue(cai.unit_matches_globs("main/kyoshin/CSkipTimer", ["main/kyoshin/*"]))
        self.assertTrue(cai.unit_matches_globs("main/kyoshin/CSkipTimer", ["kyoshin/*"]))
        self.assertFalse(cai.unit_matches_globs("main/kyoshin/CSkipTimer", ["monolib/*"]))

        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            r_obj = root / "retail.o"
            d_obj = root / "decomp.o"
            r_obj.write_bytes(b"")
            d_obj.write_bytes(b"")
            report = root / "report.json"
            report.write_text(
                json.dumps(
                    {
                        "units": [
                            {
                                "name": "main/kyoshin/CSkipTimer",
                                "functions": [
                                    {"name": "UpdateSlotFrame", "fuzzy_match_percent": 82.19}
                                ],
                            }
                        ]
                    }
                ),
                encoding="utf-8",
            )
            out_json = root / "out.json"
            fake_units = [
                ObjdiffUnit("main/kyoshin/CSkipTimer", r_obj, d_obj, None),
                ObjdiffUnit("main/monolib/Other", r_obj, d_obj, None),
            ]
            fake_by_path = {
                r_obj: [
                    FakeFunc("UpdateSlotFrame", 212, (FakeReloc(cai.R_PPC_REL24, "StampSlotText"),)),
                    FakeFunc("StampSlotText", 92),
                ],
                d_obj: [
                    FakeFunc("UpdateSlotFrame", 248, ()),
                    FakeFunc("StampSlotText", 92),
                ],
            }

            with mock.patch.object(cai.Project, "load_objdiff_units", return_value=fake_units), \
                 mock.patch.object(cai, "list_code_functions", side_effect=lambda p: fake_by_path[p]):
                buf = io.StringIO()
                with redirect_stdout(buf):
                    rc = cai.main(["--unit", "kyoshin/*", "--report", str(report), "--json", str(out_json)])
                self.assertEqual(rc, 0)
                data = json.loads(out_json.read_text(encoding="utf-8"))
                self.assertEqual(data["units_scanned"], 1)
                self.assertEqual(data["row_count"], 1)
                self.assertEqual(data["rows"][0]["caller"], "UpdateSlotFrame")
                self.assertEqual(data["rows"][0]["helper"], "StampSlotText")
                self.assertTrue(data["rows"][0]["helper_defined_in_our_object"])


if __name__ == "__main__":
    unittest.main()
