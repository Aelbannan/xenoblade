"""regorder.py on small graphs; no compiler needed."""
import dataclasses
import unittest

from tools.coop import regorder as ro
from tools.coop import wii13_capture as cap


def graph(edges, names, first=40, order=None, cost=None):
    """A GPR round and its function: values 32.., named ones below `first` are locals."""
    near = {v: set() for v in names}
    for a, b in edges:
        near[a].add(b)
        if b in near:
            near[b].add(a)
    nodes = {v: dict(deg=len(n), flags=0, cost=(cost or {}).get(v, 1), n=sorted(n), name=names[v]) for v, n in near.items()}
    r = cap.Round(4, nodes, sorted(names, reverse=True) if order is None else order, {}, [0, *range(3, 13)], ok=1)
    r.color = cap.select_model(r)
    f = cap.Function("f__Fv", 0, [], [], [("stmt", 7, [0, 0, 0, 0, first]), ("end", 0, [0, 0, 0, 0, 99])], [r], [])
    return f, r


def goal(f, r, want):
    return ro.problem(f, 4, {(4, v): ro.Counter({g: 1}) for v, g in want.items()})


CALLS = [(v, m) for v in (33, 34, 35) for m in (0, *range(3, 13))]       # the values live across a call
MEET = [(33, 34), (33, 35), (34, 35)]


class RegorderTest(unittest.TestCase):
    def test_highest_number_first(self):
        f, r = graph(CALLS + MEET, {33: "c", 34: "b", 35: "a"})
        assert ro.simplify(r) == [35, 34, 33]
        assert ro.colours(r) == {35: 31, 34: 30, 33: 29}

    def test_a_crowded_value_goes_last_and_ties_take_the_highest(self):
        names = {v: "" for v in range(32, 32 + 30)}       # 30 values, all alive together: none has fewer than 29 neighbours
        edges = [(a, b) for a in names for b in names if a < b]
        _, r = graph(edges, names)
        assert ro.simplify(r)[-1] == 61
        _, r = graph(edges, names, cost={40: 0})
        assert ro.simplify(r)[-1] == 40

    def test_order_of_the_locals(self):
        f, r = graph(CALLS + MEET, {33: "c", 34: "b", 35: "a"})
        p = goal(f, r, {33: 31, 34: 30, 35: 29})       # c, b, a in retail
        left, key = ro.search(p)
        assert not left
        key = ro.shorten(p, key)
        assert sorted(p.locals, key=key.__getitem__, reverse=True) == [33, 34, 35]

    def test_one_value_out_of_place(self):
        f, r = graph(CALLS + MEET, {33: "b", 34: "a", 35: "@1"}, first=40)
        p = goal(f, r, {33: 31, 35: 30, 34: 29})
        assert p.locals == [33, 34]
        assert ro.search(p)[0]
        assert 33 in dict(ro.one_value(p))              # b is above the inlined call's value

    def test_impossible(self):
        f, r = graph(CALLS + MEET, {33: "c", 34: "b", 35: "a"})
        assert "share r31" in ro.ruled_out(goal(f, r, {35: 31, 34: 31, 33: 29}))[0]
        f, r = graph([(33, 34)], {33: "b", 34: "a"})
        why = ro.ruled_out(goal(f, r, {34: 5, 33: 0}))
        assert len(why) == 1 and "a is in r5 in retail although r3 is free" in why[0]

    def test_registers_from_the_object(self):
        """The object has the instructions in another order; two that look the same but differ in retail are not used."""
        i = lambda p, name, regs, numbers=(): cap.Insn(p, 0, name, 1, regs, numbers)
        before = [i("1", "lwz", [(4, 2, 34), (4, 1, 33)], (8,)), i("2", "li", [(4, 2, 35)], (1,)), i("3", "add", [(4, 2, 36), (4, 1, 34), (4, 1, 35)])]
        after = [i("1", "lwz", [(4, 2, 5), (4, 1, 3)], (8,)), i("2", "li", [(4, 2, 6)], (1,)), i("3", "add", [(4, 2, 5), (4, 1, 5), (4, 1, 6)])]
        f = cap.Function("f__Fv", 0, before, after, [], [cap.Round(4, {}, [], {}, [])], [])
        ours = [ro.Op("li %,1", ("r6",), (1,)), ro.Op("lwz %,8(%)", ("r5", "r3"), (8,)), ro.Op("add %,%,%", ("r5", "r5", "r6"), ()), ro.Op("blr ", (), ())]
        retail = [ro.Op("li %,1", ("r7",), (1,)), ro.Op("lwz %,8(%)", ("r4", "r3"), (8,)), ro.Op("add %,%,%", ("r5", "r4", "r7"), ()), ro.Op("blr ", (), ())]
        votes, placed, total = ro.retail_registers(f, ours, retail)
        assert placed == total == 6
        assert {v: dict(c) for (_, v), c in votes.items()} == {33: {3: 1}, 34: {4: 2}, 35: {7: 2}, 36: {5: 1}}
        twice = [i("1", "li", [(4, 2, 34)], (1,)), i("2", "li", [(4, 2, 35)], (1,))]
        f = cap.Function("f__Fv", 0, twice, [i("1", "li", [(4, 2, 5)], (1,)), i("2", "li", [(4, 2, 5)], (1,))], [], [], [])
        votes, placed, _ = ro.retail_registers(f, [ro.Op("li %,1", ("r5",), (1,))] * 2, [ro.Op("li %,1", (x,), (1,)) for x in ("r5", "r6")])
        assert placed == 0 and not votes

    def test_changed_after_colouring(self):
        """The value was coloured r0 but our object has it in r3 as retail does: no evidence about the graph."""
        i = lambda reg: cap.Insn("1", 0, "li", 1, [(4, 2, reg)], (1,))
        r = cap.Round(4, {34: dict(deg=0, flags=0, cost=1, n=[], name="")}, [34], {}, [0, 3], ok=1)
        r.color = {34: 0}
        f = cap.Function("f__Fv", 0, [i(34)], [i(3)], [], [r], [])
        op = [ro.Op("li %,1", ("r3",), (1,))]
        votes, placed, total = ro.retail_registers(f, op, op)
        assert not votes and (placed, total) == (0, 1)
        r.color = {34: 3}
        assert ro.retail_registers(f, op, [ro.Op("li %,1", ("r4",), (1,))])[0] == {(4, 34): {4: 1}}

    def test_instructions_side_by_side(self):
        op = lambda text, *regs: ro.Op(text, regs, ())
        ours = [op("a %", "r3"), op("b %", "r4"), op("c %", "r5"), op("d %", "r6"), op("e %", "r7"), op("f %", "r8"), op("g %", "r9")]
        other = [dataclasses.replace(o, regs=("r31",)) for o in ours]
        assert ro.alongside(ours, other) == (other, 0)                                  # registers only
        assert ro.alongside(ours, other[:3] + [op("x %", "r1")] + other[4:]) == (other[:3] + [None] + other[4:], 1)
        assert ro.alongside(ours, other[:3] + other[4:]) == (other[:3] + [None] + other[4:], 1)
        moved = other[:2] + [other[3], other[2]] + other[4:]
        assert ro.alongside(ours, moved)[0] == other
        there, here = op("bl +10"), op("bl +14")                                       # the target moves with an added instruction
        assert ro.alongside(ours + [there], [op("x %", "r1")] + other + [here]) == (other + [here], 0)

    def test_wide(self):
        f = cap.Function("f__Fv", 0, [], [], [], [], [])
        ours = [ro.Op(f"{x} %", ("r3",), ()) for x in "abcdefgh"]
        retail = [ours[1], ours[0], *ours[2:]]
        assert ro.analyse(f, ours, retail)["verdict"] == "schedule"
        assert ro.analyse(f, ours, retail, wide=True)["verdict"] == "none"
        assert ro.analyse(f, ours, retail[:4], wide=True)["verdict"] == "schedule"      # half of it has no partner


if __name__ == "__main__":
    unittest.main()
