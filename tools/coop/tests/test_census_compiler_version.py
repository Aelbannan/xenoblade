"""Unit tests for tools/coop/census_compiler_version.py."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path

from tools.coop import census_compiler_version as ccv

SAMPLE_CONFIGURE = '''\
sdk_hbm_version = 20100224
sdk_hbm_compiler = "Wii/1.1"
config.linker_version = "Wii/1.1"

config.libs = [
    {
        "lib": "kyoshin",
        "mw_version": config.linker_version,
        "progress_category": "game",
        "objects": [
            Object(NonMatching, "kyoshin/CGame.cpp", extra_cflags=["-O4,s"]),  # note → ✓
            Object(NonMatching, "kyoshin/CTaskGame.cpp", extra_cflags=["-O4,s"], link_transform={
                "renames": [("a", "b")],
            }),
        ],
    },
    DolphinLib(
        "bte",
        [
            Object(NonMatching, "RVL_SDK/src/revolution/bte/btm.c", mw_version = "GC/3.0a3.4"),
            Object(Matching, "RVL_SDK/src/revolution/bte/sdp.c"),
        ],
        "GC/3.0a5.2",
    ),
    {
        "lib": "homebuttonLib",
        "mw_version": sdk_hbm_compiler,
        "progress_category": "sdk",
        "objects": [
            Object(
                Matching,
                "RVL_SDK/src/revolution/hbm/lyt.cpp",
                mw_version = "Wii/1.0a" if sdk_hbm_version > 20090303 else sdk_hbm_compiler),
        ],
    },
    criwareLib(
        "libmwsfdwii",
        [
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdsst.c"),
            Object(NonMatching, "CriWare/src/sofdec/mwply/mwsfdply.c", mw_version="Wii/1.1"),
        ],
    ),
    nw4rLib(
        "libnw4r_g3d",
        [
            Object(NonMatching, "nw4r/src/g3d/g3d_scnobj.cpp"),
        ],
    ),
]
'''

SAMPLE_NINJA = '''\
mw_version = Wii/1.1

build build/us/src/CriWare/src/sofdec/mwply/mwsfdsst.o: mwcc_sjis $
    libs/CriWare/src/sofdec/mwply/mwsfdsst.c | build/compilers
  mw_version = GC/3.0a5.2
  cflags = -nodefaults -O4,p -pragma "cats off" -i include

build build/us/src/kyoshin/CGame.o: mwcc_sjis_extab src/kyoshin/CGame.cpp
  mw_version = Wii/1.1
  cflags = -O4,s -lang=c++
  extab_padding = 0000

build build/us/src/nw4r/src/g3d/g3d_scnobj.o: mwcc libs/nw4r/src/g3d/g3d_scnobj.cpp
  cflags = -O4,p
'''


def _fn(
    name: str,
    *,
    present: bool = True,
    bytes_match: bool = False,
    pct: float | None = 50.0,
    unpaired: bool = False,
    full_match: bool = False,
) -> ccv.FunctionEval:
    mark = "✓" if full_match else ("?" if unpaired else "✗")
    return ccv.FunctionEval(
        name=name,
        present=present,
        bytes_match=bytes_match,
        objdiff_percent=pct,
        unpaired=unpaired,
        full_match=full_match,
        mark=mark,
    )


def _ueval(
    ver: str,
    fns: list[ccv.FunctionEval],
    *,
    fuzzy: float,
    compile_ok: bool = True,
) -> ccv.UnitEval:
    return ccv.UnitEval(
        version=ver,
        compile_ok=compile_ok,
        total_functions=len(fns),
        matched_functions=sum(1 for f in fns if f.full_match),
        bytes_matched=sum(1 for f in fns if f.bytes_match),
        unit_fuzzy_percent=fuzzy,
        functions={f.name: f for f in fns},
    )


class ParseConfigureAndNinjaTests(unittest.TestCase):
    def test_parse_configure_objects_and_versions(self) -> None:
        objs, vers = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        self.assertEqual(vers, ["GC/3.0a3.4", "GC/3.0a5.2", "Wii/1.0a", "Wii/1.1"])
        by_name = {o.name: o for o in objs}
        self.assertEqual(len(by_name), 8)
        self.assertEqual(by_name["CriWare/src/sofdec/mwply/mwsfdsst.c"].lib, "libmwsfdwii")
        self.assertEqual(by_name["CriWare/src/sofdec/mwply/mwsfdsst.c"].helper, "criwareLib")
        self.assertEqual(by_name["CriWare/src/sofdec/mwply/mwsfdsst.c"].category, "criware")
        self.assertIsNone(by_name["CriWare/src/sofdec/mwply/mwsfdsst.c"].explicit_mw_version)
        self.assertEqual(by_name["CriWare/src/sofdec/mwply/mwsfdply.c"].explicit_mw_version, "Wii/1.1")
        self.assertEqual(by_name["RVL_SDK/src/revolution/bte/btm.c"].helper, "DolphinLib")
        self.assertEqual(by_name["RVL_SDK/src/revolution/bte/btm.c"].category, "sdk")
        self.assertEqual(by_name["nw4r/src/g3d/g3d_scnobj.cpp"].helper, "nw4rLib")
        self.assertEqual(by_name["nw4r/src/g3d/g3d_scnobj.cpp"].category, "nw4r")

    def test_discover_candidate_versions_intersects_disk(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            cdir = Path(td)
            for ver in ("GC/3.0a5.2", "Wii/1.1", "Wii/1.7"):
                p = cdir / ver / "mwcceppc.exe"
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(b"")
            found = ccv.discover_candidate_versions(SAMPLE_CONFIGURE, cdir)
            # Wii/1.7 is on disk but not referenced in configure.py; GC/3.0a3.4 is
            # referenced in configure.py but missing on disk.
            self.assertEqual(found, ["GC/3.0a5.2", "Wii/1.1"])

    def test_parse_ninja_builds_and_command_construction(self) -> None:
        builds = ccv.parse_ninja_builds(SAMPLE_NINJA)
        self.assertEqual(len(builds), 3)
        s = builds["build/us/src/CriWare/src/sofdec/mwply/mwsfdsst.o"]
        self.assertEqual(s.mw_version, "GC/3.0a5.2")
        self.assertEqual(s.rule, "mwcc_sjis")

        cmd, post = ccv.build_compile_command(s, "Wii/1.1", Path("/tmp/out"))
        self.assertEqual(cmd[:3], ["build/tools/wibo", "build/tools/sjiswrap.exe", "build/compilers/Wii/1.1/mwcceppc.exe"])
        self.assertIn("cats off", cmd)
        self.assertEqual(cmd[-5:], ["-MMD", "-c", "libs/CriWare/src/sofdec/mwply/mwsfdsst.c", "-o", "/tmp/out"])
        self.assertIsNone(post)

        # Default mw_version inherited from top-level variable, plain mwcc (no sjiswrap).
        g = builds["build/us/src/nw4r/src/g3d/g3d_scnobj.o"]
        self.assertEqual(g.mw_version, "Wii/1.1")
        cmd_g, post_g = ccv.build_compile_command(g, "Wii/1.0a", Path("/tmp/out2"))
        self.assertEqual(cmd_g[:2], ["build/tools/wibo", "build/compilers/Wii/1.0a/mwcceppc.exe"])
        self.assertIsNone(post_g)

        # extab rule generates dtk extab clean post-command.
        c = builds["build/us/src/kyoshin/CGame.o"]
        _, post_c = ccv.build_compile_command(c, "Wii/1.0", Path("/tmp/out3"))
        self.assertEqual(
            post_c,
            ["build/tools/dtk", "extab", "clean", "--padding", "0000", "/tmp/out3/CGame.o", "/tmp/out3/CGame.o"],
        )


class TargetSelectionTests(unittest.TestCase):
    def test_skips_100_percent_and_applies_filters(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        builds = ccv.parse_ninja_builds(SAMPLE_NINJA)
        report_units = [
            {
                "name": "main/CriWare/src/sofdec/mwply/mwsfdsst",
                "measures": {"fuzzy_match_percent": 98.1, "matched_functions": 12, "total_functions": 13},
                "metadata": {"source_path": "libs/CriWare/src/sofdec/mwply/mwsfdsst.c", "progress_categories": ["criware"]},
            },
            {
                "name": "main/kyoshin/CGame",
                "measures": {"fuzzy_match_percent": 100.0, "matched_functions": 10, "total_functions": 10},
                "metadata": {"source_path": "src/kyoshin/CGame.cpp", "progress_categories": ["game"]},
            },
            {
                "name": "main/nw4r/src/g3d/g3d_scnobj",
                "measures": {"fuzzy_match_percent": 80.0, "matched_functions": 4, "total_functions": 6},
                "metadata": {"source_path": "libs/nw4r/src/g3d/g3d_scnobj.cpp", "progress_categories": ["nw4r"]},
            },
        ]
        objdiff_units = [
            {
                "name": "main/CriWare/src/sofdec/mwply/mwsfdsst",
                "target_path": "build/us/obj/CriWare/src/sofdec/mwply/mwsfdsst.o",
                "base_path": "build/us/src/CriWare/src/sofdec/mwply/mwsfdsst.o",
            },
            {
                "name": "main/kyoshin/CGame",
                "target_path": "build/us/obj/kyoshin/CGame.o",
                "base_path": "build/us/src/kyoshin/CGame.o",
            },
            {
                "name": "main/nw4r/src/g3d/g3d_scnobj",
                "target_path": "build/us/obj/nw4r/src/g3d/g3d_scnobj.o",
                "base_path": "build/us/src/nw4r/src/g3d/g3d_scnobj.o",
            },
        ]

        all_targets = ccv.select_targets(report_units, objdiff_units, objs, builds)
        self.assertEqual([t.object_name for t in all_targets], [
            "CriWare/src/sofdec/mwply/mwsfdsst.c",
            "nw4r/src/g3d/g3d_scnobj.cpp",
        ])

        cri_only = ccv.select_targets(report_units, objdiff_units, objs, builds, lib_filters=["criwareLib"])
        self.assertEqual([t.object_name for t in cri_only], ["CriWare/src/sofdec/mwply/mwsfdsst.c"])

        nw4r_glob = ccv.select_targets(report_units, objdiff_units, objs, builds, lib_filters=["libnw4r_*"])
        self.assertEqual([t.object_name for t in nw4r_glob], ["nw4r/src/g3d/g3d_scnobj.cpp"])

        unit_glob = ccv.select_targets(report_units, objdiff_units, objs, builds, unit_globs=["*mwsfdsst*"])
        self.assertEqual([t.object_name for t in unit_glob], ["CriWare/src/sofdec/mwply/mwsfdsst.c"])

        # --include-matched sweeps 100%-matched units too (e.g. kyoshin/CGame.cpp).
        with_matched = ccv.select_targets(
            report_units, objdiff_units, objs, builds, include_matched=True
        )
        self.assertEqual([t.object_name for t in with_matched], [
            "CriWare/src/sofdec/mwply/mwsfdsst.c",
            "kyoshin/CGame.cpp",
            "nw4r/src/g3d/g3d_scnobj.cpp",
        ])
        parsed = ccv.parse_args(["--include-matched", "--libs", "libmwsfdwii"])
        self.assertTrue(parsed.include_matched)


class StrictImprovementAndSelectionTests(unittest.TestCase):
    def test_strict_improvement_accepts_more_full_matches_zero_regressions(self) -> None:
        base = _ueval(
            "GC/3.0a5.2",
            [
                _fn("f1", bytes_match=True, pct=100.0, full_match=True),
                _fn("f2", bytes_match=False, pct=98.1, full_match=False),
            ],
            fuzzy=98.1,
        )
        cand = _ueval(
            "Wii/1.1",
            [
                _fn("f1", bytes_match=True, pct=100.0, full_match=True),
                _fn("f2", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=100.0,
        )
        ok, gained, regressed = ccv.is_strict_improvement(base, cand)
        self.assertTrue(ok)
        self.assertEqual(gained, ["f2"])
        self.assertEqual(regressed, [])

    def test_rejects_any_function_fuzzy_regression(self) -> None:
        base = _ueval(
            "GC/3.0a5.2",
            [
                _fn("f1", bytes_match=False, pct=95.0, full_match=False),
                _fn("f2", bytes_match=False, pct=98.0, full_match=False),
            ],
            fuzzy=96.5,
        )
        cand = _ueval(
            "Wii/1.1",
            [
                _fn("f1", bytes_match=False, pct=94.0, full_match=False),  # regressed!
                _fn("f2", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=97.0,
        )
        ok, gained, regressed = ccv.is_strict_improvement(base, cand)
        self.assertFalse(ok)
        self.assertEqual(gained, ["f2"])
        self.assertEqual(regressed, ["f1"])

    def test_rejects_lost_bytes_match_or_unpaired(self) -> None:
        base = _ueval(
            "GC/3.0a5.2",
            [
                _fn("f1", bytes_match=True, pct=99.0, full_match=False),
                _fn("f2", bytes_match=False, pct=90.0, full_match=False),
            ],
            fuzzy=94.5,
        )
        cand_bytes_lost = _ueval(
            "Wii/1.1",
            [
                _fn("f1", bytes_match=False, pct=99.0, full_match=False),
                _fn("f2", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=99.5,
        )
        ok, _, regressed = ccv.is_strict_improvement(base, cand_bytes_lost)
        self.assertFalse(ok)
        self.assertEqual(regressed, ["f1"])

        cand_unpaired = _ueval(
            "Wii/1.0a",
            [
                _fn("f1", bytes_match=True, pct=100.0, unpaired=True, full_match=False),
                _fn("f2", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=99.5,
        )
        ok2, _, regressed2 = ccv.is_strict_improvement(base, cand_unpaired)
        self.assertFalse(ok2)
        self.assertEqual(regressed2, ["f1"])

    def test_rejects_fuzzy_only_gain_without_more_full_matches(self) -> None:
        base = _ueval("GC/3.0a5.2", [_fn("f1", pct=80.0)], fuzzy=80.0)
        cand = _ueval("Wii/1.1", [_fn("f1", pct=95.0)], fuzzy=95.0)
        ok, _, _ = ccv.is_strict_improvement(base, cand)
        self.assertFalse(ok)

    def test_select_best_version_ranks_by_matched_then_fuzzy_then_preference(self) -> None:
        base = _ueval(
            "GC/3.0a5.2",
            [_fn("f1", pct=80.0), _fn("f2", pct=80.0)],
            fuzzy=80.0,
        )
        v_10 = _ueval(
            "Wii/1.0",
            [_fn("f1", bytes_match=True, pct=100.0, full_match=True), _fn("f2", pct=85.0)],
            fuzzy=92.5,
        )
        v_10a = _ueval(
            "Wii/1.0a",
            [_fn("f1", bytes_match=True, pct=100.0, full_match=True), _fn("f2", pct=85.0)],
            fuzzy=92.5,
        )
        v_11 = _ueval(
            "Wii/1.1",
            [_fn("f1", bytes_match=True, pct=100.0, full_match=True), _fn("f2", pct=90.0)],
            fuzzy=95.0,
        )
        best, gained = ccv.select_best_version(base, [v_10, v_10a, v_11])
        assert best is not None
        self.assertEqual(best.version, "Wii/1.1")
        self.assertEqual(gained, ["f1"])

        # Tie between Wii/1.0 and Wii/1.0a -> Wii/1.0a preferred over Wii/1.0.
        best2, _ = ccv.select_best_version(base, [v_10, v_10a])
        assert best2 is not None
        self.assertEqual(best2.version, "Wii/1.0a")

    def test_rejects_match_trade_same_or_higher_count_and_reports_losses(self) -> None:
        # mps_dec scenario: Wii/1.1 trades mpsdec_DecOneHd (✓->✗) for MPSDEC_DecHdMpeg1 (✗->✓).
        base = _ueval(
            "GC/3.0a5.2",
            [
                _fn("mpsdec_DecOneHd", bytes_match=True, pct=100.0, full_match=True),
                _fn("MPSDEC_DecHdMpeg1", bytes_match=False, pct=90.0, full_match=False),
                _fn("mpsdec_Other", bytes_match=False, pct=80.0, full_match=False),
            ],
            fuzzy=90.0,
        )
        cand_trade_even = _ueval(
            "Wii/1.1",
            [
                _fn("mpsdec_DecOneHd", bytes_match=False, pct=99.0, full_match=False),
                _fn("MPSDEC_DecHdMpeg1", bytes_match=True, pct=100.0, full_match=True),
                _fn("mpsdec_Other", bytes_match=False, pct=85.0, full_match=False),
            ],
            fuzzy=94.6,
        )
        ok, gained, regressed = ccv.is_strict_improvement(base, cand_trade_even)
        self.assertFalse(ok)
        self.assertEqual(gained, ["MPSDEC_DecHdMpeg1"])
        self.assertEqual(regressed, ["mpsdec_DecOneHd"])
        g2, lost2, r2 = ccv.eval_function_diff(base, cand_trade_even)
        self.assertEqual(g2, ["MPSDEC_DecHdMpeg1"])
        self.assertEqual(lost2, ["mpsdec_DecOneHd"])
        self.assertEqual(r2, ["mpsdec_DecOneHd"])

        # Even when net ✓ count increases (+2 gained, -1 lost = +1 net), loss set is non-empty -> reject!
        cand_trade_net_pos = _ueval(
            "Wii/1.0a",
            [
                _fn("mpsdec_DecOneHd", bytes_match=False, pct=99.0, full_match=False),
                _fn("MPSDEC_DecHdMpeg1", bytes_match=True, pct=100.0, full_match=True),
                _fn("mpsdec_Other", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=99.6,
        )
        ok3, gained3, reg3 = ccv.is_strict_improvement(base, cand_trade_net_pos)
        self.assertFalse(ok3)
        self.assertEqual(gained3, ["MPSDEC_DecHdMpeg1", "mpsdec_Other"])
        self.assertEqual(reg3, ["mpsdec_DecOneHd"])

    def test_tsv_and_json_report_per_function_losses(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        builds = ccv.parse_ninja_builds(SAMPLE_NINJA)
        target = ccv.TargetUnit(
            unit_name="main/CriWare/src/sofdec/mwply/mwsfdsst",
            object_name="CriWare/src/sofdec/mwply/mwsfdsst.c",
            lib="libmwsfdwii",
            helper="criwareLib",
            category="criware",
            source_path="libs/CriWare/src/sofdec/mwply/mwsfdsst.c",
            target_path="build/us/obj/CriWare/src/sofdec/mwply/mwsfdsst.o",
            base_path="build/us/src/CriWare/src/sofdec/mwply/mwsfdsst.o",
            objdiff_entry={},
            configure_obj=objs[5],
            ninja_entry=builds["build/us/src/CriWare/src/sofdec/mwply/mwsfdsst.o"],
            report_fuzzy_percent=90.0,
            report_matched_functions=1,
            report_total_functions=2,
        )
        base = _ueval(
            "GC/3.0a5.2",
            [
                _fn("mpsdec_DecOneHd", bytes_match=True, pct=100.0, full_match=True),
                _fn("MPSDEC_DecHdMpeg1", bytes_match=False, pct=80.0, full_match=False),
            ],
            fuzzy=90.0,
        )
        wii11 = _ueval(
            "Wii/1.1",
            [
                _fn("mpsdec_DecOneHd", bytes_match=False, pct=95.0, full_match=False),
                _fn("MPSDEC_DecHdMpeg1", bytes_match=True, pct=100.0, full_match=True),
            ],
            fuzzy=97.5,
        )
        res = ccv.SweepResult(
            target=target,
            current_version="GC/3.0a5.2",
            baseline=base,
            best=None,
            gained_symbols=(),
            all_evals={"GC/3.0a5.2": base, "Wii/1.1": wii11},
        )
        with tempfile.TemporaryDirectory() as td:
            tsv_p = Path(td) / "out.tsv"
            json_p = Path(td) / "out.json"
            written = ccv.write_results_tsv(tsv_p, [res], include_losses=True)
            self.assertEqual(len(written), 1)
            tsv_lines = tsv_p.read_text(encoding="utf-8").splitlines()
            hdr = tsv_lines[0].split("\t")
            row = tsv_lines[1].split("\t")
            self.assertIn("lost_symbols", hdr)
            self.assertEqual(row[hdr.index("lost_symbols")], "Wii/1.1:mpsdec_DecOneHd")

            ccv.write_json_summary(json_p, [res], ["GC/3.0a5.2", "Wii/1.1"])
            data = json.loads(json_p.read_text(encoding="utf-8"))
            r0 = data["results"][0]
            self.assertFalse(r0["strictly_improves"])
            self.assertEqual(r0["lost_symbols"], {"Wii/1.1": ["mpsdec_DecOneHd"]})
            self.assertEqual(r0["versions"]["Wii/1.1"]["gained_symbols"], ["MPSDEC_DecHdMpeg1"])
            self.assertEqual(r0["versions"]["Wii/1.1"]["lost_symbols"], ["mpsdec_DecOneHd"])
            self.assertEqual(r0["versions"]["Wii/1.1"]["regressed_symbols"], ["mpsdec_DecOneHd"])
            self.assertEqual(r0["versions"]["Wii/1.1"]["matched_symbols"], ["MPSDEC_DecHdMpeg1"])


class PatchGenerationTests(unittest.TestCase):
    def test_add_mw_version_single_line_preserves_unicode_comment(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        cgame = next(o for o in objs if o.name == "kyoshin/CGame.cpp")
        patch = ccv.make_configure_patch(SAMPLE_CONFIGURE, cgame, "Wii/1.0a")
        self.assertIn("--- configure.py\n+++ configure.py\n", patch)
        self.assertNotIn("a/configure.py", patch)
        added = [l for l in patch.splitlines() if l.startswith("+") and not l.startswith("+++")]
        removed = [l for l in patch.splitlines() if l.startswith("-") and not l.startswith("---")]
        self.assertEqual(len(added), 1)
        self.assertEqual(len(removed), 1)
        self.assertIn('mw_version="Wii/1.0a"),  # note → ✓', added[0])

    def test_replace_existing_mw_version(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        btm = next(o for o in objs if o.name == "RVL_SDK/src/revolution/bte/btm.c")
        updated = ccv.apply_configure_mw_version(SAMPLE_CONFIGURE, btm, "Wii/1.1")
        objs2, _ = ccv.parse_configure_objects(updated)
        btm2 = next(o for o in objs2 if o.name == "RVL_SDK/src/revolution/bte/btm.c")
        self.assertEqual(btm2.explicit_mw_version, "Wii/1.1")

    def test_replace_conditional_mw_version(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        lyt = next(o for o in objs if o.name == "RVL_SDK/src/revolution/hbm/lyt.cpp")
        patch = ccv.make_configure_patch(SAMPLE_CONFIGURE, lyt, "Wii/1.1")
        added = [l for l in patch.splitlines() if l.startswith("+") and not l.startswith("+++")]
        self.assertEqual(len(added), 1)
        self.assertIn('mw_version = "Wii/1.1")', added[0])

    def test_add_mw_version_multiline_object(self) -> None:
        objs, _ = ccv.parse_configure_objects(SAMPLE_CONFIGURE)
        tg = next(o for o in objs if o.name == "kyoshin/CTaskGame.cpp")
        updated = ccv.apply_configure_mw_version(SAMPLE_CONFIGURE, tg, "Wii/1.0a")
        objs2, _ = ccv.parse_configure_objects(updated)
        tg2 = next(o for o in objs2 if o.name == "kyoshin/CTaskGame.cpp")
        self.assertEqual(tg2.explicit_mw_version, "Wii/1.0a")
        patch = ccv.make_configure_patch(SAMPLE_CONFIGURE, tg, "Wii/1.0a")
        added = [l for l in patch.splitlines() if l.startswith("+") and not l.startswith("+++")]
        self.assertEqual(len(added), 1)


if __name__ == "__main__":
    unittest.main()
