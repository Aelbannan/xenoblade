"""Unit tests for tools/coop/gen_cleanup_plan.py and cleanup wave collect behavior."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop import gen_cleanup_plan as gcp
from tools.coop.land import pack, shapes, wave, wave_ops


def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _build_fixture(root: Path, waves_dir: Path) -> None:
    """Build a miniature repo fixture covering label, premangled, hubs, caps, and in-flight waves."""
    # Splits for US and JP so rename_from_jp maps lbl_eu_80520000 -> gAlphaTable, etc.
    _write(
        root / "config" / "us" / "splits.txt",
        "Sections:\n"
        "\t.data type:data align:16\n"
        "\n"
        "kyoshin/Alpha.cpp:\n"
        "\t.data start:0x80520000 end:0x80520060\n"
        "\n"
        "kyoshin/Beta.cpp:\n"
        "\t.data start:0x80520100 end:0x80520140\n",
    )
    _write(
        root / "config" / "jp" / "splits.txt",
        "Sections:\n"
        "\t.data type:data align:16\n"
        "\n"
        "kyoshin/Alpha.cpp:\n"
        "\t.data start:0x80524000 end:0x80524060\n"
        "\n"
        "kyoshin/Beta.cpp:\n"
        "\t.data start:0x80524100 end:0x80524140\n",
    )

    us_syms = (
        # Mapped via JP (rename_needed=True)
        "lbl_eu_80520000 = .data:0x80520000; // type:object size:0x20\n"
        # Unresolved label (JP also has lbl_)
        "lbl_eu_80520020 = .data:0x80520020; // type:object size:0x20\n"
        # Already has real name in US symbols.txt at same address (rename_needed=False)
        "gAlreadyNamed = .data:0x80520040; // type:object size:0x20\n"
        # Section placeholder symbol at address (must NOT be treated as real name!)
        "...bss.1 = .bss:0x80650000; // type:object size:0x4\n"
        "lbl_eu_80650000 = .bss:0x80650000; // type:object size:0x4\n"
        # Beta JP vtable label
        "lbl_eu_80520100 = .data:0x80520100; // type:object size:0x20\n"
    )
    _write(root / "config" / "us" / "symbols.txt", us_syms)
    _write(root / "config" / "eu" / "symbols.txt", us_syms)
    _write(
        root / "config" / "jp" / "symbols.txt",
        "gAlphaTable = .data:0x80524000; // type:object size:0x20\n"
        "lbl_jp_80524020 = .data:0x80524020; // type:object size:0x20\n"
        "gAlreadyNamed = .data:0x80524040; // type:object size:0x20\n"
        "__vt__5CBeta = .data:0x80524100; // type:object size:0x20\n",
    )

    # Real external header declaring CProcess (with tick declared, missingExt NOT declared)
    _write(
        root / "include" / "monolib" / "CProcess.hpp",
        "class CProcess {\n"
        "public:\n"
        "    CProcess();\n"
        "    ~CProcess();\n"
        "    void tick(int x);\n"
        "    virtual void vslotOnly();\n"
        "    static void resetAll();\n"
        "};\n",
    )

    # 1. Alpha: mixed (premangled + label via JP + label already named in US + unresolved + section placeholder)
    #    Paired header used by 1 TU (<= 3, owned!)
    _write(
        root / "src" / "kyoshin" / "Alpha.hpp",
        "class CAlpha {\n"
        "public:\n"
        "    void existing();\n"
        "};\n"
        'extern "C" void ownMissing__6CAlphaFv(CAlpha* self);\n',
    )
    _write(
        root / "src" / "kyoshin" / "Alpha.cpp",
        '#include "kyoshin/Alpha.hpp"\n'
        'extern "C" void tick__8CProcessFi(void* p, int x);\n'
        'extern "C" void __ct__8CProcessFv(void* p);\n'
        'extern "C" void vslotOnly__8CProcessFv();\n'
        'extern "C" void missingExt__8CProcessFv(void* p);\n'
        'extern "C" void noHeader__11CMissingClsFv(void* p);\n'
        "extern int lbl_eu_80520000[];\n"
        "extern int lbl_eu_80520020[];\n"
        "extern int lbl_eu_80520040[];\n"
        "extern int lbl_eu_80650000[];\n"
        "static const void* sFakeVt[] = { (const void*)vslotOnly__8CProcessFv };\n"
        "void runAlpha(CAlpha* a, void* p) {\n"
        "    __ct__8CProcessFv(p);\n"
        "    tick__8CProcessFi(p, 1);\n"
        "    tick__8CProcessFi(p, 2);\n"
        "    ownMissing__6CAlphaFv(a);\n"
        "    missingExt__8CProcessFv(p);\n"
        "    noHeader__11CMissingClsFv(p);\n"
        "    int v = lbl_eu_80520000[0] + lbl_eu_80520020[0] + lbl_eu_80520040[0] + lbl_eu_80650000[0];\n"
        "    (void)v;\n"
        "}\n",
    )

    # 2. Beta: hub paired header (included by 4 TUs > 3) -> header EXCLUDED, cpp premangled still actionable!
    _write(
        root / "src" / "kyoshin" / "Beta.hpp",
        "class CBeta {};\n"
        "extern void* lbl_eu_80520100[];\n",  # in hub header -> must NOT be scanned/owned!
    )
    _write(
        root / "src" / "kyoshin" / "Beta.cpp",
        '#include "kyoshin/Beta.hpp"\n'
        'extern "C" void resetAll__8CProcessFv();\n'
        "void runBeta() {\n"
        "    resetAll__8CProcessFv();\n"
        "    resetAll__8CProcessFv();\n"
        "}\n",
    )
    for i in range(1, 4):
        _write(root / "src" / "kyoshin" / f"BetaUser{i}.cpp", '#include "kyoshin/Beta.hpp"\nvoid u() {}\n')

    # 3. HubOnly: hits ONLY in its >3-TU hub header, 0 hits in .cpp -> must be skipped!
    _write(
        root / "src" / "kyoshin" / "HubOnly.hpp",
        'extern "C" void resetAll__8CProcessFv();\n',
    )
    _write(
        root / "src" / "kyoshin" / "HubOnly.cpp",
        '#include "kyoshin/HubOnly.hpp"\nvoid runHubOnly() {}\n',
    )
    for i in range(1, 4):
        _write(root / "src" / "kyoshin" / f"HubOnlyUser{i}.cpp", '#include "kyoshin/HubOnly.hpp"\nvoid u() {}\n')

    # 4. BigCap: > 25 premangled hits across multiple symbols -> tests capping at max_hits=25!
    big_lines = [
        'extern "C" void tick__8CProcessFi(void* p, int x);',
        'extern "C" void resetAll__8CProcessFv();',
        'extern "C" void __ct__8CProcessFv(void* p);',
        "void runBig(void* p) {",
    ]
    for k in range(14):
        big_lines.append(f"    tick__8CProcessFi(p, {k});")  # 1 decl + 14 calls = 15 hits
    for k in range(12):
        big_lines.append("    resetAll__8CProcessFv();")  # 1 decl + 12 calls = 13 hits
    for k in range(8):
        big_lines.append("    __ct__8CProcessFv(p);")  # 1 decl + 8 calls = 9 hits
    big_lines.append("}")
    _write(root / "src" / "kyoshin" / "BigCap.cpp", "\n".join(big_lines) + "\n")

    # 5. InFlightTU: actionable, but owned by an active in-flight wave -> must be skipped!
    _write(
        root / "src" / "kyoshin" / "InFlightTU.cpp",
        'extern "C" void resetAll__8CProcessFv();\nvoid runIF() { resetAll__8CProcessFv(); }\n',
    )
    w_act = waves_dir / "WACT"
    _write(w_act / "agents.json", '{"WACT-00": {"id": "a1"}}\n')
    _write(w_act / "WACT-00.files", "src/kyoshin/InFlightTU.cpp\n")

    # 6. CollectedWaveTU: was in a COLLECTED wave -> NOT in-flight -> MUST be included!
    _write(
        root / "src" / "kyoshin" / "CollectedWaveTU.cpp",
        'extern "C" void resetAll__8CProcessFv();\nvoid runCW() { resetAll__8CProcessFv(); }\n',
    )
    w_done = waves_dir / "WDONE"
    _write(w_done / "agents.json", '{"WDONE-00": {"id": "d1"}}\n')
    _write(w_done / "WDONE-00.files", "src/kyoshin/CollectedWaveTU.cpp\n")
    _write(w_done / wave.COLLECTED_MARKER, "done\n")

    # 7. CleanTU: zero actionable hits -> skipped!
    _write(root / "src" / "kyoshin" / "CleanTU.cpp", "int cleanFn(int x) { return x + 1; }\n")

    unit_names = [
        "Alpha", "Beta", "BetaUser1", "BetaUser2", "BetaUser3",
        "HubOnly", "HubOnlyUser1", "HubOnlyUser2", "HubOnlyUser3",
        "BigCap", "InFlightTU", "CollectedWaveTU", "CleanTU",
    ]
    _write(
        root / "objdiff.json",
        json.dumps(
            {
                "units": [
                    {"name": f"main/kyoshin/{nm}", "metadata": {"source_path": f"src/kyoshin/{nm}.cpp"}}
                    for nm in unit_names
                ]
            }
        ),
    )
    _write(
        root / "build" / "us" / "report.json",
        json.dumps(
            {
                "units": [
                    {
                        "name": "main/kyoshin/Alpha",
                        "functions": [{"name": "runAlpha__FP6CAlphaPv", "size": 64, "fuzzy_match_percent": 100.0}],
                    },
                    {
                        "name": "main/kyoshin/Beta",
                        "functions": [{"name": "runBeta__Fv", "size": 32, "fuzzy_match_percent": 100.0}],
                    },
                    {
                        "name": "main/kyoshin/BigCap",
                        "functions": [{"name": "runBig__FPv", "size": 256, "fuzzy_match_percent": 100.0}],
                    },
                    {
                        "name": "main/kyoshin/CollectedWaveTU",
                        "functions": [{"name": "runCW__Fv", "size": 24, "fuzzy_match_percent": 100.0}],
                    },
                ]
            }
        ),
    )


class CleanupPlanGeneratorTests(unittest.TestCase):
    def test_build_plan_kinds_hubs_inflight_capping_and_ranking(self) -> None:
        with tempfile.TemporaryDirectory() as td:
            root = Path(td) / "repo"
            waves_dir = Path(td) / "waves"
            _build_fixture(root, waves_dir)

            plan = gcp.build_plan(root, waves_dir=waves_dir, hub_threshold=3, max_hits=25)

            # Top-level schema invariants
            self.assertEqual(plan["schema_version"], 1)
            self.assertEqual(plan["plan_kind"], "cleanup")
            self.assertIs(plan["skip_matched"], False)
            self.assertIs(plan["preserve_order"], True)
            self.assertEqual(plan["hub_includer_threshold"], 3)
            self.assertEqual(plan["max_hits_per_task"], 25)
            self.assertEqual(plan["in_flight_waves"], ["WACT"])
            self.assertEqual(plan["total_skipped_in_flight_units"], 1)
            self.assertEqual(
                [u["unit"] for u in plan["skipped_in_flight_units"]],
                ["main/kyoshin/InFlightTU"],
            )

            # Ranking: BigCap (37 actionable) > Alpha (11 actionable) > Beta (3) > CollectedWaveTU (2)
            # HubOnly, InFlightTU, CleanTU, and BetaUser*/HubOnlyUser* are excluded.
            units = [e["unit"] for e in plan["functions"]]
            self.assertEqual(
                units,
                [
                    "main/kyoshin/BigCap",
                    "main/kyoshin/Alpha",
                    "main/kyoshin/Beta",
                    "main/kyoshin/CollectedWaveTU",
                ],
            )

            # 1) BigCap: capped at <= 25 hits (15 tick + 9 __ct__ = 24 <= 25; 13 resetAll skipped for cap)
            big = plan["functions"][0]
            self.assertEqual(big["root_cause"], "cleanup_premangled")
            self.assertEqual(big["actionable_hits"], 37)
            self.assertTrue(big["capped"])
            self.assertLessEqual(big["capped_hits"], 25)
            self.assertEqual(big["capped_hits"], 24)
            self.assertEqual(big["renames"], [])
            self.assertIn("ban:premangled", big["target_counters"])
            self.assertIn("ban:premangled_c_decl", big["target_counters"])
            self.assertIn("mangled_c", big["target_counters"])
            self.assertIn(gcp.PLAN_ACCEPTANCE_CORE, big["plan_acceptance"])

            # 2) Alpha: mixed premangled + label (JP rename + US already-named; unresolved & ...bss.1 ignored)
            alpha = plan["functions"][1]
            self.assertEqual(alpha["root_cause"], "cleanup_mixed")
            self.assertEqual(alpha["header_path"], "src/kyoshin/Alpha.hpp")
            self.assertEqual(alpha["owned_files"], ["src/kyoshin/Alpha.cpp", "src/kyoshin/Alpha.hpp"])
            self.assertEqual(alpha["renames"], ["lbl_eu_80520000=gAlphaTable"])
            self.assertEqual(alpha["blocked_external_premangled_count"], 1)  # missingExt__8CProcessFv
            self.assertEqual(alpha["blocked_vtable_slot_premangled_count"], 1)  # vslotOnly__8CProcessFv
            self.assertIn("label", alpha["target_counters"])
            self.assertIn("ban:premangled", alpha["target_counters"])
            self.assertIn("/tmp/xb/plans/<task>.renames", alpha["plan_acceptance"])
            self.assertIn("--pair-alias lbl_eu_80520000=gAlphaTable", alpha["plan_acceptance"])

            lbl_by_name = {x["label"]: x for x in alpha["label_items"]}
            self.assertEqual(set(lbl_by_name), {"lbl_eu_80520000", "lbl_eu_80520040"})
            self.assertTrue(lbl_by_name["lbl_eu_80520000"]["rename_needed"])
            self.assertEqual(lbl_by_name["lbl_eu_80520000"]["proposed_name"], "gAlphaTable")
            self.assertFalse(lbl_by_name["lbl_eu_80520040"]["rename_needed"])
            self.assertEqual(lbl_by_name["lbl_eu_80520040"]["proposed_name"], "gAlreadyNamed")
            self.assertNotIn("lbl_eu_80520020", lbl_by_name)
            self.assertNotIn("lbl_eu_80650000", lbl_by_name)

            pm_by_sym = {x["symbol"]: x for x in alpha["premangled_items"]}
            self.assertEqual(set(pm_by_sym), {"tick__8CProcessFi", "__ct__8CProcessFv", "ownMissing__6CAlphaFv"})
            self.assertTrue(pm_by_sym["tick__8CProcessFi"]["member_declared"])
            self.assertEqual(pm_by_sym["tick__8CProcessFi"]["header_path"], "include/monolib/CProcess.hpp")
            self.assertTrue(pm_by_sym["__ct__8CProcessFv"]["member_declared"])
            self.assertFalse(pm_by_sym["ownMissing__6CAlphaFv"]["member_declared"])
            self.assertTrue(pm_by_sym["ownMissing__6CAlphaFv"]["header_owned"])

            # 3) Beta: hub paired header (>3 TUs) excluded from owned_files & proposed_edits, cpp still included
            beta = plan["functions"][2]
            self.assertIsNone(beta["header_path"])
            self.assertEqual(beta["excluded_header"], "src/kyoshin/Beta.hpp")
            self.assertEqual(beta["excluded_header_includers"], 4)
            self.assertEqual(beta["owned_files"], ["src/kyoshin/Beta.cpp"])
            self.assertEqual([ed["file"] for ed in beta["proposed_edits"]], ["src/kyoshin/Beta.cpp"])
            self.assertEqual(beta["label_items"], [])  # lbl in Beta.hpp was NOT scanned!
            self.assertIn("hub header", beta["collateral_note"])

            # CLI writes valid JSON cleanly
            out_path = root / "out" / "cleanup_plan.json"
            rc = gcp.main(["--root", str(root), "--waves-dir", str(waves_dir), "--out", str(out_path)])
            self.assertEqual(rc, 0)
            loaded = json.loads(out_path.read_text(encoding="utf-8"))
            self.assertEqual(loaded["total_units"], 4)


class CleanupWaveIntegrationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name) / "repo"
        self.waves_dir = Path(self.tmp.name) / "waves"
        self.plans_dir = Path(self.tmp.name) / "plans"
        self.packs_dir = Path(self.tmp.name) / "packs"
        self.orch_dir = Path(self.tmp.name) / "orch"
        self.hist_path = Path(self.tmp.name) / "hist.jsonl"
        self.patches = [
            mock.patch.object(wave, "ROOT", self.root),
            mock.patch.object(pack, "ROOT", self.root),
            mock.patch.object(wave, "WAVES", self.waves_dir),
            mock.patch.object(wave, "PLANS", self.plans_dir),
            mock.patch.object(wave, "PACKS", self.packs_dir),
            mock.patch.object(wave, "HISTORY", self.hist_path),
            mock.patch.object(wave_ops, "ORCH", self.orch_dir),
            mock.patch.object(shapes, "HISTORY", self.hist_path),
            mock.patch.object(shapes, "REGISTRY", Path(self.tmp.name) / "shapes.json"),
            mock.patch.object(shapes, "EXAMPLES", Path(self.tmp.name) / "examples"),
        ]
        for p in self.patches:
            p.start()
        pack._INCLUDER_CACHE.clear()
        self.plans_dir.mkdir(parents=True)

    def tearDown(self) -> None:
        for p in self.patches:
            p.stop()
        pack._INCLUDER_CACHE.clear()
        self.tmp.cleanup()

    def test_select_prep_and_collect_cleanup_wave_end_to_end(self) -> None:
        _build_fixture(self.root, self.waves_dir)
        plan_path = self.root / "cleanup_plan.json"
        gcp.main(["--root", str(self.root), "--waves-dir", str(self.waves_dir), "--out", str(plan_path)])

        picked = wave.select("WC1", n=10, pool="plan", plan_path=plan_path, dry=False)
        # preserve_order keeps ranked order: BigCap, Alpha, Beta, CollectedWaveTU
        self.assertEqual(
            [r["unit"] for r in picked],
            ["kyoshin/BigCap", "kyoshin/Alpha", "kyoshin/Beta", "kyoshin/CollectedWaveTU"],
        )

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]), \
             mock.patch.object(pack, "_hexdiff", return_value="DIFF"):
            wave.prep("WC1")

        # Verify Beta's 4-TU hub header is NOT in WC1-02.files (hub_includer_threshold=3 honored!)
        beta_files = (self.waves_dir / "WC1" / "WC1-02.files").read_text().splitlines()
        self.assertEqual(beta_files, ["src/kyoshin/Beta.cpp"])
        beta_pack = (self.packs_dir / "WC1-02.md").read_text()
        self.assertIn("included by 4 TUs > 3", beta_pack)
        self.assertIn(gcp.PLAN_ACCEPTANCE_CORE, beta_pack)

        # Verify Alpha's pack has concrete .renames path & --pair-alias
        alpha_pack = (self.packs_dir / "WC1-01.md").read_text()
        self.assertIn("/tmp/xb/plans/WC1-01.renames", alpha_pack)
        self.assertIn("--pair-alias lbl_eu_80520000=gAlphaTable", alpha_pack)

        # Simulate worker outcomes for collect():
        # WC1-00 (BigCap): counter-neutral rewrite (real code changed, 0 targeted counter decrease) -> DROP!
        big_p = self.root / "src" / "kyoshin" / "BigCap.cpp"
        big_p.write_text(big_p.read_text() + "int harmlessHelper(int z) { return z + 1; }\n")
        (self.waves_dir / "WC1" / "WC1-00.result").write_text("DONE WC1-00: neutral edit\n")
        (self.plans_dir / "WC1-00.renames").write_text("lbl_eu_80520000=gAlphaTable\n")

        # WC1-01 (Alpha): decreases label AND introduces ban:hand_vtable (+1) -> HOLD!
        alpha_p = self.root / "src" / "kyoshin" / "Alpha.cpp"
        alpha_p.write_text(alpha_p.read_text().replace("lbl_eu_80520000", "__vt__6CAlpha"))
        (self.waves_dir / "WC1" / "WC1-01.result").write_text("DONE WC1-01: bad hand vtable\n")

        # WC1-02 (Beta): genuinely replaces premangled extern + calls with real header & call -> REVIEW!
        beta_p = self.root / "src" / "kyoshin" / "Beta.cpp"
        beta_p.write_text(
            '#include "kyoshin/Beta.hpp"\n'
            '#include "monolib/CProcess.hpp"\n'
            "void runBeta() {\n"
            "    CProcess::resetAll();\n"
            "    CProcess::resetAll();\n"
            "}\n"
        )
        (self.waves_dir / "WC1" / "WC1-02.result").write_text("DONE WC1-02: replaced resetAll\n")

        # WC1-03 (CollectedWaveTU): no change -> DROP!
        (self.waves_dir / "WC1" / "WC1-03.result").write_text("BLOCKED WC1-03: other: noop\n")

        with mock.patch.object(wave.ledger, "unledgered", return_value=[]):
            rows = wave.collect("WC1")

        by_task = {r["task"]: r for r in rows}
        self.assertEqual(by_task["WC1-00"]["verdict"], "drop")
        self.assertIn("no targeted counter decrease", by_task["WC1-00"]["flags"])
        self.assertFalse((self.plans_dir / "WC1-00.patch").exists())
        self.assertFalse((self.plans_dir / "WC1-00.renames").exists())

        self.assertEqual(by_task["WC1-01"]["verdict"], "hold")
        self.assertIn("ban:hand_vtable +", by_task["WC1-01"]["flags"])
        self.assertTrue((self.plans_dir / "held" / "WC1-01.patch").is_file())

        self.assertEqual(by_task["WC1-02"]["verdict"], "review")
        self.assertIn("ban:premangled -3", by_task["WC1-02"]["flags"])
        self.assertTrue((self.plans_dir / "WC1-02.patch").is_file())

        self.assertEqual(by_task["WC1-03"]["verdict"], "drop")
        self.assertIn("no change", by_task["WC1-03"]["flags"])


class LiveArtifactTests(unittest.TestCase):
    def test_generated_cleanup_plan_invariants(self) -> None:
        plan_path = gcp.OUT_PATH
        if not plan_path.is_file():
            self.skipTest("docs/evidence/cleanup/cleanup_plan.json not generated")
        plan = json.loads(plan_path.read_text(encoding="utf-8"))
        self.assertEqual(plan["schema_version"], 1)
        self.assertEqual(plan["plan_kind"], "cleanup")
        self.assertIs(plan["skip_matched"], False)
        self.assertIs(plan["preserve_order"], True)
        self.assertEqual(plan["hub_includer_threshold"], 3)
        self.assertGreater(plan["total_units"], 0)
        self.assertEqual(plan["total_units"], len(plan["functions"]))

        # Verify ranking by (-actionable_hits, -capped_hits, unit)
        keys = [(-e["actionable_hits"], -e["capped_hits"], e["unit"]) for e in plan["functions"]]
        self.assertEqual(keys, sorted(keys))

        # Verify per-entry invariants
        for e in plan["functions"]:
            self.assertGreater(e["actionable_hits"], 0)
            self.assertGreater(e["capped_hits"], 0)
            # Capped at <= max_hits unless a single symbol exceeds max_hits
            if len(e["label_items"]) + len(e["premangled_items"]) > 1:
                self.assertLessEqual(e["capped_hits"], plan["max_hits_per_task"])
            self.assertTrue(e["target_counters"], f"missing target_counters for {e['unit']}")
            self.assertIn(gcp.PLAN_ACCEPTANCE_CORE, e["plan_acceptance"])
            if e["header_path"] is not None:
                self.assertIsNone(e["excluded_header"])
            if e["renames"]:
                self.assertIn("/tmp/xb/plans/<task>.renames", e["plan_acceptance"])
                self.assertIn("--pair-alias", e["plan_acceptance"])


if __name__ == "__main__":
    unittest.main()
