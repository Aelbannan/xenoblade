"""Unit tests for tools/coop/gen_rtti_plan.py."""
from __future__ import annotations

import json
import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from tools.coop import gen_rtti_plan as grp
from tools.coop.land import pack, wave


def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _make_minimal_elf32_be(defined_symbols: list[str]) -> bytes:
    """Build a minimal valid big-endian ELF32 object containing *defined_symbols*."""
    strtab = bytearray(b"\x00")
    offsets: list[int] = []
    for nm in defined_symbols:
        offsets.append(len(strtab))
        strtab.extend(nm.encode("latin1") + b"\x00")
    # Pad strtab to 4 bytes
    while len(strtab) % 4:
        strtab.append(0)

    # Symtab: index 0 (null) + 1 entry per defined symbol (shndx=1)
    symtab = bytearray(b"\x00" * 16)
    for off in offsets:
        symtab.extend(struct.pack(">IIIBBH", off, 0, 4, 0x11, 0, 1))

    # Layout: 52-byte ELF header | strtab | symtab | 3 section headers (null, strtab, symtab)
    strtab_off = 52
    symtab_off = strtab_off + len(strtab)
    shoff = symtab_off + len(symtab)

    ehdr = (
        b"\x7fELF\x01\x02\x01" + b"\x00" * 9
        + struct.pack(">HHIIIIIHHHHHH", 1, 20, 1, 0, 0, shoff, 0, 52, 0, 0, 40, 3, 0)
    )
    sh_null = struct.pack(">IIIIIIIIII", 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)
    sh_str = struct.pack(">IIIIIIIIII", 0, 3, 0, 0, strtab_off, len(strtab), 0, 0, 1, 0)
    sh_sym = struct.pack(">IIIIIIIIII", 0, 2, 0, 0, symtab_off, len(symtab), 1, 1, 4, 16)
    return ehdr + bytes(strtab) + bytes(symtab) + sh_null + sh_str + sh_sym


def _build_fixture(root: Path) -> None:
    """Build a miniature repo fixture exercising tasks, hub_units, ordering, and rename-only."""
    _write(
        root / "config" / "us" / "splits.txt",
        "Sections:\n"
        "\t.rodata type:rodata align:32\n"
        "\t.data type:data align:16\n"
        "\t.sdata type:data align:16\n"
        "\n"
        "kyoshin/Alpha.cpp:\n"
        "\t.data start:0x80520000 end:0x80520040\n"
        "\n"
        "kyoshin/Beta.cpp:\n"
        "\t.data start:0x80520100 end:0x80520160\n"
        "\t.sdata start:0x80661000 end:0x80661020\n"
        "\n"
        "kyoshin/Gamma.cpp:\n"
        "\t.data start:0x80520200 end:0x80520240\n"
        "\n"
        "kyoshin/HubUnit.cpp:\n"
        "\t.data start:0x80520300 end:0x80520340\n"
        "\n"
        "kyoshin/AlreadyReal.cpp:\n"
        "\t.data start:0x80520400 end:0x80520440\n",
    )
    _write(
        root / "config" / "jp" / "splits.txt",
        "Sections:\n"
        "\t.rodata type:rodata align:32\n"
        "\t.data type:data align:16\n"
        "\t.sdata type:data align:16\n"
        "\n"
        "kyoshin/Alpha.cpp:\n"
        "\t.data start:0x80524000 end:0x80524040\n"
        "\n"
        "kyoshin/Beta.cpp:\n"
        "\t.data start:0x80524100 end:0x80524160\n"
        "\t.sdata start:0x80664000 end:0x80664020\n"
        "\n"
        "kyoshin/Gamma.cpp:\n"
        "\t.data start:0x80524200 end:0x80524240\n"
        "\n"
        "kyoshin/HubUnit.cpp:\n"
        "\t.data start:0x80524300 end:0x80524340\n"
        "\n"
        "kyoshin/AlreadyReal.cpp:\n"
        "\t.data start:0x80524400 end:0x80524440\n",
    )

    us_syms = (
        # Alpha: 1 class, 2 label hits, -RTTI off, hand_vtable
        "lbl_eu_80520000 = .data:0x80520000; // type:object size:0x20\n"
        "lbl_eu_80520020 = .data:0x80520020; // type:object size:0x14\n"
        # Beta: 2 classes, 5 label hits, byte_blob + data_vtables.hpp
        "lbl_eu_80520100 = .data:0x80520100; // type:object size:0x20\n"
        "lbl_eu_80520120 = .data:0x80520120; // type:object size:0x20\n"
        "lbl_eu_80661000 = .sdata:0x80661000; // type:object size:0x8\n"
        # Gamma: 1 class, 4 label hits (should sort BEFORE Alpha!)
        "lbl_eu_80520200 = .data:0x80520200; // type:object size:0x20\n"
        # HubUnit: 1 class defined in header shared by 4 TUs (>3)
        "lbl_eu_80520300 = .data:0x80520300; // type:object size:0x20\n"
        # AlreadyReal: 0 hits, 0 bans, vtable already emitted in ELF .o
        "lbl_eu_80520400 = .data:0x80520400; // type:object size:0x20\n"
    )
    _write(root / "config" / "us" / "symbols.txt", us_syms)
    _write(root / "config" / "eu" / "symbols.txt", us_syms)
    _write(
        root / "config" / "jp" / "symbols.txt",
        "__vt__6CAlpha = .data:0x80524000; // type:object size:0x20\n"
        "CAlpha_hierarchy = .data:0x80524020; // type:object size:0x14\n"
        "__vt__Q22cf5CBeta = .data:0x80524100; // type:object size:0x20\n"
        "__vt__Q22cf8CBetaSub = .data:0x80524120; // type:object size:0x20\n"
        "__RTTI__Q22cf5CBeta = .sdata:0x80664000; // type:object size:0x8\n"
        "__vt__6CGamma = .data:0x80524200; // type:object size:0x20\n"
        "__vt__8CHubBase = .data:0x80524300; // type:object size:0x20\n"
        "__vt__11CAlreadyRel = .data:0x80524400; // type:object size:0x20\n",
    )

    _write(
        root / "configure.py",
        'Object(NonMatching, "kyoshin/Alpha.cpp", extra_cflags=["-RTTI off"])\n'
        'Object(NonMatching, "kyoshin/Beta.cpp")\n'
        'Object(NonMatching, "kyoshin/Gamma.cpp")\n'
        'Object(NonMatching, "kyoshin/HubUnit.cpp", extra_cflags=["-RTTI off"])\n'
        'Object(Matching, "kyoshin/AlreadyReal.cpp")\n',
    )

    _write(
        root / "libs" / "monolib" / "include" / "monolib" / "data_vtables.hpp",
        'extern "C" void* __RTTI__10IWorkEvent;\n'
        'extern "C" void wkUpdate__11CWorkThreadFv();\n',
    )

    # Alpha: 1 class, 2 label hits, hand_vtable
    _write(
        root / "src" / "kyoshin" / "Alpha.hpp",
        "class CAlpha {};\nextern void* lbl_eu_80520000[];\n",
    )
    _write(
        root / "src" / "kyoshin" / "Alpha.cpp",
        '#include "kyoshin/Alpha.hpp"\n'
        "extern void* __RTTI__6CAlpha;\n"
        "void f() { void* p = lbl_eu_80520000; }\n",
    )

    # Beta: 2 classes, 5 label hits, byte_blob + data_vtables.hpp
    _write(
        root / "src" / "kyoshin" / "Beta.hpp",
        "namespace cf { class CBeta {}; class CBetaSub {}; }\n",
    )
    _write(
        root / "src" / "kyoshin" / "Beta.cpp",
        '#include "kyoshin/Beta.hpp"\n'
        '#include "monolib/data_vtables.hpp"\n'
        "u8 rawBlob[4] = {1, 2, 3, 4};\n"
        "void* g1 = lbl_eu_80520100;\n"
        "void* g2 = lbl_eu_80520100;\n"
        "void* g3 = lbl_eu_80520120;\n"
        "void* g4 = lbl_eu_80520120;\n"
        "void* g5 = lbl_eu_80661000;\n"
        "void* g6 = &__RTTI__10IWorkEvent;\n"
        "void* g7 = (void*)&wkUpdate__11CWorkThreadFv;\n",
    )

    # Gamma: 1 class, 4 label hits
    _write(
        root / "src" / "kyoshin" / "Gamma.hpp",
        "class CGamma {};\n",
    )
    _write(
        root / "src" / "kyoshin" / "Gamma.cpp",
        '#include "kyoshin/Gamma.hpp"\n'
        "void* a = lbl_eu_80520200;\n"
        "void* b = lbl_eu_80520200;\n"
        "void* c = lbl_eu_80520200;\n"
        "void* d = lbl_eu_80520200;\n",
    )

    # HubUnit: class CHubBase defined in HubUnit.hpp, included by 4 TUs (>3)
    _write(
        root / "src" / "kyoshin" / "HubUnit.hpp",
        "class CHubBase {};\n",
    )
    _write(
        root / "src" / "kyoshin" / "HubUnit.cpp",
        '#include "kyoshin/HubUnit.hpp"\n'
        "void* h = lbl_eu_80520300;\n",
    )
    for i in range(1, 4):
        _write(
            root / "src" / "kyoshin" / f"HubUser{i}.cpp",
            '#include "kyoshin/HubUnit.hpp"\n',
        )

    # AlreadyReal: 0 hits, 0 bans, vtable already defined in compiled .o
    _write(root / "src" / "kyoshin" / "AlreadyReal.hpp", "class CAlreadyRel { virtual ~CAlreadyRel(); };\n")
    _write(root / "src" / "kyoshin" / "AlreadyReal.cpp", '#include "kyoshin/AlreadyReal.hpp"\n')
    obj_path = root / "build" / "us" / "src" / "kyoshin" / "AlreadyReal.o"
    obj_path.parent.mkdir(parents=True, exist_ok=True)
    obj_path.write_bytes(_make_minimal_elf32_be(["__vt__11CAlreadyRel"]))

    # objdiff.json so rename_from_jp's faithful_label_hits counts match real repo behavior
    _write(
        root / "objdiff.json",
        json.dumps(
            {
                "units": [
                    {"name": f"main/kyoshin/{nm}", "metadata": {"source_path": f"src/kyoshin/{nm}.cpp"}}
                    for nm in ("Alpha", "Beta", "Gamma", "HubUnit", "AlreadyReal")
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
                        "functions": [
                            {"name": "helper__6CAlphaFv", "size": 32, "fuzzy_match_percent": 100.0},
                            {"name": "__dt__6CAlphaFv", "size": 64, "fuzzy_match_percent": 100.0},
                        ],
                    },
                    {
                        "name": "main/kyoshin/Beta",
                        "functions": [
                            {"name": "__ct__Q22cf5CBetaFv", "size": 96, "fuzzy_match_percent": 95.0},
                        ],
                    },
                    {
                        "name": "main/kyoshin/Gamma",
                        "functions": [
                            {"name": "__ct__6CGammaFv", "size": 48, "fuzzy_match_percent": 100.0},
                        ],
                    },
                    {
                        "name": "main/kyoshin/HubUnit",
                        "functions": [
                            {"name": "__dt__8CHubBaseFv", "size": 40, "fuzzy_match_percent": 100.0},
                        ],
                    },
                ]
            }
        ),
    )


class DemangleTests(unittest.TestCase):
    def test_demangle_vtable_and_rtti(self) -> None:
        self.assertEqual(grp.demangle_vtable_or_rtti("__vt__11CKizunagram"), "CKizunagram")
        self.assertEqual(grp.demangle_vtable_or_rtti("__vt__Q22UI13CPassiveSkill"), "UI::CPassiveSkill")
        self.assertEqual(
            grp.demangle_vtable_or_rtti("__vt__25reslist<Q27CETrail5POINT>"),
            "reslist<CETrail::POINT>",
        )
        self.assertEqual(
            grp.demangle_vtable_or_rtti("__RTTI__26CTTask<16CUIBattleManager>"),
            "CTTask<CUIBattleManager>",
        )
        self.assertEqual(
            grp.demangle_vtable_or_rtti("__vt__Q223@unnamed@CWorkRoot_cpp@15CWorkRootThread"),
            "@unnamed@CWorkRoot_cpp@::CWorkRootThread",
        )
        # Tolerate known JP hand-mangling length typos
        self.assertEqual(grp.demangle_vtable_or_rtti("__RTTI__Q22cf5CfResImpl"), "cf::CfResImpl")
        self.assertEqual(grp.demangle_vtable_or_rtti("__RTTI__4CScnItem"), "CScnItem")
        self.assertEqual(grp.demangle_vtable_or_rtti("__vt__Q22cf10CVS_THREAD_ORDER"), "cf::CVS_THREAD_ORDER")
        self.assertIsNone(grp.demangle_vtable_or_rtti("plain_c_ident"))

    def test_demangle_hierarchy_typestr_and_outer_class(self) -> None:
        idx = {"cf_CfCamEvent": "cf::CfCamEvent", "CTTask_IUIWindow": "CTTask<IUIWindow>"}
        self.assertEqual(grp.demangle_jp_class("cf_CfCamEvent_hierarchy", "rtti_hierarchy", idx), "cf::CfCamEvent")
        self.assertEqual(grp.demangle_jp_class("CTTask_IUIWindow_typestr", "rtti_typestr", idx), "CTTask<IUIWindow>")
        self.assertEqual(
            grp.demangle_jp_class("_unnamed_Foo_cpp_CBar_typestr", "rtti_typestr", {}),
            "@unnamed@Foo_cpp@::CBar",
        )
        self.assertIsNone(grp.demangle_jp_class("instance$1234", "local_static", idx))

        self.assertEqual(grp.outer_class_name("CUIWindowManager::CTest"), "CUIWindowManager")
        self.assertEqual(grp.outer_class_name("cf::CtrlMoveNpc"), "CtrlMoveNpc")
        self.assertIsNone(grp.outer_class_name("reslist<CETrail::POINT>"))
        self.assertIsNone(grp.outer_class_name("@unnamed@CWorkRoot_cpp@::CWorkRootThread"))


class PlanGeneratorFixtureTests(unittest.TestCase):
    def test_build_plan_ordering_hubs_bans_and_schema(self) -> None:
        with TemporaryDirectory() as td:
            root = Path(td)
            _build_fixture(root)
            plan = grp.build_plan(root)

            # Schema & TU-wide flags matching wave select --pool plan
            self.assertEqual(plan["schema_version"], 1)
            self.assertEqual(plan["plan_kind"], "rtti_real")
            self.assertIs(plan["skip_matched"], False)
            self.assertEqual(plan["hub_includer_threshold"], 3)

            # Ordering: fewest classes, then most label hits removed -> Gamma (1, 4), Alpha (1, 2), Beta (2, 5)
            task_units = [e["unit"] for e in plan["functions"]]
            self.assertEqual(
                task_units,
                ["main/kyoshin/Gamma", "main/kyoshin/Alpha", "main/kyoshin/Beta"],
            )

            # Hub exclusion (> 3 TUs)
            self.assertEqual([h["unit"] for h in plan["hub_units"]], ["main/kyoshin/HubUnit"])
            hub = plan["hub_units"][0]
            self.assertEqual(hub["max_header_includers"], 4)
            self.assertTrue(hub["rtti_off"])
            self.assertEqual(hub["hub_headers"][0]["header"], "src/kyoshin/HubUnit.hpp")

            # Rename-only already-emitted unit skipped out of functions & hub_units
            self.assertEqual([r["unit"] for r in plan["rename_only_units"]], ["main/kyoshin/AlreadyReal"])

            # Per-unit details: Alpha
            alpha = plan["functions"][1]
            self.assertEqual(alpha["symbol"], "__dt__6CAlphaFv")
            self.assertEqual(alpha["classes"], ["CAlpha"])
            self.assertTrue(alpha["rtti_off"])
            self.assertEqual(alpha["hand_vtable_count"], 1)
            self.assertEqual(alpha["faithful_label_hits"], 2)
            self.assertEqual(
                alpha["renames"],
                ["lbl_eu_80520000=__vt__6CAlpha", "lbl_eu_80520020=CAlpha_hierarchy"],
            )
            self.assertIn("configure.py", alpha["plan_acceptance"])
            self.assertIn("/tmp/xb/plans/<task>.renames", alpha["plan_acceptance"])
            self.assertIn("do NOT edit `config/`", alpha["plan_acceptance"])
            self.assertIn("--pair-alias", alpha["plan_acceptance"])
            self.assertIn("do NOT edit `config/`", plan["plan_rule"])
            self.assertNotIn("rename the symbols in", plan["plan_rule"])
            self.assertNotIn("rename symbols in", alpha["plan_acceptance"])

            # Per-unit details: Beta (byte_blob + data_vtables.hpp externs + 2 classes)
            beta = plan["functions"][2]
            self.assertEqual(beta["classes"], ["cf::CBeta", "cf::CBetaSub"])
            self.assertEqual(beta["class_count"], 2)
            self.assertFalse(beta["rtti_off"])
            self.assertEqual(beta["hand_vtable_count"], 1)
            self.assertEqual(beta["byte_blob_count"], 1)
            self.assertTrue(beta["includes_data_vtables"])
            self.assertEqual(beta["data_vtables_extern_count"], 2)
            self.assertEqual(beta["data_vtables_externs"], ["__RTTI__10IWorkEvent", "wkUpdate__11CWorkThreadFv"])
            self.assertEqual(beta["faithful_label_hits"], 5)

            # Reduction totals (Alpha hand_vtable=1 + Beta hand_vtable=1 via __RTTI__10IWorkEvent)
            tr = plan["expected_reductions"]["tasks"]
            self.assertEqual(tr["units"], 3)
            self.assertEqual(tr["faithful_label_hits"], 11)
            self.assertEqual(tr["hand_vtable"], 2)
            self.assertEqual(tr["byte_blob"], 1)
            self.assertEqual(tr["data_vtables_externs"], 2)
            self.assertEqual(tr["rtti_off_units"], 1)

            # CLI writes valid JSON cleanly
            out_path = root / "out" / "rtti_plan.json"
            rc = grp.main(["--root", str(root), "--out", str(out_path)])
            self.assertEqual(rc, 0)
            loaded = json.loads(out_path.read_text(encoding="utf-8"))
            self.assertEqual(loaded["total_units"], 3)

    def test_repo_root_relative_include_hub_detection(self) -> None:
        """Headers included via repo-root path like `libs/monolib/src/...` are counted accurately."""
        with TemporaryDirectory() as td:
            root = Path(td)
            _write(root / "libs" / "monolib" / "src" / "scn" / "CModel.hpp", "class CModel {};\n")
            for i in range(4):
                _write(
                    root / "src" / "kyoshin" / f"Use{i}.cpp",
                    '#include "libs/monolib/src/scn/CModel.hpp"\n',
                )
            counts, defs = grp.scan_headers(root)
            self.assertEqual(counts["libs/monolib/src/scn/CModel.hpp"], 4)
            self.assertEqual(defs["CModel"], [("libs/monolib/src/scn/CModel.hpp", 4)])

    def test_wave_plan_entry_allowed_on_generated_entries(self) -> None:
        with TemporaryDirectory() as td:
            root = Path(td)
            _build_fixture(root)
            plan = grp.build_plan(root)
            inc_counts = pack.header_includer_counts(root, refresh=True)
            for entry in plan["functions"]:
                uc = entry["unit"].removeprefix("main/")
                owned, _, _ = pack.owned_files(uc, root=root, counts=inc_counts)
                self.assertTrue(
                    wave._plan_entry_allowed(
                        entry,
                        owned,
                        inc_counts,
                        causes_filter=None,
                        include_mechanical=True,
                    ),
                    f"entry rejected by wave._plan_entry_allowed: {entry['unit']}",
                )


class LiveArtifactTests(unittest.TestCase):
    def test_generated_rtti_plan_invariants(self) -> None:
        plan_path = grp.OUT_PATH
        if not plan_path.is_file():
            self.skipTest("docs/evidence/rtti/rtti_plan.json not generated")
        plan = json.loads(plan_path.read_text(encoding="utf-8"))
        self.assertEqual(plan["schema_version"], 1)
        self.assertEqual(plan["plan_kind"], "rtti_real")
        self.assertIs(plan["skip_matched"], False)
        self.assertGreater(plan["total_units"], 0)
        self.assertGreater(plan["total_hub_units"], 0)
        self.assertEqual(plan["total_units"], len(plan["functions"]))
        self.assertEqual(plan["total_hub_units"], len(plan["hub_units"]))

        # Verify ordering by (fewest classes, most label hits removed)
        keys = [(e["class_count"], -e["faithful_label_hits"]) for e in plan["functions"]]
        self.assertEqual(keys, sorted(keys))

        # Verify every entry has valid rename format & required acceptance clauses
        for e in plan["functions"]:
            self.assertTrue(e["renames"], f"empty renames for {e['unit']}")
            for r in e["renames"]:
                self.assertIn("=", r)
                old, new = r.split("=", 1)
                self.assertTrue(old.startswith("lbl_"))
                self.assertTrue(new)
            self.assertIn("/tmp/xb/plans/<task>.renames", e["plan_acceptance"])
            self.assertIn("do NOT edit `config/`", e["plan_acceptance"])
            self.assertIn("--pair-alias", e["plan_acceptance"])
            self.assertNotIn("rename symbols in", e["plan_acceptance"])
            self.assertIn("no lost", e["plan_acceptance"])
            self.assertNotIn("hub_headers", e)

        for h in plan["hub_units"]:
            self.assertGreater(h["max_header_includers"], plan["hub_includer_threshold"])


if __name__ == "__main__":
    unittest.main()
