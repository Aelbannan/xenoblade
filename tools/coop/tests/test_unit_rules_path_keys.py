"""Regression tests for path-keyed UNIT_RULES (FQ-032)."""
from __future__ import annotations

import io
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[3]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools import check_unit_rules_frozen as frozen  # noqa: E402
from tools import postprocess_reloc_names as pp  # noqa: E402
from tools.coop import census_unit_rules as cur  # noqa: E402


class UnitRulesPathKeyTests(unittest.TestCase):
    def test_all_live_keys_are_unit_paths(self) -> None:
        self.assertGreater(len(pp.UNIT_RULES), 0)
        for key in pp.UNIT_RULES:
            self.assertIn("/", key, f"expected unit path key, got {key!r}")
            self.assertNotIn("#", key, f"unexpected # scope in path-keyed entry {key!r}")
            self.assertTrue(key.endswith(".o"), f"expected .o suffix, got {key!r}")

    def test_unit_path_normalization(self) -> None:
        self.assertEqual(
            pp.unit_path_for_rules("build/us/src/nw4r/src/ut/ut_CharWriter.o"),
            "nw4r/src/ut/ut_CharWriter.o",
        )
        self.assertEqual(
            pp.unit_path_for_rules("/repo/build/us/src/nw4r/src/ut/ut_CharWriter.reloc.o"),
            "nw4r/src/ut/ut_CharWriter.o",
        )
        self.assertEqual(
            pp.unit_path_for_rules("build/eu/obj/RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_animation.o"),
            "RVL_SDK/src/revolution/hbm/nw4hbm/lyt/lyt_animation.o",
        )
        self.assertEqual(
            pp.unit_path_for_rules("main/kyoshin/cf/CfGameManager.o"),
            "kyoshin/cf/CfGameManager.o",
        )

    def test_nw4r_nw4hbm_twins_do_not_collide(self) -> None:
        # nw4hbm-owned rules must not match nw4r twins
        for base in ("lyt_animation.o", "lyt_layout.o", "lyt_window.o"):
            hbm = Path(f"build/us/src/RVL_SDK/src/revolution/hbm/nw4hbm/lyt/{base}")
            nw4r = Path(f"build/us/src/nw4r/src/lyt/{base}")
            self.assertTrue(pp.unit_has_rules(hbm), base)
            self.assertFalse(pp.unit_has_rules(nw4r), base)
            self.assertIsNotNone(pp.select_unit_rules(hbm), base)
            self.assertIsNone(pp.select_unit_rules(nw4r), base)
            # Also verify .reloc.o and scratch prefix paths
            hbm_reloc = Path(f"/tmp/scratch/RVL_SDK/src/revolution/hbm/nw4hbm/lyt/{base[:-2]}.reloc.o")
            nw4r_reloc = Path(f"/tmp/scratch/nw4r/src/lyt/{base[:-2]}.reloc.o")
            self.assertTrue(pp.unit_has_rules(hbm_reloc), base)
            self.assertFalse(pp.unit_has_rules(nw4r_reloc), base)
            self.assertEqual(
                pp.select_unit_rule_key(hbm_reloc),
                f"RVL_SDK/src/revolution/hbm/nw4hbm/lyt/{base}",
            )
            self.assertIsNone(pp.select_unit_rule_key(nw4r_reloc))

        # nw4r-owned rules must not match nw4hbm twins
        for base in ("ut_CharWriter.o", "ut_TextWriterBase.o"):
            nw4r = Path(f"build/us/src/nw4r/src/ut/{base}")
            hbm = Path(f"build/us/src/RVL_SDK/src/revolution/hbm/nw4hbm/ut/{base}")
            self.assertTrue(pp.unit_has_rules(nw4r), base)
            self.assertFalse(pp.unit_has_rules(hbm), base)
            self.assertIsNotNone(pp.select_unit_rules(nw4r), base)
            self.assertIsNone(pp.select_unit_rules(hbm), base)

    def test_frozen_manifest_matches_path_keyed_table(self) -> None:
        buf = io.StringIO()
        with redirect_stdout(buf):
            rc = frozen.cmd_check(strict=False)
        self.assertEqual(rc, 0, buf.getvalue())

    def test_census_unit_rules_keys_by_unit_path_without_collision(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            nw4r_obj = root / "build/us/src/nw4r/src/ut/ut_CharWriter.o"
            hbm_obj = root / "build/us/src/RVL_SDK/src/revolution/hbm/nw4hbm/ut/ut_CharWriter.o"
            for p in (nw4r_obj, hbm_obj):
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(b"FAKE_OBJ")
            fake_rules = {"nw4r/src/ut/ut_CharWriter.o": pp.UnitRules()}
            with mock.patch.dict(pp.UNIT_RULES, fake_rules, clear=True):
                with mock.patch.object(pp, "postprocess_object", return_value=False):
                    per = cur.census(root=root)
            self.assertEqual(list(per.keys()), ["nw4r/src/ut/ut_CharWriter.o"])
            self.assertEqual(
                per["nw4r/src/ut/ut_CharWriter.o"]["objects"],
                ["build/us/src/nw4r/src/ut/ut_CharWriter.o"],
            )


if __name__ == "__main__":
    unittest.main()
