"""The extra edits, the walk and the reduction of mutate.py; no compiler needed."""
import random
import re
import unittest
from collections import Counter
from types import SimpleNamespace
from unittest import mock

from tools.coop import mutate, sweep
from tools.coop.lib import cmini

FN = """void CFoo::step(int n, const CVec3& at) {
    List<int>::iterator it = mList.begin();
    CVec3 pos;
    pos.x = at.x;
    pos.y = at.y;
    pos.z = at.z;
    int id = mTable[n];
    int half = n / 2;
    mCount = id;
    mLast = half;
    mFirst = 0;
    mEnd = 0;
    if (*it == n) {
        mOther = mTable[n];
    }
    use(pos);
}"""
TABLES = (cmini.gather_typenames("struct CVec3 {}; class CFoo {}; class List {};"), {}, {})


def texts(kind, src=FN):
    ms = [m for m in mutate.Gen(src, *TABLES, True).generate() if m.kind == kind]
    return [sweep.with_muts(sweep.State(src), [m]).text for m in ms]


class MutateTest(unittest.TestCase):
    def test_extra_edits(self):
        assert any("mLast = half;\n    mCount = id;" in t for t in texts("swap"))
        assert any("pos = at;" in t and "pos.y" not in t for t in texts("copy"))
        assert any("mEnd = mFirst = 0;" in t for t in texts("chain"))
        assert any("const int half = n / 2;" in t for t in texts("const"))
        assert any("mOther = id;" in t for t in texts("local-use"))
        assert any("step(int n, CVec3 at)" in t for t in texts("param"))

    def test_edits_have_their_inverse(self):
        chained = next(t for t in texts("chain") if "mEnd = mFirst = 0;" in t)
        assert any("mFirst = 0; mEnd = 0;" in t for t in texts("chain", chained))
        whole = next(t for t in texts("copy") if "pos = at;" in t)
        assert any("pos.x = at.x; pos.y = at.y; pos.z = at.z;" in t for t in texts("copy", whole))

    def test_short_function_of_a_header_written_out(self):
        table = [m for m in mutate.SHORT.findall("f32 lengthXZ() const { return sqrt(x*x + z*z); } inline f32 kmh(f32 v) { return 1000.0f * v / 3600.0f; }")]
        assert [m[0] for m in table] == ["lengthXZ", "kmh"]
        with mock.patch.object(mutate.Gen, "short", {n: ([re.search(r"\w+$", x)[0] for x in p.split(",") if x], b) for n, p, _, b in table}):
            got = texts("expand", "void CFoo::go(CVec3& at) {\n    f32 a = at.lengthXZ() + kmh(mSpeed);\n    use(a);\n}")
        assert any("(sqrt(at.x*at.x+at.z*at.z)) + kmh" in t for t in got), got
        assert any("(1000.0f*mSpeed/3600.0f)" in t for t in got), got

    def test_switch_and_if_chain(self):
        src = "int CFoo::go(int n) {\n    int a = 0;\n    if (n == 1) {\n        a = 3;\n    } else if (n == 2) {\n        a = 4;\n    } else {\n        a = 5;\n    }\n    return a;\n}"
        one = next(iter(texts("switch", src)))
        assert "switch (n) { case 1:" in one and "default:" in one
        back = next(iter(texts("switch", one)))
        assert "if (n == 1)" in back and "else if (n == 2)" in back and "switch" not in back

    def test_value_through_a_reference(self):
        ms = [m for m in mutate.Gen(FN, *TABLES, True).generate() if "through a reference parameter" in m.desc]
        assert ms and all(m.kind in sweep.PROBE_ONLY and m.helpers for m in ms)

    def test_dependent_stores_stay(self):
        src = FN.replace("mLast = half;", "mLast = mCount;")
        assert not any("mLast = mCount;\n    mCount = id;" in t for t in texts("swap", src))

    def test_nested_template_type_is_a_declaration(self):
        g = mutate.Gen(FN, *TABLES, True)
        assert g.types["it"] == "List<int>::iterator"

    def test_step_edits_function_and_callee(self):
        help_ = "static int help(int a) {\n    int b = a * 4;\n    int c = a + 1;\n    return b + c;\n}"
        base = sweep.State(FN, (), (), (("help", help_),))
        c = dict(tables=TABLES, member=True)
        rng, seen = random.Random(1), Counter()
        for _ in range(200):
            got = mutate.child(rng, c, base, {}, None, True)
            if got:
                st, kinds = got
                seen["callee"] += st.callees != base.callees
                seen["function"] += st.text != FN
                assert not set(kinds) & sweep.PROBE_ONLY and len(kinds) == len(st.way)
        assert seen["callee"] > 10 and seen["function"] > 10
        ctx = dict(src=help_ + "\n" + FN, start=len(help_) + 1, end=len(help_) + 1 + len(FN), name="step", member=False, file="a.cpp", header=None, callees=list(base.callees))
        st = sweep.State(FN, (), (), (("help", help_.replace("a * 4", "a << 2")),))
        text = sweep.assemble(ctx, [(0, base), (1, st)])[0]["a.cpp"]
        assert "int help_sw0(int a) {\n    int b = a * 4;" in text and "int help_sw1(int a) {\n    int b = a << 2;" in text

    def test_walk_keeps_equal_code_and_finds_the_best(self):
        w = mutate.Walk(sweep.State("a"), (5, 9, "h0"))
        rows = [(sweep.State("b", (), ("order: b",)), (5, 9, "h0"), ["order"]), (sweep.State("c", (), ("value: c",)), (3, 4, "h1"), ["value"]),
                (sweep.State("d", (), ("order: d",)), (4, 4, "h2"), ["order"]), (sweep.State("e", (), ("order: e",)), None, ["order"])]
        better = w.add(rows)
        assert [s.text for _, s in better] == ["c", "d"]
        assert w.best[1].text == "c" and w.natural[1].text == "d" and {"a", "b"} <= {s.text for _, s in w.pool}
        assert w.stats["order"]["tried"] == 3 and w.stats["order"]["ok"] == 2
        w.restart()
        assert [s.text for _, s in w.pool] == ["a"] and w.best[1].text == "c"
        assert mutate.unpack(mutate.pack(*w.best))[1].way == w.best[1].way

    def test_reduction(self):
        asked = []

        def good(parts):
            asked.extend(parts)
            return [{3, 7} <= set(p) for p in parts]
        assert sorted(mutate.ddmin(list(range(12)), good)) == [3, 7] and len(asked) < 80
        b = FN.replace("n / 2", "n >> 1").replace("mFirst = 0", "mFirst = 1")
        hs = mutate.hunks(FN, b)
        assert sweep.apply_edits(FN, hs).replace(" ", "") == b.replace(" ", "") and len(hs) >= 2

    def test_short_callees_of_the_file(self):
        src = ("static inline int half(int a) {\n    return a / 2;\n}\nint twice(int a) {\n    return half(a) * 4;\n}\nint other(int a) {\n    return a;\n}\n"
               "int step(int a) {\n    return twice(a);\n}\n")
        at = src.index("int step")
        assert [n for n, _ in mutate.called_here(src, at, len(src), None)] == ["half", "twice"]

    def test_probe_only_edits_are_marked(self):
        assert mutate.is_natural(SimpleNamespace(way=("order: x", "type: y"))) and not mutate.is_natural(SimpleNamespace(way=("order: x", "local-out: y")))


if __name__ == "__main__":
    unittest.main()
