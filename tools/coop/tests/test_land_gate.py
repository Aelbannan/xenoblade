"""Unit tests for the land gate's pure layers (compare, bans, ledger, queue)."""
from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop.land import bans, compare as cmp, ledger, runner
from tools.coop.land.snapshot import section_identical


def unit(fns=None, data=None, extab=True, hard=None):
    return {"fns": fns or {}, "data": data or {}, "extab": extab, "hard": hard or {}}


def snap(units, headers=None, build_ok=True, errors=None):
    return {"units": units, "headers": headers or {}, "build_ok": build_ok, "errors": errors or {}}


class CompareTests(unittest.TestCase):
    def test_identical_passes(self):
        s = snap({"main/a": unit({"f": "✓"}, {".data": 10}, hard={"label": 2})})
        self.assertTrue(cmp.compare(s, s).ok)

    def test_check_to_diamond_is_lost(self):
        # the CMenuEnemyState case: bytes still 100% but the mark falls to ◇
        b = snap({"main/a": unit({"f": "✓", "g": "✓"})})
        a = snap({"main/a": unit({"f": "◇", "g": "✓"})})
        v = cmp.compare(b, a)
        self.assertEqual([x.kind for x in v.violations], ["lost"])

    def test_lost_allowed_only_for_named_symbol(self):
        b = snap({"main/a": unit({"f": "✓", "g": "✓"})})
        a = snap({"main/a": unit({"f": "≈", "g": "≈"})})
        al = cmp.Allowance.parse("main/a lost:f 0 -- design-approved real class (regain logged)")
        v = cmp.compare(b, a, None, [al])
        self.assertEqual([(x.kind, x.detail.split(":")[0]) for x in v.violations], [("lost", "g")])
        self.assertEqual(v.used_allowances, [al])

    def test_rename_is_followed(self):
        b = snap({"main/a": unit({"old": "✓"})})
        a = snap({"main/a": unit({"new": "✓"})})
        self.assertFalse(cmp.compare(b, a).ok)
        self.assertTrue(cmp.compare(b, a, {"old": "new"}).ok)

    def test_data_move_between_units_is_conserved(self):
        # the MPFDrawBillLayTex case: 40 bytes move to CScnItemCameraNw4r by a split change
        b = snap({"main/x": unit(data={".rodata": 152}), "main/y": unit(data={})})
        a = snap({"main/x": unit(data={".rodata": 112}), "main/y": unit(data={".rodata": 40, ".sdata": 16})})
        v = cmp.compare(b, a)
        self.assertTrue(v.ok, cmp.format_verdict(v))
        self.assertTrue(any(".sdata: +16" in g for g in v.gains))

    def test_data_drop_anywhere_rejects(self):
        b = snap({"main/x": unit(data={".rodata": 152}), "main/y": unit(data={".rodata": 8})})
        a = snap({"main/x": unit(data={".rodata": 112}), "main/y": unit(data={".rodata": 8})})
        v = cmp.compare(b, a)
        self.assertEqual([x.kind for x in v.violations], ["data"])
        self.assertIn("x -40", v.violations[0].detail)

    def test_extab_regression(self):
        b = snap({"main/a": unit(extab=True)})
        a = snap({"main/a": unit(extab=False)})
        self.assertEqual([x.kind for x in cmp.compare(b, a).violations], ["extab"])
        # pre-existing mismatch staying a mismatch is not a regression
        self.assertTrue(cmp.compare(a, a).ok)

    def test_extab_allowance_only_for_an_unmatched_function(self):
        b = snap({"main/a": unit({"f": "≈", "g": "✓"}, extab=True)})
        a = snap({"main/a": unit({"f": "≈", "g": "✓"}, extab=False)})
        al = cmp.Allowance.parse("main/a extab:f 0 -- f gained the argument retail passes")
        v = cmp.compare(b, a, allowances=[al])
        self.assertTrue(v.ok, cmp.format_verdict(v))
        self.assertEqual(v.used_allowances, [al])
        # a matched function, an unknown function and another unit never qualify
        for text in ("a extab:g 0 -- x", "a extab:nope 0 -- x", "b extab:f 0 -- x"):
            v = cmp.compare(b, a, allowances=[cmp.Allowance.parse(text)])
            self.assertEqual([x.kind for x in v.violations], ["extab"], text)
        # one bad name spoils the set, and a function that now matches must match its record too
        both = [al, cmp.Allowance.parse("a extab:g 0 -- x")]
        self.assertFalse(cmp.compare(b, a, allowances=both).ok)
        now = snap({"main/a": unit({"f": "✓", "g": "✓"}, extab=False)})
        self.assertFalse(cmp.compare(b, now, allowances=[al]).ok)

    def test_extab_allowance_follows_renames(self):
        b = snap({"main/a": unit({"old": "≈"}, extab=True)})
        a = snap({"main/a": unit({"new": "≈"}, extab=False)})
        al = cmp.Allowance.parse("a extab:old 0 -- x")
        self.assertTrue(cmp.compare(b, a, {"old": "new"}, [al]).ok)

    def test_hard_rise_rejected_unless_allowed(self):
        b = snap({"main/a": unit(hard={"label": 2})})
        a = snap({"main/a": unit(hard={"label": 5})})
        v = cmp.compare(b, a)
        self.assertEqual([(x.kind, x.detail) for x in v.violations], [("hard", "label +3")])
        al = cmp.Allowance.parse("main/a hard:label +3 -- regression revert (ledger ref)")
        v = cmp.compare(b, a, allowances=[al])
        self.assertTrue(v.ok)
        self.assertEqual(v.used_allowances, [al])
        too_small = cmp.Allowance.parse("a hard:label +2 -- x")
        self.assertFalse(cmp.compare(b, a, allowances=[too_small]).ok)

    def test_allowance_needs_reason(self):
        with self.assertRaises(ValueError):
            cmp.Allowance.parse("a hard:label +1")

    def test_header_ratchet(self):
        b = snap({}, headers={"hdr/include/x.hpp": {"hard": {"ban:asm": 0}}})
        a = snap({}, headers={"hdr/include/x.hpp": {"hard": {"ban:asm": 1}}})
        self.assertEqual([x.kind for x in cmp.compare(b, a).violations], ["hard"])

    def test_build_failure_and_new_error(self):
        b = snap({"main/a": unit()})
        self.assertFalse(cmp.compare(b, snap({"main/a": unit()}, build_ok=False)).ok)
        a = snap({"main/a": unit()}, errors={"main/a": "hexdiff timeout"})
        self.assertEqual([x.kind for x in cmp.compare(b, a).violations], ["error"])
        self.assertEqual([x.kind for x in cmp.compare(b, snap({})).violations], ["missing"])

    def test_link_new_missing_rejected(self):
        lk = lambda miss: {"missing": miss, "multiply_defined_names": [], "counts": {}}
        b = snap({}); b["link"] = lk(["x"])
        a = snap({}); a["link"] = lk(["x", "lbl_eu_805231BC"])
        v = cmp.compare(b, a)
        self.assertEqual([(x.kind, x.detail) for x in v.violations], [("link", "new missing: lbl_eu_805231BC")])
        self.assertTrue(cmp.compare(a, b).ok)          # retiring a missing name is a gain
        self.assertTrue(cmp.compare(snap({}), a).ok)  # no link on one side -> skipped

    def test_unit_merge_allowance(self):
        b = snap({"main/a": unit({"f": "✓"}, hard={"label": 1}), "main/b": unit({"g": "✓"}, hard={"label": 2})})
        a = snap({"main/b": unit({"f": "✓", "g": "✓"}, hard={"label": 3})})
        self.assertEqual(sorted(x.kind for x in cmp.compare(b, a).violations), ["hard", "missing"])
        al = cmp.Allowance.parse("main/a merge:main/b 0 -- same TU: shared @stringBase0")
        v = cmp.compare(b, a, allowances=[al])
        self.assertTrue(v.ok, cmp.format_verdict(v))
        lost = snap({"main/b": unit({"f": "◇", "g": "✓"}, hard={"label": 3})})
        self.assertEqual([x.kind for x in cmp.compare(b, lost, allowances=[al]).violations], ["lost"])

    def test_full_split_of_deleted_src(self):
        b = snap({"main/a": unit({"f": "✓", "g": "✓"}, hard={"label": 2})})
        a = snap({"main/b": unit({"f": "✓"}, hard={"label": 1}), "main/c": unit({"g": "✓"}, hard={"label": 1})})
        self.assertIn("missing", [x.kind for x in cmp.compare(b, a).violations])
        al = [cmp.Allowance.parse("main/a split:main/b 0 -- one TU"),
              cmp.Allowance.parse("main/a split:main/c 0 -- other TU")]
        v = cmp.compare(b, a, allowances=al)
        self.assertTrue(v.ok, cmp.format_verdict(v))
        lost = snap({"main/b": unit({"f": "✓"}), "main/c": unit({"g": "◇"})})
        self.assertEqual([x.kind for x in cmp.compare(b, lost, allowances=al).violations], ["lost"])
        bad_extab = snap({"main/b": unit({"f": "✓"}, hard={"label": 1}),
                          "main/c": unit({"g": "✓"}, extab=False, hard={"label": 1})})
        self.assertEqual([x.kind for x in cmp.compare(b, bad_extab, allowances=al).violations], ["extab"])

    def test_unit_merge_inherits_src_extab(self):
        b = snap({"main/a": unit({"f": "◇"}, extab=False), "main/b": unit({"g": "✓"})})
        a = snap({"main/b": unit({"f": "◇", "g": "✓"}, extab=False)})
        al = cmp.Allowance.parse("main/a merge:main/b 0 -- same TU")
        self.assertTrue(cmp.compare(b, a, allowances=[al]).ok)
        b2 = snap({"main/a": unit({"f": "◇"}), "main/b": unit({"g": "✓"})})
        self.assertEqual([x.kind for x in cmp.compare(b2, a, allowances=[al]).violations], ["extab"])

    def test_header_merge_allowance(self):
        b = snap({"main/b": unit({"g": "✓"}, hard={"label": 2})})
        b["headers"] = {"hdr/src/b_helpers.hpp": {"hard": {"label": 5}}}
        a = snap({"main/b": unit({"g": "✓"}, hard={"label": 7})})
        a["headers"] = {}
        self.assertEqual([x.kind for x in cmp.compare(b, a).violations], ["hard"])
        al = cmp.Allowance.parse("hdr/src/b_helpers.hpp merge:main/b 0 -- header inlined into its only includer")
        v = cmp.compare(b, a, allowances=[al])
        self.assertTrue(v.ok, cmp.format_verdict(v))
        more = snap({"main/b": unit({"g": "✓"}, hard={"label": 8})})
        more["headers"] = {}
        self.assertEqual([x.kind for x in cmp.compare(b, more, allowances=[al]).violations], ["hard"])
        kept = snap({"main/b": unit({"g": "✓"}, hard={"label": 7})})
        kept["headers"] = dict(b["headers"])  # header not deleted -> no fold
        self.assertEqual([x.kind for x in cmp.compare(b, kept, allowances=[al]).violations], ["hard"])

    def test_gains_reported(self):
        b = snap({"main/a": unit({"f": "✗"})})
        a = snap({"main/a": unit({"f": "✓"})})
        v = cmp.compare(b, a)
        self.assertTrue(v.ok)
        self.assertEqual(v.gains, ["a: f -> ✓"])


class BanTests(unittest.TestCase):
    def test_counts_ignore_comments_and_strings(self):
        src = ('// asm(" nop") in a comment\n'
               'const char* s = "#pragma once __vt__Foo";\n'
               '#pragma once\n'
               '#pragma optimization_level 0\n'
               'asm void f() {}\n'
               'ASM ( nop )\n'
               'ASM_VOLATILE ( nop )\n'
               'extern "C" void bar__3FooFv();\n'
               'u8 blob[4] = {1, 2, 3, 4};\n'
               '#line 12\n'
               'uintptr_t p;\n'
               'x = __lwbrx(p, 0);\n'
               'extern u8 __vt__3Foo[];\n')
        c = bans.count(src)
        self.assertEqual(c["asm"], 3)
        self.assertEqual(c["pragma"], 1)
        self.assertEqual(c["line_directive"], 1)
        self.assertEqual(c["uintptr"], 1)
        self.assertEqual(c["intrinsic"], 1)
        self.assertEqual(c["hand_vtable"], 1)
        self.assertEqual(c["premangled"], 1)
        self.assertEqual(c["byte_blob"], 1)

    def test_byte_blob_exempts_tiny_local_tables_only(self):
        # Tiny local tables (<= 8 bytes) are exempt (e.g. WPOOL1-12 CPartyStateWin)
        ok = (
            "void PartyStateWin_RefreshTitleHelp() {\n"
            "    u8 style[4] = {0x10, 0x12, 0x11, 0x13};\n"
            "    u8 flags[8] = {0};\n"
            "    static u8 tbl[] = {0, 4, 1, 2};\n"
            "}\n"
            "namespace cf {\n"
            "void g() { s8 picks[3] = {-1, -1, -1}; }\n"
            "}\n"
        )
        self.assertEqual(bans.count(ok)["byte_blob"], 0)
        # Real blobs: file-scope <=8, namespace-scope, extern "C", >8 local, section-attributed, lbl_
        bad = (
            "u8 fileBlob[4] = {1, 2, 3, 4};\n"
            'extern "C" { u8 lbl_eu_80663B3C[4] = {1, 0, 0, 0}; }\n'
            "namespace cf { const char tag[7] = {0x48, 0x49, 0x4B, 0x41, 0x52, 0x49, 0x00}; }\n"
            "void h() {\n"
            "    u8 bigLocal[9] = {0};\n"
            "    u8 bigUnsized[] = {1, 2, 3, 4, 5, 6, 7, 8, 9};\n"
            '    __declspec(section ".rodata") u8 secLocal[4] = {1, 2, 3, 4};\n'
            "    u8 lbl_eu_80660000[4] = {1, 2, 3, 4};\n"
            "}\n"
        )
        self.assertEqual(bans.count(bad)["byte_blob"], 7)

    def test_byte_blob_exempts_indexed_static_const_tables(self):
        # Named static const lookup tables subscripted by name elsewhere are
        # semantic data at any size/scope (CSuddenCommu playCue sPcSlot).
        ok = (
            "static const u8 sPcSlot[11] = {1, 2, 3, 4, 5, 6, 7, 3, 8, 1, 9};\n"
            "void playCue(int v) {\n"
            "    int r = sPcSlot[v - 1];\n"
            "}\n"
            "namespace cf {\n"
            "const static char kTag[12] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};\n"
            "int g(int i) {\n"
            "    return kTag[i];\n"
            "}\n"
            "}\n"
            # Whole records named in a pointer table (CVS_THREAD_BATTLE_END_SP
            # voice sets: id record + command strings, read as bytes).
            "static const char sSet00_Ids[] = { 2, 1, 2 };\n"
            "static const char sSet00_Cmd1[] = { 1, 1, 2, 1, 0 };\n"
            "const char* set00[] = { sSet00_Ids, sSet00_Cmd1, 0 };\n"
        )
        self.assertEqual(bans.count(ok)["byte_blob"], 0)
        # Still blobs: never indexed, not static, not const, lbl_ name,
        # only "used" on its own declaration line, section-attributed.
        bad = (
            "static const u8 unusedTbl[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "const u8 extTbl[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "static u8 mutTbl[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "static const u8 lbl_eu_80500000[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "static const u8 sameLine[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}; int z = sizeof(sameLine[0]);\n"
            '__declspec(section ".rodata") static const u8 secTbl[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n'
            "static const u8 offBlob[0x20] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "u32 set0[2] = { (u32)&offBlob[0x0], (u32)& offBlob[0xC] };\n"
            "static const u8 baseBlob[0x20] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "u32 set1[1] = { (u32)&baseBlob };\n"
            "static const u8 sizedOnly[11] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "int n = sizeof(sizedOnly);\n"
            "static const u8 plusBlob[0x20] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "const u8* q = plusBlob + 0xC;\n"
            "static const u8 castBlob[0x20] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11};\n"
            "u32 set2[1] = { (u32)castBlob };\n"
            "int h(int i) {\n"
            "    return extTbl[i] + mutTbl[i] + lbl_eu_80500000[i] + secTbl[i];\n"
            "}\n"
        )
        self.assertEqual(bans.count(bad)["byte_blob"], 11)

    def test_section_identical_parse(self):
        self.assertEqual(section_identical("100 bytes identical (align 8 vs 8) + 0x4 retail link tail padding"), 104)
        self.assertEqual(section_identical("retail size 0x48 != decomp 0x10"), 0)


class SteerBanTests(unittest.TestCase):
    """Shapes held from wave 1 that the original counters missed."""

    def hits(self, text):
        return {k: v for k, v in bans.count(text).items() if v}

    def test_scalar_pointer_alias(self):
        self.assertEqual(self.hits("void f(S* self) {\n    const u32* pFlags = &self->flags;\n}"),
                         {"scalar_ptr_alias": 1})

    def test_cast_address_alias(self):
        self.assertEqual(self.hits("void f() {\n    Vec* pMag = (Vec*)&magIn;\n}"), {"cast_addr_alias": 1})

    def test_address_named_extern(self):
        self.assertEqual(self.hits("extern const GXColorS10 DefaultBlackColor_8066B550;"), {"addr_extern": 1})
        self.assertEqual(self.hits("extern u8 lbl_eu_80661234;"), {})  # counted by faithful label

    def test_single_use_static_inline(self):
        one = "static inline bool p(E* e) { return e->f; }\nbool g() { return p(a); }"
        two = "static inline int h(int x) { return x; }\nint a() { return h(1); }\nint b() { return h(2); }"
        self.assertEqual(self.hits(one), {"single_use_inline": 1})
        self.assertEqual(self.hits(two), {})

    def test_legit_shapes_not_counted(self):
        ok = ("void f() {\n    u32* slot =\n        &obj->tbl[obj->tbl[0] * i + 1];\n"
              "    CList* list = &self->mList;\n    PSVECMag((Vec*)&diff);\n}")
        self.assertEqual(self.hits(ok), {})

    def test_unmeasured_ban_key_skipped(self):
        b = snap({"main/a": unit(hard={"ban:asm": 0})})
        b["ban_keys"] = ["asm"]
        a = snap({"main/a": unit(hard={"ban:asm": 0, "ban:addr_extern": 9})})
        self.assertTrue(cmp.compare(b, a).ok)
        b["ban_keys"] = ["asm", "addr_extern"]
        self.assertFalse(cmp.compare(b, a).ok)


class LedgerTests(unittest.TestCase):
    def test_blob_sha_matches_git(self):
        # `printf 'hello\n' | git hash-object --stdin`
        self.assertEqual(ledger.blob_sha(b"hello\n"), "ce013625030ba8dba906f756967f9e9ca394464a")

    def test_gated_paths(self):
        self.assertTrue(ledger.is_gated("src/kyoshin/a.cpp"))
        self.assertTrue(ledger.is_gated("config/us/symbols.txt"))
        self.assertTrue(ledger.is_gated("configure.py"))
        self.assertTrue(ledger.is_gated("libs/PowerPC_EABI_Support/include/stl/new"))
        self.assertTrue(ledger.is_gated("libs/PowerPC_EABI_Support/include/stl/cmath"))
        self.assertTrue(ledger.is_gated("include/stl/vector"))
        self.assertTrue(ledger.is_gated("include/new"))
        self.assertTrue(ledger.is_gated("include/macros.inc"))
        self.assertTrue(ledger.is_gated("libs/PowerPC_EABI_Support/src/Runtime/New.cp"))
        self.assertFalse(ledger.is_gated("src/kyoshin/a.ctx.c"))
        self.assertFalse(ledger.is_gated("tools/coop/hexdiff.py"))
        self.assertFalse(ledger.is_gated("docs/x.md"))
        self.assertFalse(ledger.is_gated("libs/RVL_SDK/include/revolution/bte/README"))
        self.assertFalse(ledger.is_gated("libs/RVL_SDK/include/revolution/bte/NOTICE"))
        self.assertFalse(ledger.is_gated("libs/RVL_SDK/include/revolution/bte/MODULE_LICENSE_APACHE2"))
        self.assertFalse(ledger.is_gated("include/.DS_Store"))
        self.assertFalse(ledger.is_gated("src/Makefile"))
        self.assertFalse(ledger.is_gated("config/us/build.sha1"))

    def test_record_and_verify(self):
        with tempfile.TemporaryDirectory() as d:
            lp = Path(d) / "l.jsonl"
            self.assertEqual(ledger.record({"src/a.cpp": "aa"}, "t1", ledger=lp), 1)
            self.assertEqual(ledger.record({"src/a.cpp": "aa"}, "t2", ledger=lp), 0)
            bad = ledger.verify([("src/a.cpp", "aa"), ("src/b.cpp", "bb"), ("src/c.cpp", None),
                                 ("docs/x.md", "zz")], ledger=lp)
            self.assertEqual(bad, ["src/b.cpp"])

    def test_unledgered_lists_only_unpassed_gated(self):
        with tempfile.TemporaryDirectory() as d:
            lp = Path(d) / "l.jsonl"
            ledger.record({"src/a.cpp": "aa"}, "t", ledger=lp)
            got = ledger.unledgered({"src/a.cpp": "aa", "src/b.cpp": "bb", "docs/x.md": "cc"}, ledger=lp)
            self.assertEqual(got, ["src/b.cpp"])

    def test_tree_id_order_independent(self):
        self.assertEqual(ledger.tree_id({"a": "1", "b": "2"}), ledger.tree_id({"b": "2", "a": "1"}))


class QueueTests(unittest.TestCase):
    def test_parse_and_group(self):
        q = ("T1\told=new\t@1@0x80000010|scope:local\t\tmain/a hard:label +1 -- revert\n"
             "# comment\n"
             "T2\t\t\t\n")
        plans = runner.parse_queue(q, "/p")
        self.assertEqual([p.task for p in plans], ["T1", "T2"])
        self.assertEqual(plans[0].patch, "/p/T1.patch")
        self.assertEqual(plans[0].rename_map(), {"old": "new"})
        self.assertEqual(plans[0].allow[0].key, "label")
        runner.resolve(plans[0], "+++ src/a.cpp\n")
        runner.resolve(plans[1], "+++ src/a.cpp\n")
        self.assertIn("0x80000010", plans[0].syms)
        # same file -> different groups
        self.assertEqual(len(runner.group_plans(plans, 8)), 2)

    def test_malformed_flags(self):
        with self.assertRaises(SystemExit):
            runner.parse_queue("T\t\tnoflagbar\n", "/p")

    def test_malformed_renames(self):
        with self.assertRaises(SystemExit):
            runner.parse_queue("T\tmissing_equals\t\n", "/p")
        with self.assertRaises(SystemExit):
            runner.parse_queue("T\t=rhs_only\t\n", "/p")

    def test_parse_queue_multiple_renames_and_grouping(self):
        q = (
            "T1\tlbl_eu_80520000=__vt__6CAlpha __ct__CAlpha=__ct__6CAlphaFv\t\t\t\n"
            "T2\tlbl_eu_80520100=__vt__5CBeta\t\t\t\n"
            "T3\tlbl_eu_80520000=__vt__6CAlpha\t\t\t\n"
        )
        plans = runner.parse_queue(q, "/p")
        self.assertEqual(
            plans[0].rename_map(),
            {"lbl_eu_80520000": "__vt__6CAlpha", "__ct__CAlpha": "__ct__6CAlphaFv"},
        )
        runner.resolve(plans[0], "+++ src/a.cpp\n")
        runner.resolve(plans[1], "+++ src/b.cpp\n")
        runner.resolve(plans[2], "+++ src/c.cpp\n")
        # T1 and T2 rename distinct symbols -> grouped together; T3 collides on symbol -> separate group
        groups = runner.group_plans(plans, 8)
        self.assertEqual([[p.task for p in g] for g in groups], [["T1", "T2"], ["T3"]])


class PackTests(unittest.TestCase):
    def test_function_source_finds_definition_not_decl(self):
        from tools.coop.land.pack import function_source
        src = ("int foo(int a);\n"
               "// doc line\n"
               "int foo(int a) {\n    if (a) { return 1; }\n    return 0;\n}\n"
               "int bar() { return 2; }\n")
        body = function_source(src, "foo__Fi")
        self.assertTrue(body.startswith("// doc line\nint foo(int a) {"))
        self.assertTrue(body.endswith("return 0;\n}"))
        self.assertNotIn("bar", body)
        self.assertEqual(function_source(src, "missing__Fv"), "")


if __name__ == "__main__":
    unittest.main()


class WaveScreenTests(unittest.TestCase):
    """wave.screen: drop no-ops, auto-hold counter rises, flag review hints."""

    def setUp(self):
        from tools.coop.land import wave
        self.screen = wave.screen

    def test_no_change_and_comment_only_dropped(self):
        o = {"a.cpp": "int f() { return 1; }\n"}
        self.assertEqual(self.screen(o, dict(o))[0], "drop")
        c = {"a.cpp": "// note\nint f() {  return 1; }\n"}
        self.assertEqual(self.screen(o, c), ("drop", ["comment/whitespace only"]))

    def test_counter_rise_auto_held(self):
        o = {"a.cpp": "void f(S* s) {\n    if (s->flags) {}\n}\n"}
        a = {"a.cpp": "void f(S* s) {\n    const u32* p = &s->flags;\n    if (*p) {}\n}\n"}
        v, flags = self.screen(o, a)
        self.assertEqual(v, "hold")
        self.assertIn("ban:scalar_ptr_alias +1", flags)

    def test_offset_cast_rise_auto_held(self):
        o = {"a.cpp": "int f(S* s) { return s->x; }\n"}
        a = {"a.cpp": "int f(S* s) { return *(int*)((u8*)s + 0x10); }\n"}
        self.assertEqual(self.screen(o, a)[0], "hold")

    def test_real_change_goes_to_review_with_hints(self):
        o = {"a.cpp": "int f(S* s) { return s->x ? 1 : 0; }\n"}
        a = {"a.cpp": "int f(S* s) { return s->x != 0; }\n"}
        self.assertEqual(self.screen(o, a), ("review", []))
        b = {"a.cpp": "extern int gCount;\nint f(S* s) { return s->x != gCount; }\n"}
        self.assertEqual(self.screen(o, b), ("review", ["new extern"]))


class RunnerRenamesInPlaceTests(unittest.TestCase):
    """In-place runner: sequential rename composition, compare mapping, and revert/bisect."""

    def _make_tree(self, root: Path) -> tuple[Path, Path, Path, Path]:
        def w(rel: str, text: str) -> None:
            p = root / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(text, encoding="utf-8")

        w("src/a.cpp", "int a() { return 1; }\n")
        w("src/b.cpp", "int b() { return 2; }\n")
        syms = (
            "__ct__A = .text:0x80001000; // type:function\n"
            "lbl_eu_80520000 = .data:0x80520000; // type:object\n"
            "__ct__B = .text:0x80002000; // type:function\n"
            "lbl_eu_80520100 = .data:0x80520100; // type:object\n"
        )
        w("config/us/symbols.txt", syms)
        w("config/eu/symbols.txt", syms)
        w("config/jp/symbols.txt", "__vt__1A = .data:0x80524000;\n")
        w("tools/coop/targets.json", json.dumps({"targets": [{"symbol": "__ct__A"}, {"symbol": "__ct__B"}]}) + "\n")

        state = root / "state"
        lp = state / "ledger.jsonl"
        blobs = state / "blobs"
        last_tree = state / "last_tree.json"
        hashes = ledger.tree_hashes(root=root)
        ledger.record(hashes, task="init", kind="adopt", ledger=lp, root=root, blobs_dir=blobs)
        ledger.save_last_tree(hashes, path=last_tree)
        return lp, blobs, last_tree, state / "last_snapshot.json"

    def test_in_place_group_composes_renames_and_compare_maps_renamed_fn(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td) / "repo"
            plans_dir = Path(td) / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree, cache = self._make_tree(root)

            (plans_dir / "P1.patch").write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 10; }\n"
            )
            (plans_dir / "P2.patch").write_text(
                "--- src/b.cpp\n+++ src/b.cpp\n@@ -1 +1 @@\n-int b() { return 2; }\n+int b() { return 20; }\n"
            )
            q = (
                "P1\t__ct__A=__ct__1AFv lbl_eu_80520000=__vt__1A\t\t\t\n"
                "P2\t__ct__B=__ct__1BFv lbl_eu_80520100=__vt__1B\t\t\t\n"
            )
            plans = [runner.resolve(p) for p in runner.parse_queue(q, str(plans_dir))]
            groups = runner.group_plans(plans, 8)
            self.assertEqual(len(groups), 1)

            base_hashes = ledger.tree_hashes(root=root)
            base_snap = {
                "units": {
                    "main/a": unit({"__ct__A": "✓"}),
                    "main/b": unit({"__ct__B": "✓"}),
                },
                "headers": {},
                "errors": {},
                "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(base_hashes),
            }
            runner.snapshot.save(base_snap, cache)

            def fake_measure(jobs, root=None):
                us_txt = (root / "config/us/symbols.txt").read_text()
                a_sym = "__ct__1AFv" if "__ct__1AFv = " in us_txt else "__ct__A"
                b_sym = "__ct__1BFv" if "__ct__1BFv = " in us_txt else "__ct__B"
                h = ledger.tree_hashes(root=root)
                s = {
                    **base_snap,
                    "units": {
                        "main/a": unit({a_sym: "✓"}),
                        "main/b": unit({b_sym: "✓"}),
                    },
                    "tree": ledger.tree_id(h),
                }
                return s, h

            repo = runner.Repo(
                jobs=1,
                cache=cache,
                work_root=root,
                main_root=root,
                isolated_mode=False,
                ledger_path=lp,
                blobs_dir=blobs,
                last_tree_path=last_tree,
                snapdir=Path(td) / "restore",
            )
            with mock.patch.object(runner, "measure", side_effect=fake_measure):
                ok, reason = repo.try_group(groups[0])

            self.assertTrue(ok, reason)
            for reg in ("us", "eu"):
                txt = (root / f"config/{reg}/symbols.txt").read_text()
                self.assertIn("__ct__1AFv = .text:0x80001000;", txt)
                self.assertIn("__vt__1A = .data:0x80520000;", txt)
                self.assertIn("__ct__1BFv = .text:0x80002000;", txt)
                self.assertIn("__vt__1B = .data:0x80520100;", txt)
            targets = json.loads((root / "tools/coop/targets.json").read_text())["targets"]
            self.assertEqual([t["symbol"] for t in targets], ["__ct__1AFv", "__ct__1BFv"])
            self.assertEqual(ledger.unledgered(ledger.tree_hashes(root=root), ledger=lp), [])

    def test_in_place_bisect_reverts_failing_plan_symbols_and_keeps_passing_plan(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td) / "repo"
            plans_dir = Path(td) / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree, cache = self._make_tree(root)

            (plans_dir / "P1.patch").write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 10; }\n"
            )
            (plans_dir / "P2.patch").write_text(
                "--- src/b.cpp\n+++ src/b.cpp\n@@ -1 +1 @@\n-int b() { return 2; }\n+int b() { return 20; }\n"
            )
            q = (
                "P1\t__ct__A=__ct__1AFv lbl_eu_80520000=__vt__1A\t\t\t\n"
                "P2\t__ct__B=__ct__1BFv lbl_eu_80520100=__vt__1B\t\t\t\n"
            )
            plans = [runner.resolve(p) for p in runner.parse_queue(q, str(plans_dir))]

            base_hashes = ledger.tree_hashes(root=root)
            base_snap = {
                "units": {
                    "main/a": unit({"__ct__A": "✓"}),
                    "main/b": unit({"__ct__B": "✓"}),
                },
                "headers": {},
                "errors": {},
                "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(base_hashes),
            }
            runner.snapshot.save(base_snap, cache)

            def fake_measure(jobs, root=None):
                us_txt = (root / "config/us/symbols.txt").read_text()
                a_sym = "__ct__1AFv" if "__ct__1AFv = " in us_txt else "__ct__A"
                b_sym = "__ct__1BFv" if "__ct__1BFv = " in us_txt else "__ct__B"
                # P2 causes a regression whenever src/b.cpp is patched
                b_mark = "✗" if "return 20;" in (root / "src/b.cpp").read_text() else "✓"
                h = ledger.tree_hashes(root=root)
                s = {
                    **base_snap,
                    "units": {
                        "main/a": unit({a_sym: "✓"}),
                        "main/b": unit({b_sym: b_mark}),
                    },
                    "tree": ledger.tree_id(h),
                }
                return s, h

            repo = runner.Repo(
                jobs=1,
                cache=cache,
                work_root=root,
                main_root=root,
                isolated_mode=False,
                ledger_path=lp,
                blobs_dir=blobs,
                last_tree_path=last_tree,
                snapdir=Path(td) / "restore",
            )
            ok_tasks: list[str] = []
            rev_tasks: list[str] = []
            with mock.patch.object(runner, "measure", side_effect=fake_measure):
                runner.bisect_apply(
                    plans,
                    repo.try_group,
                    lambda gg: [ok_tasks.append(p.task) for p in gg],
                    lambda p, r: rev_tasks.append(p.task),
                )

            self.assertEqual(ok_tasks, ["P1"])
            self.assertEqual(rev_tasks, ["P2"])
            # P1's source + renames persisted; P2's source + renames were completely reverted!
            self.assertEqual((root / "src/a.cpp").read_text(), "int a() { return 10; }\n")
            self.assertEqual((root / "src/b.cpp").read_text(), "int b() { return 2; }\n")
            for reg in ("us", "eu"):
                txt = (root / f"config/{reg}/symbols.txt").read_text()
                self.assertIn("__ct__1AFv = .text:0x80001000;", txt)
                self.assertIn("__vt__1A = .data:0x80520000;", txt)
                self.assertIn("__ct__B = .text:0x80002000;", txt)
                self.assertIn("lbl_eu_80520100 = .data:0x80520100;", txt)
            targets = json.loads((root / "tools/coop/targets.json").read_text())["targets"]
            self.assertEqual([t["symbol"] for t in targets], ["__ct__1AFv", "__ct__B"])
            self.assertEqual(ledger.unledgered(ledger.tree_hashes(root=root), ledger=lp), [])

    def test_in_place_rejects_stale_xref_rename_before_measure_and_restores(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td) / "repo"
            plans_dir = Path(td) / "plans"
            plans_dir.mkdir()
            lp, blobs, last_tree, cache = self._make_tree(root)
            # src/b.cpp still calls __ct__A after P1 renames __ct__A=__ct__1AFv
            (root / "src/b.cpp").write_text("extern void __ct__A();\nint b() { __ct__A(); return 2; }\n")
            hashes = ledger.tree_hashes(root=root)
            ledger.record(hashes, task="init2", kind="adopt", ledger=lp, root=root, blobs_dir=blobs)
            ledger.save_last_tree(hashes, path=last_tree)

            (plans_dir / "P1.patch").write_text(
                "--- src/a.cpp\n+++ src/a.cpp\n@@ -1 +1 @@\n-int a() { return 1; }\n+int a() { return 10; }\n"
            )
            plans = [runner.resolve(p) for p in runner.parse_queue("P1\t__ct__A=__ct__1AFv\t\t\t\n", str(plans_dir))]

            base_snap = {
                "units": {"main/a": unit({"__ct__A": "✓"}), "main/b": unit({"__ct__B": "✓"})},
                "headers": {}, "errors": {}, "build_ok": True,
                "ban_keys": list(runner.snapshot.bans.KEYS),
                "tree": ledger.tree_id(hashes),
            }
            runner.snapshot.save(base_snap, cache)

            repo = runner.Repo(
                jobs=1, cache=cache, work_root=root, main_root=root, isolated_mode=False,
                ledger_path=lp, blobs_dir=blobs, last_tree_path=last_tree, snapdir=Path(td) / "restore",
            )
            with mock.patch.object(runner, "measure") as m_measure:
                ok, reason = repo.try_group(plans)
            self.assertFalse(ok)
            self.assertIn("stale-xref-rename:__ct__A", reason)
            self.assertIn("src/b.cpp", reason)
            m_measure.assert_not_called()
            # Reverted cleanly (both src/a.cpp and config/*/symbols.txt)
            self.assertEqual((root / "src/a.cpp").read_text(), "int a() { return 1; }\n")
            self.assertIn("__ct__A = .text:0x80001000;", (root / "config/us/symbols.txt").read_text())


class StaleXrefRenameTests(unittest.TestCase):
    def test_finds_dangling_refs_across_sources_and_symbols_ignores_comments_and_ctx(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            def w(rel: str, text: str) -> None:
                p = root / rel
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_text(text, encoding="utf-8")

            w("src/caller.cpp", "void f() { oldFn__3FooFv(); }\n")
            w("include/hdr.hpp", "extern void oldFn__3FooFv();\n")
            w("libs/monolib/src/m.cpp", "// oldFn__3FooFv in comment\nconst char* s = \"oldFn__3FooFv\";\nvoid oldFn__3FooFv_extra();\n")
            w("src/caller.ctx.c", "void oldFn__3FooFv();\n")
            w("config/us/symbols.txt", "newFn__3FooFi = .text:0x80001000; // was oldFn__3FooFv\n")
            w("config/eu/symbols.txt", "oldFn__3FooFv = .text:0x80001000;\n")

            stale = cmp.find_stale_rename_refs({"oldFn__3FooFv": "newFn__3FooFi"}, root)
            self.assertEqual(
                stale,
                {"oldFn__3FooFv": ["config/eu/symbols.txt", "include/hdr.hpp", "src/caller.cpp"]},
            )
            # With overrides removing all three refs -> clean
            clean = cmp.find_stale_rename_refs(
                {"oldFn__3FooFv": "newFn__3FooFi"},
                root,
                overrides={
                    "src/caller.cpp": "void f() { newFn__3FooFi(0); }\n",
                    "include/hdr.hpp": "extern void newFn__3FooFi(int);\n",
                    "config/eu/symbols.txt": "newFn__3FooFi = .text:0x80001000;\n",
                },
            )
            self.assertEqual(clean, {})

    def test_static_local_renamed_to_numbered_static_is_not_stale(self):
        # MWCC numbers the second and later static locals: "@LOCAL@f__Fv@n" -> "@LOCAL@f__Fv@n@0".
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            p = root / "config/us/symbols.txt"
            p.parent.mkdir(parents=True)
            p.write_text("@LOCAL@f__Fv@n@0 = .sbss:0x80001000;\n", encoding="utf-8")
            renames = {"@LOCAL@f__Fv@n": "@LOCAL@f__Fv@n@0"}
            self.assertEqual(cmp.find_stale_rename_refs(renames, root), {})
            p.write_text("@LOCAL@f__Fv@n = .sbss:0x80001000;\n", encoding="utf-8")
            self.assertEqual(list(cmp.find_stale_rename_refs(renames, root)), ["@LOCAL@f__Fv@n"])

    def test_compare_reports_stale_rename_violation(self):
        s = snap({"main/a": unit({"f": "✓"})})
        v = cmp.compare(
            s, s,
            renames={"oldSym": "newSym"},
            stale_refs={"oldSym": ["src/a.cpp", "include/b.hpp"]},
        )
        self.assertFalse(v.ok)
        self.assertEqual(len(v.violations), 1)
        self.assertEqual(v.violations[0].kind, "stale_rename")
        self.assertIn("src/a.cpp", v.violations[0].detail)
        self.assertIn("include/b.hpp", v.violations[0].detail)


class SplitAllowanceTest(unittest.TestCase):
    def test_split_moves_functions_and_groups_hard(self):
        from tools.coop.land import compare as cmp
        before = {"units": {"main/a": {"fns": {"f": "✓", "g": "✓"}, "hard": {"label": 5}}}}
        after = {"units": {"main/a": {"fns": {"f": "✓"}, "hard": {"label": 2}},
                           "main/b": {"fns": {"g": "✓"}, "hard": {"label": 3}}}}
        v = cmp.compare(before, after)
        self.assertFalse(v.ok)
        v = cmp.compare(before, after, allowances=[cmp.Allowance.parse("a split:b 0 -- test")])
        self.assertTrue(v.ok, v.violations)
        after["units"]["main/b"]["hard"]["label"] = 4
        v = cmp.compare(before, after, allowances=[cmp.Allowance.parse("a split:b 0 -- test")])
        self.assertFalse(v.ok)
        after["units"]["main/b"]["fns"]["g"] = "◇"
        after["units"]["main/b"]["hard"]["label"] = 3
        v = cmp.compare(before, after, allowances=[cmp.Allowance.parse("a split:b 0 -- test")])
        self.assertFalse(v.ok)
