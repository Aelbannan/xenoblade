import json
import tempfile
import unittest
from pathlib import Path

from tools.coop import regalloc_swap as rs


class RegallocSwapSyntheticTests(unittest.TestCase):
    def test_adjacent_init_order_swap(self):
        src = (
            "int sumTwo(const S* s) {\n"
            "    int a = s->x;\n"
            "    int b = s->y;\n"
            "    return a + b;\n"
            "}\n"
        )
        invs = [{"before_object": "b", "after_object": "a", "before_role": "named_local", "after_role": "named_local"}]
        cands = rs.find_swap_candidates_in_source(
            src, "sumTwo", "volatile_named_locals_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertTrue(cands)
        top = cands[0]
        self.assertEqual(top["strategy"], "init_order_swap")
        self.assertEqual(top["after_snippet"], "    int b = s->y;\n    int a = s->x;")
        self.assertIn("+    int b = s->y;\n     int a = s->x;\n-    int b = s->y;\n", top["patch"])

    def test_decl_order_swap_for_saved_locals(self):
        src = (
            "void loopFn(int x) {\n"
            "    int id;\n"
            "    u16 val;\n"
            "    val = (u16)callHelper(x);\n"
            "    id = x + 1;\n"
            "}\n"
        )
        invs = [{"before_object": "id", "after_object": "val", "before_role": "named_local", "after_role": "named_local"}]
        cands = rs.find_swap_candidates_in_source(
            src, "loopFn", "saved_named_locals_birth_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertTrue(cands)
        self.assertEqual(cands[0]["strategy"], "decl_order_swap")
        self.assertEqual(cands[0]["after_snippet"], "    u16 val;\n    int id;")
        self.assertIn("+    u16 val;\n     int id;\n-    u16 val;\n", cands[0]["patch"])

    def test_move_pure_field_read_across_distinct_field_write(self):
        src = (
            "void reissue(Obj* self) {\n"
            "    u32 valA = self->fA;\n"
            "    self->fOther = 1;\n"
            "    u32 valB = self->fB;\n"
            "    use(valA, valB);\n"
            "}\n"
        )
        invs = [{"before_object": "valB", "after_object": "valA", "before_role": "named_local", "after_role": "named_local"}]
        cands = rs.find_swap_candidates_in_source(
            src, "reissue", "volatile_named_locals_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertTrue(cands)
        self.assertEqual(cands[0]["strategy"], "init_order_swap")
        self.assertIn("+    u32 valB = self->fB;\n     u32 valA = self->fA;\n", cands[0]["patch"])

    def test_refuses_data_dependent_init_swap(self):
        src = (
            "int walk(Node* head) {\n"
            "    Node* cur = head->next;\n"
            "    Node* nxt = cur->next;\n"
            "    return nxt != 0;\n"
            "}\n"
        )
        invs = [{"before_object": "nxt", "after_object": "cur", "before_role": "named_local", "after_role": "named_local"}]
        cands = rs.find_swap_candidates_in_source(
            src, "walk", "volatile_named_locals_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertEqual(cands, [])

    def test_refuses_same_field_write_alias(self):
        src = (
            "void hazard(Obj* self) {\n"
            "    u32 valA = self->fA;\n"
            "    self->fA = 1;\n"
            "    self->fB = 99;\n"
            "    u32 valB = self->fB;\n"
            "    use(valA, valB);\n"
            "}\n"
        )
        invs = [{"before_object": "valB", "after_object": "valA", "before_role": "named_local", "after_role": "named_local"}]
        cands = rs.find_swap_candidates_in_source(
            src, "hazard", "volatile_named_locals_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertEqual(cands, [])

    def test_commutative_fp_mul_inside_call_arg(self):
        src = (
            "void pose(Pose* src, Pose* dst, f32 r) {\n"
            "    dst->x -= r * SinFIdx(40.743664f * src->field_18);\n"
            "}\n"
        )
        invs = [{
            "before_object": None,
            "before_role": "const_temp",
            "before_def_asms": ["lfs f2, 0(r0) [@20706]"],
            "after_object": None,
            "after_role": "ir_temp",
            "after_def_asms": ["lfs f0, 24(r30)"],
        }]
        cands = rs.find_swap_candidates_in_source(
            src, "pose", "fpr_volatile_eval_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertTrue(cands)
        top = cands[0]
        self.assertEqual(top["strategy"], "commutative_expr_swap")
        self.assertIn("SinFIdx(src->field_18 * 40.743664f)", top["after_snippet"])

    def test_commutative_bitwise_and_temp_vs_temp(self):
        src = (
            "u32 getBits(Bsr* bsr, s32 bits, s32 shift) {\n"
            "    return bit_masks[bits] & ((s32)bsr->bitBuf >> shift);\n"
            "}\n"
        )
        invs = [{
            "before_object": None,
            "before_role": "ir_temp",
            "before_def_asms": ["addi r5, r5, 0 [bit_masks]"],
            "after_object": None,
            "after_role": "ir_temp",
            "after_def_asms": ["lwz r3, 8(r30)"],
        }]
        cands = rs.find_swap_candidates_in_source(
            src, "getBits", "volatile_eval_order_temp_vs_temp", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertTrue(cands)
        self.assertIn("return ((s32)bsr->bitBuf >> shift) & bit_masks[bits];", cands[0]["after_snippet"])

    def test_r1_never_misparses_pointer_decl_or_side_effects(self):
        src = (
            "int tricky(void* raw, int* p) {\n"
            "    MyObj* obj = (MyObj*)raw;\n"
            "    MyObj* other;\n"
            "    int a = sideEffect() + obj->x;\n"
            "    int b = (*p)++ + obj->y;\n"
            "    int c = obj->x - obj->y;\n"
            "    if (c == 0) return 0;\n"
            "    return a;\n"
            "}\n"
        )
        cands = rs.find_swap_candidates_in_source(
            src, "tricky", "r1_commutative_only", required_inversions=(), source_path="src/test.cpp"
        )
        self.assertEqual(cands, [])

    def test_fpr_skips_unrelated_integer_mul(self):
        src = (
            "void mix(S* a, int idx) {\n"
            "    s16* tri = (s16*)((u8*)a->ptr + idx * 6);\n"
            "    use(tri);\n"
            "}\n"
        )
        invs = [{"before_object": None, "before_role": "ir_temp", "before_def_asms": ["ps_mul f4, f4, f3"],
                 "after_object": None, "after_role": "ir_temp", "after_def_asms": ["ps_madd f3, f2, f4, f3"]}]
        cands = rs.find_swap_candidates_in_source(
            src, "mix", "fpr_volatile_eval_order", required_inversions=invs, source_path="src/test.cpp"
        )
        self.assertEqual(cands, [])

    def test_dry_run_does_not_modify_source_file(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            cpp = root / "src" / "a.cpp"
            cpp.parent.mkdir(parents=True)
            orig = "int f(int x, int y) {\n    return x + y;\n}\n"
            cpp.write_text(orig, encoding="utf-8")
            plan = {
                "functions": [{
                    "unit": "main/a",
                    "source_path": "src/a.cpp",
                    "symbol": "f",
                    "root_cause": "r1_commutative_only",
                    "mechanical": True,
                }]
            }
            rep = rs.generate_swap_candidates(plan, root=root, plan_path="plan.json")
            self.assertEqual(rep["with_candidate_patch"], 1)
            self.assertEqual(cpp.read_text(encoding="utf-8"), orig)

    def test_emitted_swap_candidates_json_valid(self):
        if not rs.DEFAULT_OUT.is_file():
            self.skipTest(f"{rs.DEFAULT_OUT} not generated (lives under /tmp, wiped on reboot)")
        for p in (rs.DEFAULT_OUT, rs.DEFAULT_COPY_TO):
            self.assertTrue(p.is_file(), f"missing {p}")
            data = json.loads(p.read_text(encoding="utf-8"))
            self.assertEqual(data["mode"], "dry-run")
            self.assertEqual(data["total_mechanical"], 48)
            self.assertGreater(data["with_candidate_patch"], 0)
            for item in data["candidates"]:
                if item["status"] == "candidate_found":
                    self.assertTrue(item["patch"].startswith("--- "))
                    self.assertIn("@@ ", item["patch"])


if __name__ == "__main__":
    unittest.main()
