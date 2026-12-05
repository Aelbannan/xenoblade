#!/usr/bin/env python3
"""Offline unit tests for tools/coop/regalloc_explain.py (no Docker required)."""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[3]
COOP_DIR = Path(__file__).resolve().parents[1]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))
if str(COOP_DIR) not in sys.path:
    sys.path.insert(0, str(COOP_DIR))

import regalloc_explain as rexp
from tools.coop import residual_classify as rcls

VOLATILES = [0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12]
WII_SHA256 = "14f99570099c6ddee35759d7f9f668ee014c460758f89e0cdf2a51f8f4d8fbe5"


def _make_node(
    vreg: int,
    neighbors: list[int],
    *,
    phys: int = -1,
    flags: int = 2,
    obj: str = "0x00000000",
    obj_name: str | None = None,
) -> dict:
    nd = {
        "virtual_register": vreg,
        "physical_register": phys,
        "neighbors": list(neighbors),
        "degree": len(neighbors),
        "flags": flags,
        "spill_cost": 0,
        "object": obj,
    }
    if obj_name is not None:
        nd["object_name"] = obj_name
    return nd


def _make_snapshot(
    virtual_nodes: list[dict],
    simplify_order: list[int],
    *,
    reg_class: str = "gpr",
    save_cursor: int = 0,
    claim_colors: list[int] | None = None,
    available_colors: int = 29,
) -> dict:
    physical = [
        _make_node(r, [], phys=r, flags=0) for r in range(32)
    ]
    all_nodes = physical + virtual_nodes
    by_vr = {n["virtual_register"]: n for n in all_nodes}
    # Ensure undirected symmetry for physical nodes too.
    for n in virtual_nodes:
        vr = n["virtual_register"]
        for nb in n["neighbors"]:
            if vr not in by_vr[nb]["neighbors"]:
                by_vr[nb]["neighbors"].append(vr)
                by_vr[nb]["degree"] = len(by_vr[nb]["neighbors"])

    vol_init = VOLATILES if reg_class == "gpr" else list(range(14))
    if claim_colors is None:
        claim_colors = list(range(31, 13, -1))[save_cursor:]
    return {
        "format": "mwcc-coloring-snapshot-v1",
        "compiler": "WII/1.1",
        "target_sha256": WII_SHA256,
        "register_class": reg_class,
        "available_colors": available_colors,
        "initial_volatile_colors": vol_init,
        "claim_colors": claim_colors,
        "save_cursor": save_cursor,
        "simplify_order": list(simplify_order),
        "nodes": all_nodes,
    }


def _insn(
    offset: int,
    opcode: str,
    *,
    reg_fields: tuple[tuple[str, int], ...] = (),
    def_reg: tuple[str, int] | None = None,
    use_regs: tuple[tuple[str, int], ...] = (),
    base_reg: int | None = None,
    operands: tuple[int, ...] = (),
    link: bool = False,
    branch_target: int | None = None,
    bo: int | None = None,
    bi: int | None = None,
    word: int = 0,
    asm: str = "",
) -> rcls.Insn:
    return rcls.Insn(
        offset=offset,
        opcode=opcode,
        word=word,
        link=link,
        operands=operands,
        reg_fields=reg_fields,
        non_reg_sig=(opcode, False, False, link, ()),
        def_reg=def_reg,
        use_regs=use_regs,
        base_reg=base_reg,
        branch_target=branch_target,
        bo=bo,
        bi=bi,
        asm=asm or opcode,
    )


class RegallocExplainTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        sister = rexp.rc_cap.DEFAULT_SISTER_REPO
        if not sister.is_dir():
            # The coloring model lives in the separate mwcc-wii-1.1 checkout;
            # machines without it (e.g. cloud runners) cannot run these tests.
            raise unittest.SkipTest(f"sister repo not found: {sister}")
        cls.cm, cls.ic = rexp._import_sister_tools(sister)

    def test_extract_disasm_webs_splits_call_clobbered_volatiles_and_ignores_comm(self) -> None:
        # Decomp:
        # 0x00: lwz r3, 0(r3)      (retail: lwz r0, 0(r3))
        # 0x04: lwz r4, 0(r4)      (retail: lwz r4, 0(r4))
        # 0x08: add r0, r3, r4     (retail: add r0, r4, r3) -> commutative swap!
        # 0x0c: bl foo
        # 0x10: addi r3, r3, 1     (retail: addi r3, r3, 1) -> post-call r3 web matches!
        # 0x14: blr
        d_insns = [
            _insn(0x00, "lwz", reg_fields=(("gpr", 3), ("gpr", 3)), def_reg=("gpr", 3), use_regs=(("gpr", 3),), base_reg=3, word=1, asm="lwz r3, 0(r3)"),
            _insn(0x04, "lwz", reg_fields=(("gpr", 4), ("gpr", 4)), def_reg=("gpr", 4), use_regs=(("gpr", 4),), base_reg=4, word=2, asm="lwz r4, 0(r4)"),
            _insn(0x08, "add", operands=(0, 3, 4), reg_fields=(("gpr", 0), ("gpr", 3), ("gpr", 4)), def_reg=("gpr", 0), use_regs=(("gpr", 3), ("gpr", 4)), word=3, asm="add r0, r3, r4"),
            _insn(0x0C, "b", link=True, word=4, asm="bl foo"),
            _insn(0x10, "addi", operands=(3, 3, 1), reg_fields=(("gpr", 3), ("gpr", 3)), def_reg=("gpr", 3), use_regs=(("gpr", 3),), word=5, asm="addi r3, r3, 1"),
            _insn(0x14, "bclr", bo=20, bi=0, word=6, asm="blr"),
        ]
        r_insns = [
            _insn(0x00, "lwz", reg_fields=(("gpr", 0), ("gpr", 3)), def_reg=("gpr", 0), use_regs=(("gpr", 3),), base_reg=3, word=11, asm="lwz r0, 0(r3)"),
            _insn(0x04, "lwz", reg_fields=(("gpr", 4), ("gpr", 4)), def_reg=("gpr", 4), use_regs=(("gpr", 4),), base_reg=4, word=2, asm="lwz r4, 0(r4)"),
            _insn(0x08, "add", operands=(0, 4, 3), reg_fields=(("gpr", 0), ("gpr", 4), ("gpr", 3)), def_reg=("gpr", 0), use_regs=(("gpr", 4), ("gpr", 3)), word=13, asm="add r0, r4, r3"),
            _insn(0x0C, "b", link=True, word=4, asm="bl foo"),
            _insn(0x10, "addi", operands=(3, 3, 1), reg_fields=(("gpr", 3), ("gpr", 3)), def_reg=("gpr", 3), use_regs=(("gpr", 3),), word=5, asm="addi r3, r3, 1"),
            _insn(0x14, "bclr", bo=20, bi=0, word=6, asm="blr"),
        ]
        pairs = [(i, i) for i in range(len(d_insns))]
        webs = rexp.extract_disasm_webs(d_insns, r_insns, pairs, "gpr")
        r3_webs = [w for w in webs if w.our_reg == 3]
        # Should split into entry-param use (0x00), pre-call load (0x00->0x08), and post-call ret (0x10).
        self.assertGreaterEqual(len(r3_webs), 2)
        pre_call_def = [w for w in r3_webs if 0 in w.def_indices][0]
        self.assertEqual(pre_call_def.retail_reg, 0)
        call_ret_web = [w for w in r3_webs if 4 in w.use_indices][0]
        self.assertEqual(call_ret_web.retail_reg, 3)
        self.assertTrue(call_ret_web.is_call_result)

    def test_order_reachable_with_dead_head_webs_and_pattern(self) -> None:
        # CWorkControl::create shape: 7 dead zero-degree head webs + v34 (@1990, r31), v33 (name, r30), v32 (pParent, r29)
        dead = [_make_node(v, [], phys=0) for v in range(35, 42)]
        live = [
            _make_node(32, VOLATILES + [1, 33, 34], phys=29, obj="0x6c318090", obj_name="pParent"),
            _make_node(33, VOLATILES + [1, 32, 34], phys=30, obj="0x6c318490", obj_name="name"),
            _make_node(34, VOLATILES + [1, 32, 33], phys=31, flags=0x42, obj="0x6c318210", obj_name="@1990"),
        ]
        before = _make_snapshot(
            live + dead,
            [41, 40, 39, 38, 37, 36, 35, 34, 33, 32],
        )
        targets = {32: 29, 33: 31, 34: 30}
        diff_targets = {33: 31, 34: 30}
        sol = rexp.solve_reachability(before, targets, diff_targets, self.cm, self.ic)
        self.assertEqual(sol["status"], "order_reachable")
        self.assertEqual(sol["method"], "exact_inverse_coloring")
        self.assertEqual(sol["inversions"], 1)
        self.assertEqual(
            [(r["before"], r["after"]) for r in sol["required_reversals"]],
            [(33, 34)],
        )
        self.assertEqual(sol["pruned_head_webs"], [41, 40, 39, 38, 37, 36, 35])

        # Verify pattern classification identifies compiler_temp_obj (@1990) vs named local (name).
        nodes_by_vr = {n["virtual_register"]: n for n in before["nodes"]}
        rev_ann = [
            {
                "before": rexp.describe_vreg(33, nodes_by_vr[33], None, "gpr", 31, 29),
                "after": rexp.describe_vreg(34, nodes_by_vr[34], None, "gpr", 30, 29),
                "essential": True,
            }
        ]
        pat, _, hint = rexp.classify_inversion_pattern("gpr", rev_ann, targets, diff_targets)
        self.assertEqual(pat, "saved_inline_or_new_temp_obj_vs_local")
        self.assertIn("@1990", hint)
        self.assertIn("name", hint)

    def test_static_impossibility_tagproc_and_r6_pool_mismatch(self) -> None:
        # Case 1: TagProcCompareIds shape: v34 interferes with phys r4, v35 only interferes with [1, 34].
        # Target: v34 -> r0, v35 -> r4 (impossible: v35 lacks interference with r3!).
        snap1 = _make_snapshot(
            [
                _make_node(34, [1, 4, 35], phys=3),
                _make_node(35, [1, 34], phys=0),
            ],
            [35, 34],
        )
        sol1 = rexp.solve_reachability(snap1, {34: 0, 35: 4}, {34: 0, 35: 4}, self.cm, self.ic)
        self.assertEqual(sol1["status"], "unreachable")
        self.assertEqual(sol1["method"], "static_proof")
        kinds1 = {b["kind"] for b in sol1["blocking_reasons"]}
        self.assertIn("missing_volatile_blocker_edge", kinds1)

        # Case 2: R6 mixed-pool mismatch: v32 doesn't cross a call (only interferes with [1, 33]),
        # yet retail assigns saved r31!
        snap2 = _make_snapshot(
            [
                _make_node(32, [1, 33], phys=3),
                _make_node(33, [1, 32], phys=0),
            ],
            [33, 32],
        )
        sol2 = rexp.solve_reachability(snap2, {32: 31}, {32: 31}, self.cm, self.ic)
        self.assertEqual(sol2["status"], "unreachable")
        self.assertEqual(sol2["method"], "static_proof")
        kinds2 = {b["kind"] for b in sol2["blocking_reasons"]}
        self.assertIn("pool_mismatch_call_liveness", kinds2)

    def test_decoupled_and_astar_on_large_24_web_graph(self) -> None:
        # 12 volatile-safe webs (v44..v55) + 12 call-crossing saved webs (v32..v43).
        # Retail swaps v42 (r30) and v43 (r31) while keeping all other 10 saved webs fixed!
        saved_vregs = list(range(32, 44))  # 12 saved webs -> 12! = 479M (way above brute force)
        vol_vregs = list(range(44, 56))    # 12 volatile-safe webs
        vnodes = []
        for v in saved_vregs:
            nbrs = VOLATILES + [1] + [u for u in saved_vregs if u != v]
            # Baseline simplify_order is descending: v43->31, v42->30, ..., v32->20
            phys = 31 - (43 - v)
            vnodes.append(_make_node(v, nbrs, phys=phys, obj=f"0x1000{v:04x}", obj_name=f"loc_{v}"))
        for v in vol_vregs:
            # Each volatile web only interferes with r1 and v32..v34 (volatile-safe!).
            vnodes.append(_make_node(v, [1, 32, 33], phys=0))

        order = list(reversed(vol_vregs)) + list(reversed(saved_vregs))
        snap = _make_snapshot(vnodes, order)
        # Swap v42 (r30 -> r31) and v43 (r31 -> r30), pin v32..v41!
        targets = {v: 31 - (43 - v) for v in saved_vregs}
        targets[42] = 31
        targets[43] = 30
        diff_targets = {42: 31, 43: 30}

        sol = rexp.solve_reachability(snap, targets, diff_targets, self.cm, self.ic)
        self.assertEqual(sol["status"], "order_reachable")
        self.assertEqual(sol["method"], "astar_saved_cohort_decoupled")
        self.assertEqual(sol["inversions"], 1)
        self.assertEqual(
            [(r["before"], r["after"]) for r in sol["required_reversals"] if r["essential"]],
            [(42, 43)],
        )

    def test_preclaimed_r31_exact_replay_and_summary_generation(self) -> None:
        # Simulate MemManager::initialize with save_cursor=1 (r31 pre-claimed, claim_colors=[30..14]).
        before = _make_snapshot(
            [
                _make_node(32, VOLATILES + [1, 33], phys=-1, obj="0x1000", obj_name="a"),
                _make_node(33, VOLATILES + [1, 32], phys=-1, obj="0x1040", obj_name="b"),
            ],
            [33, 32],
            save_cursor=1,
            claim_colors=list(range(30, 13, -1)),
            available_colors=28,
        )
        after = _make_snapshot(
            [
                _make_node(32, VOLATILES + [1, 33], phys=29, obj="0x1000", obj_name="a"),
                _make_node(33, VOLATILES + [1, 32], phys=30, obj="0x1040", obj_name="b"),
            ],
            [33, 32],
            save_cursor=1,
            claim_colors=list(range(30, 13, -1)),
            available_colors=28,
        )
        after["select_succeeded"] = True

        # Build minimal retail vs decomp insns where r30 <-> r29 are swapped.
        d_insns = [
            _insn(0x00, "or", operands=(30, 3, 3), reg_fields=(("gpr", 30), ("gpr", 3), ("gpr", 3)), def_reg=("gpr", 30), use_regs=(("gpr", 3), ("gpr", 3)), word=1, asm="mr r30, r3"),
            _insn(0x04, "or", operands=(29, 4, 4), reg_fields=(("gpr", 29), ("gpr", 4), ("gpr", 4)), def_reg=("gpr", 29), use_regs=(("gpr", 4), ("gpr", 4)), word=2, asm="mr r29, r4"),
            _insn(0x08, "b", link=True, word=3, asm="bl helper"),
            _insn(0x0C, "add", operands=(3, 30, 29), reg_fields=(("gpr", 3), ("gpr", 30), ("gpr", 29)), def_reg=("gpr", 3), use_regs=(("gpr", 30), ("gpr", 29)), word=4, asm="add r3, r30, r29"),
            _insn(0x10, "bclr", bo=20, bi=0, word=5, asm="blr"),
        ]
        r_insns = [
            _insn(0x00, "or", operands=(29, 3, 3), reg_fields=(("gpr", 29), ("gpr", 3), ("gpr", 3)), def_reg=("gpr", 29), use_regs=(("gpr", 3), ("gpr", 3)), word=11, asm="mr r29, r3"),
            _insn(0x04, "or", operands=(30, 4, 4), reg_fields=(("gpr", 30), ("gpr", 4), ("gpr", 4)), def_reg=("gpr", 30), use_regs=(("gpr", 4), ("gpr", 4)), word=12, asm="mr r30, r4"),
            _insn(0x08, "b", link=True, word=3, asm="bl helper"),
            _insn(0x0C, "add", operands=(3, 29, 30), reg_fields=(("gpr", 3), ("gpr", 29), ("gpr", 30)), def_reg=("gpr", 3), use_regs=(("gpr", 29), ("gpr", 30)), word=14, asm="add r3, r29, r30"),
            _insn(0x10, "bclr", bo=20, bi=0, word=5, asm="blr"),
        ]

        with tempfile.TemporaryDirectory() as tmp:
            snap_dir = Path(tmp)
            (snap_dir / "b.json").write_text(json.dumps(before), encoding="utf-8")
            (snap_dir / "a.json").write_text(json.dumps(after), encoding="utf-8")
            mfn = {
                "captured": True,
                "function_identity": {"name": "demo__Fv", "mangled_name": "demo__Fv"},
                "snapshots": [{"register_class": "gpr", "attempt": 1, "before": "b.json", "after": "a.json"}],
            }
            rec = rexp.analyze_captured_function(
                row={"unit": "main/demo", "symbol": "demo__Fv", "rule": "R2_saved_pair_birth_order", "size": "20"},
                r_insns=r_insns,
                d_insns=d_insns,
                manifest_fn=mfn,
                snap_dir=snap_dir,
                cm=self.cm,
                ic=self.ic,
            )
            self.assertEqual(rec["top_class"], "a")
            self.assertTrue(rec["replay_exact"])
            self.assertEqual(rec["per_class"]["gpr"]["inversions"], 1)

            md = rexp.build_summary_markdown(
                {
                    "tsv_path": "demo.tsv",
                    "stats": {
                        "total_tsv": 2,
                        "total_units": 2,
                        "wii11_units": 1,
                        "wii11_functions": 1,
                        "skipped_units": 1,
                        "skipped_functions": 1,
                        "captured_functions": 1,
                        "replayed_functions": 1,
                        "exact_select_replay": 1,
                        "exact_full_replay": 1,
                        "class_counts": {"a": 1},
                        "sub_class_counts": {"order_reachable": 1},
                        "capture_seconds": 1.0,
                        "analysis_seconds": 0.1,
                        "elapsed_seconds": 1.1,
                    },
                    "results": [rec],
                    "skipped": [{"unit": "main/skip", "symbol": "s", "skip_reason": "compiler=GC/3.0a5.2"}],
                }
            )
            self.assertIn("demo__Fv", md)
            self.assertIn("compiler=GC/3.0a5.2", md)

    def test_resume_reuses_completed_tu_cache(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            cache = Path(tmp) / "tu_cache"
            tu_dir = cache / rexp.unit_slug("main/foo/Bar")
            (tu_dir / "snapshots").mkdir(parents=True)
            (tu_dir / "snapshots" / "manifest.json").write_text("{}", encoding="utf-8")
            (tu_dir / "out.o").write_bytes(b"\x7fELF")
            (tu_dir / "tu_capture_done.json").write_text(
                json.dumps({"unit": "main/foo/Bar", "returncode": 0, "elapsed_seconds": 1.2}),
                encoding="utf-8",
            )
            cu = rexp.rc_cap.CompileUnit(
                unit="main/foo/Bar",
                object_target="build/us/src/foo/Bar.o",
                rule="mwcc_sjis",
                source="src/foo/Bar.cpp",
                mw_version="Wii/1.1",
                cflags=["-O4,p"],
            )
            # With resume=True, must NOT call Docker (even with bogus image/paths).
            meta = rexp.capture_unit_in_docker(
                compile_unit=cu,
                tu_cache_dir=cache,
                repo_root=Path("/nonexistent"),
                sister_repo=Path("/nonexistent"),
                compiler_path=Path("/nonexistent"),
                image="nonexistent",
                platform="linux/arm64",
                timeout=5,
                resume=True,
            )
            self.assertTrue(meta["cached"])
            self.assertEqual(meta["returncode"], 0)

    def test_joint_2opt_resolves_disjoint_loop_same_color_webs(self) -> None:
        # Two disjoint loops reuse r29 and r30:
        # Loop 1: v40 (r29) interferes with v42 (r30), both match retail (r29->r29, r30->r30).
        # Loop 2: v37 (r29) interferes with v47 (r30), retail swaps them (r29->r30, r30->r29).
        # Because v37 < v40 yet v37 belongs to Loop 2 (later offset), rank-only matching
        # would cross-wire v37->Loop1 and v40->Loop2; joint 2-opt must fix it!
        snap = _make_snapshot(
            [
                _make_node(32, VOLATILES + [1, 37, 40, 42, 47], phys=31, obj="0x080", obj_name="self"),
                _make_node(37, VOLATILES + [1, 32, 47], phys=29, obj="0x100", obj_name="p"),
                _make_node(40, VOLATILES + [1, 32, 42], phys=29, obj="0x200", obj_name="@501"),
                _make_node(42, VOLATILES + [1, 32, 40], phys=30, obj="0x300", obj_name="@497"),
                _make_node(47, VOLATILES + [1, 32, 37], phys=30),
            ],
            [32, 47, 42, 40, 37],
        )
        dw_l1_29 = rexp.DisasmWeb(
            0, "gpr", 29, 29, {29: 5}, 5, 1.0, [10, 12], [10], [12],
            0x28, 0x30, False, False, False, True, True, True, [30], ["mr r29, r31"], ["lwz r3, 0(r29)"], False,
        )
        dw_l1_30 = rexp.DisasmWeb(
            1, "gpr", 30, 30, {30: 5}, 5, 1.0, [10, 12], [10], [12],
            0x28, 0x30, False, False, False, False, True, True, [29], ["li r30, 0"], ["mr r5, r30"], False,
        )
        dw_l2_29 = rexp.DisasmWeb(
            2, "gpr", 29, 30, {30: 5}, 5, 1.0, [40, 44], [40], [44],
            0xA0, 0xB0, False, False, False, True, True, True, [30], ["mr r29, r31"], ["lwz r3, 0(r29)"], False,
        )
        dw_l2_30 = rexp.DisasmWeb(
            3, "gpr", 30, 29, {29: 5}, 5, 1.0, [40, 44], [40], [44],
            0xA0, 0xB0, False, False, False, False, True, True, [29], ["rlwinm. r30, r0, 0, 0, 30"], ["mr r5, r30"], False,
        )
        mapping = rexp.map_disasm_webs_to_snapshot(
            snap, [dw_l1_29, dw_l1_30, dw_l2_29, dw_l2_30], self.cm
        )
        # Joint 2-opt must map Loop 2's swap onto interfering pair (v37, v47), not (v40, v47)!
        self.assertEqual(mapping["diff_targets"], {37: 30, 47: 29})
        sol = rexp.solve_reachability(snap, mapping["targets"], mapping["diff_targets"], self.cm, self.ic)
        self.assertEqual(sol["status"], "order_reachable")
        self.assertEqual(sol["inversions"], 2)
        self.assertTrue(
            any(r["after"] == 47 for r in sol["required_reversals"])
        )


if __name__ == "__main__":
    unittest.main()
