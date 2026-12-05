"""Unit tests for tools/coop/regalloc_permute.py and tools/coop/lib/cmini.py.

Pure-Python: no compiler, no tree access.  They pin down the parser, the
semantic guards on each mutation kind (purity / independence), edit
composition, and the tree-safety refusals.
"""
from __future__ import annotations

import pathlib
import sys
import tempfile
import unittest
from unittest import mock

REPO = pathlib.Path(__file__).resolve().parents[3]
if str(REPO) not in sys.path:
    sys.path.insert(0, str(REPO))

from tools.coop import regalloc_permute as rp  # noqa: E402
from tools.coop.lib import cmini  # noqa: E402


def model(src: str, locus=()) -> rp.FnModel:
    start = src.index("void ") if "void " in src else 0
    return rp.FnModel(src, (start, len(src)), set(locus))


def descs(muts, kind):
    return [m.desc for m in muts if m.kind == kind]



class RegallocPermuteTests(unittest.TestCase):

    def test_tokenize_skips_comments_and_keeps_offsets(self):
        src = "a = b /* c */ + 1.5f; // d\n"
        toks = cmini.tokenize(src, 0, len(src))
        assert [t.text for t in toks] == ["a", "=", "b", "+", "1.5f", ";"]
        assert all(src[t.start:t.end] == t.text for t in toks)


    def test_parse_expr_precedence_and_casts(self):
        src = "x = (u32)p->a + b * c"
        toks = cmini.tokenize(src, 0, len(src))
        n = cmini.parse_expr(toks, 0, len(toks), {"u32"}, {"x", "p", "b", "c"})
        assert n.kind == "assign"
        rhs = n.kids[1]
        assert rhs.kind == "bin" and rhs.op == "+"
        assert rhs.kids[0].kind == "cast"
        assert rhs.kids[1].kind == "bin" and rhs.kids[1].op == "*"


    def test_paren_local_is_not_a_cast(self):
        src = "(a) - b"
        toks = cmini.tokenize(src, 0, len(src))
        n = cmini.parse_expr(toks, 0, len(toks), set(), {"a", "b"})
        assert n.kind == "bin" and n.op == "-" and n.kids[0].kind == "paren"


    def test_statements_and_decls(self):
        src = "void f(int a) {\n    int x, y = 2;\n    if (a) { x = 1; } else x = 2;\n    for (int i = 0; i < 4; i++) y += i;\n    return;\n}\n"
        m = model(src)
        kinds = [s.kind for s in m.a.body]
        assert kinds == ["decl", "if", "for", "jump"]
        assert m.a.body[0].decl_names == ["x", "y"]
        assert m.a.params == ["a"]
        assert set(m.a.locals) >= {"x", "y", "i"}


    def test_unparseable_statement_is_opaque_not_guessed(self):
        src = "void f(int a) {\n    int x = a;\n    foo<int>(a);\n}\n"
        m = model(src)
        effs = [m.stmt_effects(s) for s in m.a.body]
        assert effs[1].opaque
        assert not rp.FnModel.independent(effs[0], effs[1])



    def test_commute_only_pure_operands(self):
        src = "void f(int a, int b) {\n    int x = a + b;\n    int y = g() + a;\n}\n"
        muts = model(src).generate()
        c = descs(muts, "commute")
        assert any("`a + b` -> `b + a`" in d for d in c)
        assert not any("g()" in d for d in c)   # call operand: evaluation order is observable


    def test_commute_adds_parens_for_left_assoc_chain(self):
        src = "void f(int a, int b, int c) {\n    int x = a + b + c;\n}\n"
        muts = model(src).generate()
        assert any("-> `c + (a + b)`" in d for d in descs(muts, "commute"))


    def test_flip_comparison(self):
        src = "void f(int a, int b) {\n    if (a < b) return;\n}\n"
        muts = model(src).generate()
        assert any("-> `b > a`" in d for d in descs(muts, "flip"))


    def test_move_respects_data_dependence(self):
        src = "void f(int a) {\n    int x = a;\n    int y = x + 1;\n    int z = a * 2;\n}\n"
        muts = model(src).generate()
        mv = descs(muts, "move")
        assert not any(d.startswith("move `int y = x + 1;` above `int x = a;`") for d in mv)
        assert any(d.startswith("move `int z = a * 2;` above `int y = x + 1;`") for d in mv)


    def test_move_never_crosses_call_with_memory_access(self):
        src = "void f(S* p) {\n    int x = p->a;\n    g();\n}\n"
        muts = model(src).generate()
        assert not descs(muts, "move")


    def test_move_never_hoists_load_above_guard(self):
        src = "void f(S* p) {\n    if (p == 0) return;\n    int x = p->a;\n}\n"
        muts = model(src).generate()
        assert not descs(muts, "move")


    def test_two_calls_never_reordered(self):
        src = "void f() {\n    g();\n    h();\n}\n"
        assert not descs(model(src).generate(), "move")


    def test_compound_toggle_both_ways(self):
        src = "void f(int a, int x) {\n    x = x + a;\n    x -= a;\n}\n"
        d = descs(model(src).generate(), "compound")
        assert any("-> `x += a`" in s for s in d)
        assert any("-> `x = x - a`" in s for s in d)


    def test_declorder_and_sink(self):
        src = "void f(int a) {\n    int x, y;\n    int z;\n    a++;\n    z = a;\n    x = y = z;\n}\n"
        muts = model(src).generate()
        assert any("`x, y` -> `y, x`" in d for d in descs(muts, "declorder"))
        sink = [m for m in muts if m.kind == "sink"]
        assert sink and sink[0].line_delta == -1
        out = rp.apply_edits(src, sink[0].edits)
        assert "    int z = a;\n" in out and "    int z;\n" not in out


    def test_locus_orders_mutations_first(self):
        src = "void f(int a, int b) {\n    int x = a + b;\n    int y = a * b;\n    int t = b + 1;\n}\n"
        muts = model(src, locus={"t"}).generate()
        assert muts[0].locus > 0



    def test_edits_compose_and_conflicts_rejected(self):
        text = "0123456789"
        assert rp.apply_edits(text, [(1, 2, "A"), (5, 5, "B")]) == "0A234B56789"
        assert rp.edits_compatible([(1, 4, "x"), (2, 2, "y")]) is False
        assert rp.edits_compatible([(1, 4, "x"), (4, 4, "y")]) is True
        assert rp.edits_compatible([(3, 3, "x"), (3, 3, "y")]) is False


    def test_move_roundtrip_preserves_line_count(self):
        src = "void f(int a, int b) {\n    int x = a;\n    int y = b;\n    g(x, y);\n}\n"
        for m in model(src).generate():
            if m.kind == "move":
                out = rp.apply_edits(src, m.edits)
                assert out.count("\n") == src.count("\n")
                assert sorted(out.splitlines()) == sorted(src.splitlines())



    def test_excluded_units_are_refused(self):
        assert rp.is_excluded("main/kyoshin/cf/CfGameManager", rp.DEFAULT_EXCLUDE)
        assert rp.is_excluded("kyoshin/CCol6System", rp.DEFAULT_EXCLUDE)
        assert not rp.is_excluded("main/kyoshin/cf/CfTFile", rp.DEFAULT_EXCLUDE)


    def test_tree_guard_refuses_unledgered(self):
        unit = {"name": "main/kyoshin/cf/CfTFile", "base_path": "build/us/src/kyoshin/cf/CfTFile.o",
                "metadata": {"source_path": "src/kyoshin/cf/CfTFile.cpp"}}
        with mock.patch.object(rp, "unledgered_set", lambda: {"src/kyoshin/cf/CfTFile.cpp"}):
            self.assertEqual(rp.tree_guard(unit, ()), "unledgered_tu")
        with mock.patch.object(rp, "unledgered_set", lambda: {"src/kyoshin/cf/CfTFile.hpp"}), \
                mock.patch.object(rp, "tu_deps", lambda u: ["src/kyoshin/cf/CfTFile.hpp"]):
            self.assertTrue(rp.tree_guard(unit, ()).startswith("unledgered_dep"))

    def test_verify_refuses_changed_tu(self):
        with tempfile.TemporaryDirectory() as td:
            tmp_path = pathlib.Path(td)
            src = tmp_path / "X.cpp"
            src.write_bytes(b"changed")
            unit = {"name": "main/x/X", "base_path": "build/us/src/x/X.o", "metadata": {"source_path": str(src)}}
            with mock.patch.object(rp, "source_path", lambda u: src), \
                    mock.patch.object(rp, "_lock", lambda: open(tmp_path / "lock", "a+")):
                res = rp.verify_in_tree(unit, "f", b"original", b"new", tmp_path / "v")
            self.assertEqual(res, {"ok": False, "why": "tu_changed_since_read"})
            self.assertEqual(src.read_bytes(), b"changed")

    def test_faithful_delta_detects_rise(self):
        a = "void f() { int x = 1; }\n"
        b = "void f() { asm { nop } }\n"
        d = rp.faithful_delta(a, b)
        assert any(v > 0 for v in d.values())


    def test_hoist_for_loop_variable(self):
        src = "void f(S* d) {\n    int n = d->c;\n    for (int i = 0; i < n; i++) g(i);\n}\n"
        hs = [m for m in model(src).generate() if m.kind == "hoist"]
        outs = [rp.apply_edits(src, m.edits) for m in hs]
        self.assertTrue(any("    int i;\n    int n = d->c;\n    for (i = 0;" in o for o in outs))

    def test_hoist_skips_name_reused_elsewhere(self):
        src = "void f(S* d) {\n    for (int i = 0; i < 2; i++) g(i);\n    for (int i = 0; i < 3; i++) g(i);\n}\n"
        self.assertFalse([m for m in model(src).generate() if m.kind == "hoist"])

    def test_inline_single_use_local(self):
        src = "void f(S* d, int a) {\n    int n = d->c;\n    int k = a + 1;\n    g(n, k);\n}\n"
        ins = [m for m in model(src).generate() if m.kind == "inline"]
        outs = [rp.apply_edits(src, m.edits) for m in ins]
        self.assertTrue(any("g(n, (a + 1));" in o for o in outs))

    def test_inline_never_moves_load_past_call(self):
        src = "void f(S* d) {\n    int n = d->c;\n    h();\n    g(n);\n}\n"
        self.assertFalse([m for m in model(src).generate() if m.kind == "inline"])

    def test_identical_operands_not_commuted(self):
        src = "void f(float x) {\n    float y = x * x;\n}\n"
        self.assertFalse(descs(model(src).generate(), "commute"))


if __name__ == '__main__':
    unittest.main()
