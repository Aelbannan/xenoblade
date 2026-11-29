import json
import tempfile
import unittest
from pathlib import Path

from tools.coop import regalloc_plan as rp


def _sample_explain() -> dict:
    return {
        "format": "xb-regalloc-explain-v1",
        "results": [
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "foo__3FooFv",
                "rule": "R2_saved_pair_birth_order",
                "confidence": "high",
                "size": 116,
                "tsv_pct": "98.97",
                "tsv_reg_pairs": "gpr:30<->31",
                "class": "order_reachable",
                "top_class": "a",
                "sub_class": "order_reachable",
                "replay_exact": True,
                "primary_reg_class": "gpr",
                "pattern": "saved_inline_or_new_temp_obj_vs_local",
                "suggested_change": "mint name after @1990",
                "per_class": {
                    "gpr": {
                        "status": "order_reachable",
                        "method": "exact_inverse_coloring",
                        "attempts": 1,
                        "select_replay_exact": True,
                        "simplify_order_exact": True,
                        "full_replay_exact": True,
                        "available_colors": 29,
                        "save_cursor": 0,
                        "active_webs": 8,
                        "diff_targets": {"33": 31, "34": 30},
                        "pinned_targets_count": 4,
                        "inversions": 1,
                        "unmapped_diffs_count": 0,
                        "ambiguous_diffs_count": 0,
                        "target_details": [
                            {
                                "vreg": 33,
                                "label": "v33 (name, r30->r31)",
                                "role": "named_local",
                                "object_name": "name",
                                "our_color": 30,
                                "target_color": 31,
                                "degree": 6,
                                "high_degree": False,
                                "disasm": {
                                    "first_offset": "0x10",
                                    "last_offset": "0x40",
                                    "def_asms": ["mr r30, r3"],
                                    "use_asms": ["mr r4, r30"],
                                },
                            },
                        ],
                        "required_reversals": [
                            {
                                "before": {
                                    "vreg": 33,
                                    "label": "v33 (name, r30->r31)",
                                    "role": "named_local",
                                    "object_name": "name",
                                    "our_color": 30,
                                    "target_color": 31,
                                    "degree": 6,
                                    "high_degree": False,
                                    "disasm": {"def_asms": ["mr r30, r3"], "use_asms": []},
                                },
                                "after": {
                                    "vreg": 34,
                                    "label": "v34 (@1990, r31->r30)",
                                    "role": "compiler_temp_obj",
                                    "object_name": "@1990",
                                    "our_color": 31,
                                    "target_color": 30,
                                    "degree": 6,
                                    "high_degree": False,
                                    "disasm": {"def_asms": ["mr r31, r3"], "use_asms": []},
                                },
                                "essential": True,
                            }
                        ],
                        "blocking_reasons": [],
                    }
                },
            },
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "bar_mech",
                "rule": "R4b_volatile_eval_order",
                "confidence": "medium",
                "size": 64,
                "tsv_pct": "97.50",
                "tsv_reg_pairs": "gpr:6<->7",
                "class": "order_reachable",
                "top_class": "a",
                "sub_class": "order_reachable",
                "replay_exact": True,
                "primary_reg_class": "gpr",
                "pattern": "volatile_named_locals_order",
                "per_class": {
                    "gpr": {
                        "status": "order_reachable",
                        "method": "exact_volatile_component_decoupled",
                        "attempts": 1,
                        "select_replay_exact": True,
                        "full_replay_exact": True,
                        "available_colors": 29,
                        "save_cursor": 0,
                        "active_webs": 5,
                        "inversions": 1,
                        "unmapped_diffs_count": 0,
                        "ambiguous_diffs_count": 0,
                        "target_details": [],
                        "required_reversals": [
                            {
                                "before": {
                                    "vreg": 35,
                                    "label": "v35 (p, r7->r6)",
                                    "role": "named_local",
                                    "object_name": "p",
                                    "our_color": 7,
                                    "target_color": 6,
                                    "degree": 3,
                                    "high_degree": False,
                                    "disasm": {"def_asms": ["mr r7, r3"], "use_asms": []},
                                },
                                "after": {
                                    "vreg": 36,
                                    "label": "v36 (result, r6->r7)",
                                    "role": "named_local",
                                    "object_name": "result",
                                    "our_color": 6,
                                    "target_color": 7,
                                    "degree": 3,
                                    "high_degree": False,
                                    "disasm": {"def_asms": ["li r6, 0"], "use_asms": []},
                                },
                                "essential": True,
                            }
                        ],
                        "blocking_reasons": [],
                    }
                },
            },
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "baz_graph",
                "rule": "R4a_r0_base_exclusion",
                "confidence": "low",
                "size": 200,
                "tsv_pct": "99.10",
                "tsv_reg_pairs": "gpr:4<->6",
                "class": "unreachable_by_order",
                "top_class": "b",
                "sub_class": "unreachable_by_order",
                "replay_exact": True,
                "primary_reg_class": "gpr",
                "pattern": None,
                "per_class": {
                    "gpr": {
                        "status": "unreachable",
                        "method": "static_proof",
                        "attempts": 1,
                        "select_replay_exact": True,
                        "full_replay_exact": True,
                        "available_colors": 29,
                        "save_cursor": 0,
                        "active_webs": 14,
                        "target_details": [
                            {
                                "vreg": 43,
                                "label": "v43 (req, r10->r6)",
                                "role": "named_local",
                                "object_name": "req",
                                "our_color": 10,
                                "target_color": 6,
                                "degree": 12,
                                "high_degree": False,
                                "disasm": {"def_asms": ["add r10, r6, r0"], "use_asms": []},
                            }
                        ],
                        "required_reversals": [],
                        "blocking_reasons": [
                            {
                                "kind": "direct_virtual_edge_conflict",
                                "vreg_a": 43,
                                "vreg_b": 61,
                                "target_color": 6,
                                "edge": [43, 61],
                                "detail": "v43 and v61 interfere with each other yet both target r6",
                            }
                        ],
                    }
                },
            },
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "r1_fn",
                "rule": "R1_operand_order",
                "confidence": "medium",
                "size": 48,
                "tsv_pct": "99.50",
                "tsv_reg_pairs": "",
                "class": "r1_commutative_only",
                "top_class": "c",
                "sub_class": "r1_commutative_only",
                "replay_exact": True,
                "n_commutative_swaps": 1,
                "detail": "Zero register-color diffs; only 1 commutative instruction(s) have swapped source operands.",
            },
            {
                "unit": "main/kyoshin/Foo",
                "symbol": "cap_fail",
                "rule": "R2_saved_pair_birth_order",
                "size": 120,
                "class": "capture_failed",
                "top_class": "c",
                "sub_class": "capture_failed",
                "replay_exact": False,
                "detail": "Container compile failed (rc=2)",
            },
        ],
    }


class RegallocPlanTests(unittest.TestCase):
    def test_find_function_span_skips_comment_and_struct(self):
        src = (
            "// Helper struct for bar_mech (r8):\n"
            "struct Helper {\n"
            "    int x;\n"
            "};\n"
            "\n"
            "int bar_mech(int a) {\n"
            "    int result = 0;\n"
            "    int p = a;\n"
            "    return result + p;\n"
            "}\n"
        )
        span = rp.find_function_span(src, "bar_mech")
        self.assertIsNotNone(span)
        assert span is not None
        self.assertEqual((span[2], span[3]), (6, 10))
        self.assertIn("int bar_mech(int a)", src[span[0] : span[1]])

    def test_build_plan_classes_edits_evidence_and_mechanical_flags(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            cpp = root / "src" / "kyoshin" / "Foo.cpp"
            cpp.parent.mkdir(parents=True)
            cpp.write_text(
                "void Foo::foo() {\n"
                "    const char* name = \"x\";\n"
                "    makeWork(name);\n"
                "}\n"
                "int bar_mech(int a) {\n"
                "    int result = 0;\n"
                "    int p = a;\n"
                "    return result + p;\n"
                "}\n"
                "int baz_graph(int x) {\n"
                "    int req = x + 1;\n"
                "    return req;\n"
                "}\n"
                "int r1_fn(int a, int b) {\n"
                "    return a + b;\n"
                "}\n",
                encoding="utf-8",
            )
            plan = rp.build_plan(_sample_explain(), root=root, generated_from="explain.json")

        self.assertEqual(plan["plan_kind"], "regalloc")
        self.assertIn("PLAN.md §17", plan["plan_rule"])
        self.assertIn("register", plan["plan_rule"])
        self.assertIn("asm", plan["plan_rule"])
        self.assertIn("fake temporaries", plan["plan_rule"])
        self.assertIn("#pragma", plan["plan_rule"])
        self.assertIn("✓", plan["plan_rule"])
        self.assertEqual(plan["class_counts"], {"a": 2, "b": 1, "c": 2})
        self.assertEqual(plan["mechanical_functions"], 2)

        by_sym = {f["symbol"]: f for f in plan["functions"]}

        # (a) non-mechanical
        f_foo = by_sym["foo__3FooFv"]
        self.assertEqual(f_foo["root_cause"], "saved_inline_or_new_temp_obj_vs_local")
        self.assertFalse(f_foo["mechanical"])
        self.assertEqual(f_foo["confidence"], "high")
        action = f_foo["proposed_edits"][0]["action"]
        self.assertIn("must create the value for `name`", action)
        self.assertIn("after `@1990`", action)
        self.assertIn("line 2", action)
        self.assertTrue(any("replay(gpr): select=exact" in ev for ev in f_foo["evidence"]))
        self.assertTrue(any("inversion(essential)" in ev for ev in f_foo["evidence"]))

        # (a) mechanical
        f_bar = by_sym["bar_mech"]
        self.assertEqual(f_bar["root_cause"], "volatile_named_locals_order")
        self.assertTrue(f_bar["mechanical"])
        self.assertIn("line 7", f_bar["proposed_edits"][0]["action"])
        self.assertIn("line 6", f_bar["proposed_edits"][0]["action"])

        # (b) graph-must-change
        f_baz = by_sym["baz_graph"]
        self.assertEqual(f_baz["root_cause"], "direct_virtual_edge_conflict")
        self.assertFalse(f_baz["mechanical"])
        self.assertIn("direct_virtual_edge_conflict", f_baz["proposed_edits"][0]["action"])
        self.assertIn("`req`", f_baz["proposed_edits"][0]["action"])
        self.assertTrue(any("blocking_edge(direct_virtual_edge_conflict)" in ev for ev in f_baz["evidence"]))

        # (c) r1_commutative_only (mechanical)
        f_r1 = by_sym["r1_fn"]
        self.assertEqual(f_r1["root_cause"], "r1_commutative_only")
        self.assertTrue(f_r1["mechanical"])
        self.assertEqual(f_r1["confidence"], "high")

        # (c) capture_failed
        f_cf = by_sym["cap_fail"]
        self.assertEqual(f_cf["root_cause"], "capture_failed")
        self.assertFalse(f_cf["mechanical"])
        self.assertEqual(f_cf["confidence"], "low")
        self.assertIn("capture_failed", plan["default_skip_causes"])

    def test_generated_regalloc_plan_json_counts(self):
        plan_path = rp.DEFAULT_OUTPUT
        self.assertTrue(plan_path.is_file(), f"missing {plan_path}")
        plan = json.loads(plan_path.read_text(encoding="utf-8"))
        self.assertEqual(plan["total_functions"], 317)
        self.assertEqual(plan["class_counts"], {"a": 177, "b": 95, "c": 45})
        self.assertEqual(plan["mechanical_functions"], 48)
        for fn in plan["functions"]:
            self.assertTrue(fn["root_cause"])
            self.assertTrue(fn["proposed_edits"])
            self.assertTrue(fn["evidence"])
            self.assertIn(fn["confidence"], ("high", "medium", "low"))


if __name__ == "__main__":
    unittest.main()
