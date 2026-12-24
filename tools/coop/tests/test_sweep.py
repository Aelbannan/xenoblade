"""The generator, the clone file and the class lookup of sweep.py; no compiler needed."""
import contextlib
import io
import json
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from tools.coop import sweep
from tools.coop.lib import cmini

FN = """void CFoo::step(int n, CBar* bar) {
    if (bar == NULL) {
        return;
    }
    CBar& other = *bar;
    u16 id = bar->mId;
    int total = n * 4;
    for (int i = 0; i < n; i++) {
        if (i != 0) {
            total += bar->mCount;
        } else {
            total = id;
        }
    }
    mTotal = total;
    other.mCount = id > 3 ? 1 : 2;
}"""


def gen(text=FN, getters=None):
    return sweep.Gen(text, cmini.gather_typenames("struct CBar {}; class CFoo {};"), getters or {}, {}, "::" in text.split("(")[0])


def results(kind, getters=None):
    g = gen(getters=getters)
    st = sweep.State(FN)
    return [sweep.with_muts(st, [m]).text for m in g.generate() if m.kind == kind]


class SweepTest(unittest.TestCase):
    def test_every_kind_applies_and_parses(self):
        g = gen(getters={"mId": {("getId", False, "u16")}})
        muts = g.generate()
        assert not getattr(g, "failed", [])
        assert {"getter", "value", "type", "const", "twice", "ref", "cond", "loop", "nest", "operand", "local-in", "local-out", "order", "block", "truth"} <= {m.kind for m in muts}
        for m in muts:
            new = sweep.with_muts(sweep.State(FN), [m]).text
            assert new != FN and new.count("{") == new.count("}") and new.count("(") == new.count(")"), m.desc
            cmini.analyze_function(new.replace("_@(", "_0("), 0, len(new.replace("_@(", "_0(")))

    def test_known_rewrites(self):
        assert any("id = bar->getId()" in t for t in results("getter", {"mId": {("getId", False, "u16")}}))
        assert any("const CBar& other" in t for t in results("const"))
        assert any("CFoo::step(int n, const CBar* bar)" in t for t in results("const"))
        assert any("CBar* other = &(*bar)" in t and "other->mCount" in t for t in results("ref"))
        assert any("u32 id = " in t for t in results("type"))
        assert any("while (i < n)" in t for t in results("loop"))
        assert any("int total;\n    if (bar == NULL)" in t for t in results("order"))
        assert any("if (bar != NULL)" in t for t in results("nest"))

    def test_getter_can_set_the_type(self):
        assert any("int id = bar->getId()" in t for t in results("getter", {"mId": {("getId", False, "int")}}))
        found = sweep.GETTER.findall("static BdatHeader* getList() { return spList; } u32 getId() const { return mWord.mId; }")
        assert found == [("BdatHeader*", "getList", "", "spList"), ("u32 ", "getId", "", "mWord.mId")], found

    def test_template_calls_parse(self):
        src = "a.front().get<int>() + foo<u8>(1)"
        toks = cmini.tokenize(src, 0, len(src))
        assert cmini.parse_expr(toks, 0, len(toks), set(), {"a"}, templates=True).kind == "bin"

    def test_assignments_are_not_getters(self):
        for t in results("getter", {"mCount": {("getCount", False, "int")}, "mTotal": {("getTotal", False, "int")}}):
            assert "mTotal = total" in t and "other.mCount = " in t

    def test_block_helper_has_its_values(self):
        for m in gen().generate():
            if m.kind == "block":
                ret, name, params, body, cls = m.helpers[0]
                assert cls == "CFoo::" and name.endswith("_@")
                if ret == "int":
                    assert "return total;" in body and ("int total" in params or "int total" in body)

    def test_overlapping_edits_are_refused(self):
        a = sweep.Mut("x", "a", [(0, 5, "y")])
        assert sweep.with_muts(sweep.State(FN), [a, a]) is None

    def test_clone_file_and_lines(self):
        src = "#include \"CFoo.hpp\"\n" + FN + "\nint after;\n"
        head = "class CFoo {\n    int mTotal;\n};\n"
        c = dict(src=src, start=src.index("void"), end=src.index("\nint after"), name="step", member=True, file="a.cpp", header="a.hpp", header_text=head, callees=[],
                 class_at=sweep.class_body(head, "CFoo"))
        files, own = sweep.assemble(c, [(0, sweep.State(FN)), (7, sweep.State(FN))])
        lines = files["a.cpp"].split("\n")
        where = {i: [n for (f, n), k in own.items() if f == "a.cpp" and k == i] for i in (0, 7)}
        for i in (0, 7):
            assert lines[min(where[i]) - 1].startswith(f"void CFoo::step_sw{i}(int n") and lines[max(where[i]) - 1] == "}"
        h = files["a.hpp"].split("\n")
        for (f, n), i in own.items():
            if f == "a.hpp":
                assert h[n - 1] == f"void step_sw{i}(int n, CBar* bar);"
        assert "int mTotal;" in h[1] and h[-2] == "};"

    def test_class_and_overloads(self):
        assert sweep.class_of("step__Q22cf4CFooFi") == "CFoo"
        assert sweep.class_of("step__4CFooCFv") == "CFoo"
        assert sweep.class_of("plainName") is None
        src = "void CA::go() { }\nvoid CB::go(int a) { a++; }\nvoid CB::go() { }\n"
        assert [src[a:b][:14] for a, b in sweep.spans(src, "go__2CBFi")] == ["void CB::go(in", "void CB::go() "]

    def test_callee_with_one_caller_is_copied(self):
        src = "void CFoo::help(int a) {\n    mA = a;\n}\nvoid CFoo::often() { }\nvoid CFoo::step() {\n    help(1);\n    often();\n    often();\n    often();\n}\n"
        a, b = sweep.spans(src, "step__4CFooFv")[0]
        got = sweep.single_callees(src, a, b, "CFoo")
        assert [n for n, _ in got] == ["help"]
        head = "class CFoo {\n    static void help(int a);\n};\n"
        c = dict(src=src, start=a, end=b, name="step", member=True, file="a.cpp", header="a.hpp", header_text=head, callees=got, class_at=sweep.class_body(head, "CFoo"))
        files, own = sweep.assemble(c, [(3, sweep.State(src[a:b]))])
        assert "void CFoo::help_sw3(int a) {" in files["a.cpp"] and "    help_sw3(1);" in files["a.cpp"]
        assert "static void help_sw3(int a);\nvoid step_sw3();" in files["a.hpp"]

    def test_machine_failures_are_not_variants(self):
        error = "### mwcceppc.exe Compiler:\n#    12: x\n#   Error: ^\n"
        assert sweep.machine_failure(0, "") == ""
        assert sweep.machine_failure(1, error) == ""
        assert sweep.machine_failure(-24, "") == ""         # our own time limit
        assert sweep.machine_failure(-11, "") == ""
        assert sweep.machine_failure(1, "sh: fork: Resource temporarily unavailable")
        assert sweep.machine_failure(-15, "")
        assert sweep.machine_failure(127, "")

    def test_choice_of_functions(self):
        rows = [dict(unit="a", symbol="late", status="deferred"), dict(unit="a", symbol="near", status="best", base=8, best=4, finished=True),
                dict(unit="a", symbol="none", status="best", base=8, best=8, finished=True), dict(unit="a", symbol="time", status="best", base=8, best=8, finished=False)]
        ran = []

        class Search:
            def __init__(self, pool, unit, symbol, *_, **__):
                ran.append(symbol)

            def result(self):
                return dict(symbol=ran[-1], status="deferred")

        def run(*args):
            ran.clear()
            out.write_text("".join(json.dumps(r) + "\n" for r in rows))
            with contextlib.redirect_stdout(io.StringIO()):
                sweep.main(["run", "--out", str(out), *args])
            return list(ran)

        with tempfile.TemporaryDirectory() as tmp, mock.patch.multiple(
                sweep, Search=Search, own_group=lambda: None, key_of=lambda *a: "new", ProcessPoolExecutor=mock.MagicMock(),
                open_functions=lambda what: [(8, dict(name="main/a"), r["symbol"]) for r in rows]):
            out = Path(tmp) / "r.jsonl"
            assert run("--alone", "only") == ["late"]
            assert run("--again", "0.5") == ["near", "time"]
            assert run("--skip", "a (near|time)$") == ["late", "none"]


if __name__ == "__main__":
    unittest.main()
