#!/usr/bin/env python3
"""Declaration order from retail's registers, for functions that differ from retail in registers only (Wii/1.3).

    .venv/bin/python3 tools/coop/regorder.py kyoshin/cf/CfCam -s slerp__Q2...     one function (-s repeatable; without it all open ones)
    .venv/bin/python3 tools/coop/regorder.py --check kyoshin/cf/CfCam ...          replay the units' matched functions

The compiler colours values one after the other, and the order follows from their numbers (docs/wii13_capture.md). A named
local's number follows from where it is declared. This tool takes the interference graph from tools/coop/wii13_capture.py,
reads from retail's object which register every value has there, and looks for an order of the named locals that gives
exactly those registers. Verdicts:

  order       an order of the locals gives every register of retail: the declarations to move are printed
  value       no order of the locals does, but moving one other value in the numbering does: that value is not what the
              source says (read through an inline function, assigned twice, declared elsewhere)
  impossible  a value has a register in retail that the graph rules out, whatever the numbers: other statements
  none        nothing found; no proof either way
  schedule    the instructions differ in more than their registers. --wide compares those that have a partner in retail, as
              long as at most 15% have none; its answers are hints, because the graph is not retail's

It says what to try, never that it is right: write the order as source, then check with hexdiff. The simulation assumes
that moving a declaration changes the numbers only; an initialised declaration cannot be moved without moving its code.
"""
from __future__ import annotations

import argparse
import dataclasses
import difflib
import json
import random
import re
import subprocess
import sys
import tempfile
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop import probe, variants, wii13_capture as cap  # noqa: E402

REPO = probe.REPO
LIMIT = {4: 29, 3: 32}         # registers of the class: a value with fewer neighbours is never in the way
CLASSES = {4: "r", 3: "f"}


# --- the compiler's order and registers from the numbers ----------------------------------------------------------

def simplify(r: cap.Round, key=lambda v: v) -> list[int]:
    """The order in which select colours the values, computed from the graph. `key` gives each value's number.

    Values are taken out of the graph in ascending order, pass after pass, as long as they have fewer neighbours left
    than there are registers. When a pass finds none, the value with the lowest cost per remaining neighbour goes, the
    highest numbered among equals. Select colours them in the opposite order."""
    left = sorted(r.order, key=key)
    deg = {v: r.nodes[v]["deg"] for v in left}
    out: list[int] = []

    def take(v: int) -> None:
        out.append(v)
        for m in r.nodes[v]["n"]:
            if m in deg:
                deg[m] -= 1

    while left:
        kept = []
        for v in left:
            if deg[v] < LIMIT[r.cls]:
                take(v)
            else:
                kept.append(v)
        if len(kept) == len(left):
            v = min(reversed(kept), key=lambda v: r.nodes[v]["cost"] / deg[v])
            kept.remove(v)
            take(v)
        left = kept
    return out[::-1]


def colours(r: cap.Round, key=lambda v: v) -> dict[int, int]:
    return cap.select_model(dataclasses.replace(r, order=simplify(r, key)))


# --- which register each value has in retail -----------------------------------------------------------------------

BRANCH = re.compile(r"b(?!rinc)")
SAME = {"subi": "addi", "la": "addi", "clrlwi": "rlwinm", "clrrwi": "rlwinm", "slwi": "rlwinm", "srwi": "rlwinm", "rotlwi": "rlwinm",
        "rotrwi": "rlwinm", "extlwi": "rlwinm", "extrwi": "rlwinm", "clrlslwi": "rlwinm", "sub": "subf", "inslwi": "rlwimi", "insrwi": "rlwimi"}


@dataclasses.dataclass(frozen=True)
class Op:
    """One instruction of an object: text with the registers masked (relocated numbers too), registers, plain numbers."""
    text: str
    regs: tuple[str, ...]
    numbers: tuple[int, ...] = dataclasses.field(compare=False)

    @property
    def name(self) -> str:
        n = self.text.split()[0].rstrip(".")
        return SAME.get(n, n)


def instructions(obj: Path) -> dict[str, list[Op]]:
    p = subprocess.run([str(REPO / "build/binutils/powerpc-eabi-objdump"), "-Mbroadway", "-dr", "--no-show-raw-insn", str(obj)],
                       capture_output=True, text=True, check=True)
    out: dict[str, list] = {}
    cur: list = []
    start = 0
    for line in p.stdout.splitlines():
        if m := re.match(r"^([0-9a-f]+) <(.*)>:$", line):
            cur, start = out.setdefault(m[2], []), int(m[1], 16)
        elif "R_PPC" in line and cur:
            cur[-1] = Op(re.sub(r"(?<![\w%])[-+]?(?:0x)?[0-9a-f]+(?!\w)", "@", cur[-1].text), cur[-1].regs, ())
        elif m := re.match(r"^\s+[0-9a-f]+:\s+(\S+)\s*(.*)$", line):
            ops = re.sub(r"\s*<.*?>", "", m[2])
            if BRANCH.match(m[1]) and (t := re.search(r"\b([0-9a-f]+)$", ops)):
                ops = ops[:t.start()] + f"+{int(t[1], 16) - start:x}"
            bare = re.sub(r"\b[rf]\d+\b", "%", ops)
            numbers = tuple(int(x, 0) for x in re.findall(r"(?<![\w%])-?(?:0x[0-9a-f]+|\d+)(?!\w)", bare))
            cur.append(Op(m[1] + " " + bare, tuple(re.findall(r"\b[rf]\d+\b", ops)), numbers))
    return out


def chunks(items, is_branch):
    """The instructions between two branches or calls: the last scheduling does not move anything past them."""
    out = [[]]
    for x in items:
        out[-1].append(x)
        if is_branch(x):
            out.append([])
    return out


CALLS = ("bl", "bctrl", "bclrl", "blrl")


def paired(a: list[list[cap.Insn]], b: list[list]) -> list[tuple[list, list]]:
    """The stretches of the captured code with those of the object, which also has the calls that save registers."""
    def kind(name: str) -> str:
        return "call" if name in CALLS else "always" if name in ("b", "blr", "bctr") else "if"

    ka = [(kind(c[-1].name) if c else "", len(c), frozenset(i.name in cap._BASED for i in c)) for c in a]
    kb = [(kind(c[-1][0].name) if c else "", len(c), frozenset(x[0].name in cap._BASED for x in c)) for c in b]
    def alike(p, q) -> int:
        mine = Counter(tuple(f"{CLASSES[c]}{v}" for c, _, v in i.regs if c in CLASSES) for i in p if i.name not in CALLS)
        return sum((mine & Counter(x[0].regs for x in q if x[0].regs)).values())

    out = []
    ends = [(m.a, m.b, m.size) for m in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_matching_blocks()]
    i = j = 0
    for x, y, n in ends:
        if x - i == y - j:
            out += zip(a[i:x], b[j:y])
        elif x > i and y > j:       # one side has more stretches: slide the shorter one to where most registers agree
            ga, gb = a[i:x], b[j:y]
            m = min(len(ga), len(gb))
            fit = [(sum(alike(p, q) for p, q in zip(ga[k:], gb[l:])), k, l) for k in range(len(ga) - m + 1) for l in range(len(gb) - m + 1)]
            _, k, l = max(fit, key=lambda t: t[0])
            out += zip(ga[k:k + m], gb[l:l + m])
        out += zip(a[x:x + n], b[y:y + n])
        i, j = x + n, y + n
    return out


FIXED = ("r1", "r2", "r13")


def drop(regs) -> tuple[str, ...]:
    return tuple(x for x in regs if x not in FIXED)


def alongside(ours: list[Op], retail: list[Op]) -> tuple[list[Op | None], int]:
    """For each of our instructions the one of retail that does the same, or None, and how many have none.

    When only registers differ this is retail as it stands. Otherwise equal stretches are lined up; what is left between
    two of them is used when it occurs once on both sides (moved instructions). Branch targets do not count."""
    if len(ours) == len(retail) and all(a.text == b.text for a, b in zip(ours, retail)):
        return list(retail), 0
    mine, theirs = ([re.sub(r"\+[0-9a-f]+$", "", o.text) if BRANCH.match(o.text) else o.text for o in x] for x in (ours, retail))
    out: list[Op | None] = [None] * len(ours)
    i = j = 0
    for m in difflib.SequenceMatcher(None, mine, theirs, autojunk=False).get_matching_blocks():
        if m.size and m.size < STRETCH and (m.a, m.b) != (i, j):
            continue
        a, b = Counter(mine[i:m.a]), Counter(theirs[j:m.b])
        for k in range(i, m.a):
            if a[mine[k]] == 1 == b[mine[k]]:
                out[k] = retail[theirs.index(mine[k], j)]
        out[m.a:m.a + m.size] = retail[m.b:m.b + m.size]
        i, j = m.a + m.size, m.b + m.size
    return out, sum(o is None for o in out)


WIDE = 0.15         # more instructions without a partner than this: not the same function
STRETCH = 3         # shorter equal stretches between differences prove nothing


def retail_registers(f: cap.Function, ours: list[Op], retail: list[Op | None]) -> tuple[dict[tuple[int, int], Counter], int, int]:
    """{(class, value): votes for its register in retail}, operands placed, operands in all. `retail` runs along `ours`.

    The captured code after colouring still has the values' identity; the object has the final order. Inside a stretch
    without branches the instructions are paired by name, registers and numbers. Several that look the same are only used
    when they have the same registers in retail too, so that their order does not matter."""
    last = {r.cls: r for r in f.rounds}
    before = {i.p: i for i in f.before}
    votes: dict[tuple[int, int], Counter] = defaultdict(Counter)
    placed = total = 0
    for ca, cb in paired(chunks(f.after, lambda i: i.name[0] == "b"), chunks(list(zip(ours, retail)), lambda x: BRANCH.match(x[0].text))):
        mine = []
        for i in ca:
            named = [(k, c, v) for k, (c, _, v) in enumerate(i.regs) if c in CLASSES and f"{CLASSES[c]}{v}" not in FIXED]
            if named and i.name not in CALLS:
                if i.name in cap._BASED and named[-1][2] == 0 and named[-1][0] == 1:    # rD,d(0): no register in the object
                    named.pop()
                mine.append((i, named))
                total += len(named)
        theirs = [(x, y) for x, y in cb if y and drop(x.regs) and not BRANCH.match(x.text)]
        for key in (lambda n, r, k: (n, r, k), lambda n, r, k: (n, r), lambda n, r, k: r):
            ga, gb = defaultdict(list), defaultdict(list)
            for i, named in mine:
                ga[key(SAME.get(i.name.rstrip("."), i.name.rstrip(".")), tuple(f"{CLASSES[c]}{v}" for _, c, v in named), i.numbers)].append((i, named))
            for x, y in theirs:
                gb[key(x.name, drop(x.regs), x.numbers)].append((x, y))
            for k, la in ga.items():
                lb = gb.get(k, [])
                if not lb or len({tuple(y.regs) for _, y in lb}) > 1 and len({id(i) for i, _ in la}) + len(lb) > 2:
                    continue
                for (i, named), (x, y) in zip(la, lb):
                    mine.remove((i, named))
                    theirs.remove((x, y))
                    old = before.get(i.p)
                    if old is None or len(old.regs) != len(i.regs) or old.op != i.op or len(x.regs) != len(y.regs):
                        continue
                    for (at, c, own), t in zip(named, [t for r, t in zip(x.regs, y.regs) if r not in FIXED]):
                        v, r, seen = old.regs[at][2], last.get(c), set()
                        while r and v in r.coalesced and v not in seen:
                            seen.add(v)
                            v = r.coalesced[v]
                        if r and r.color.get(v, own) != own:       # changed after colouring in ours: says nothing about the graph
                            continue
                        placed += 1
                        if v >= 32 and t[0] == CLASSES[c]:
                            votes[c, v][int(t[1:])] += 1
    return votes, placed, total


# --- search --------------------------------------------------------------------------------------------------------

@dataclasses.dataclass
class Problem:
    f: cap.Function
    r: cap.Round
    goal: dict[int, int]               # value -> register in retail
    split: dict[int, Counter]          # values with several registers in retail
    locals: list[int]                  # named locals, by number

    def name(self, v: int) -> str:
        n = self.r.nodes[v]["name"]
        if n and not n.startswith("@"):
            return n
        line = next((i.line for i in self.f.before for c, e, x in i.regs if c == self.r.cls and e & 2 and x == v), 0)
        return f"{n or 'temporary'}#{v} (line {line})"

    def wrong(self, col: dict[int, int]) -> list[int]:
        return [v for v, g in self.goal.items() if col.get(v) != g]


def problem(f: cap.Function, cls: int, votes) -> Problem | None:
    rounds = [r for r in f.rounds if r.cls == cls and r.order]
    if not rounds:
        return None
    r = rounds[-1]
    here = {v: c for (k, v), c in votes.items() if k == cls and v in r.nodes and v in set(r.order)}
    first = min((c[cls] for name, _, c in f.passes if name == "stmt"), default=0)
    own = sorted(v for v in r.order if v < first and (n := r.nodes[v]["name"]) and not n.startswith("@"))
    params = parameters(f, cls)
    return Problem(f, r, {v: c.most_common(1)[0][0] for v, c in here.items() if len(c) == 1},
                   {v: c for v, c in here.items() if len(c) > 1}, [v for v in own if v not in params])


def parameters(f: cap.Function, cls: int) -> set[int]:
    """Values copied from an incoming register at the head of the function."""
    out = set()
    done: set[int] = set()
    for i in f.before:
        if i.name.startswith("b"):
            break
        if i.name in ("mr", "fmr") and len(i.regs) >= 2 and i.regs[0][0] == cls and 1 <= i.regs[1][2] < 14 and i.regs[1][2] not in done:
            out.add(i.regs[0][2])
        done |= {v for c, e, v in i.regs if c == cls and e & 2 and v < 32}
    return out


def ruled_out(p: Problem) -> list[str]:
    """Values whose register in retail no numbering of this graph can give."""
    out = []
    for v, g in p.goal.items():
        near = [m for m in p.r.nodes[v]["n"]]
        known = {m: m if m < 32 else p.goal.get(m) for m in near}
        same = [m for m, c in known.items() if c == g]
        if same:
            other = f"{CLASSES[p.r.cls]}{same[0]}" if same[0] < 32 else p.name(same[0])
            if v < same[0] or same[0] < 32:
                out.append(f"{p.name(v)} and {other} are alive together here but share {CLASSES[p.r.cls]}{g} in retail")
            continue
        if any(m >= 32 and m in p.r.nodes and c is None for m, c in known.items()):
            continue       # a neighbour whose register is not known could be the one
        free = [q for q in sorted(p.r.volatile) if q < g and q not in known.values()]
        if free:
            out.append(f"{p.name(v)} is in {CLASSES[p.r.cls]}{g} in retail although {CLASSES[p.r.cls]}{free[0]} is free: "
                       "something else holds it there")
    return out


def moves(p: Problem, key: dict[int, float]) -> list[tuple[int, list[int]]]:
    """[(local, locals declared before it that must come after it)], for the printed answer."""
    old = p.locals
    return [(v, [w for w in old if w > v and key[w] < key[v]]) for v in old if any(w > v and key[w] < key[v] for w in old)]


def search(p: Problem, base: dict[int, float] | None = None, tries: int = 1500, seeds: int = 4) -> tuple[list[int], dict[int, float]]:
    """The best numbering that only exchanges the numbers of the named locals: (values still wrong, numbers)."""
    base = dict(base or {v: float(v) for v in p.r.order})
    slots = sorted(base[v] for v in p.locals)

    def measure(order: list[int]):
        key = {**base, **dict(zip(order, slots))}
        return p.wrong(colours(p.r, key.__getitem__)), key

    start = sorted(p.locals, key=base.__getitem__)
    best = measure(start)
    if len(start) < 2:
        return best
    for seed in range(seeds):
        rnd = random.Random(seed)
        order = start[:]
        if seed:
            rnd.shuffle(order)
        cur = measure(order)
        for n in range(tries):
            if not best[0] or not cur[0]:
                break
            i, j = rnd.sample(range(len(order)), 2)
            new = order[:]
            new.insert(j, new.pop(i))
            got = measure(new)
            if len(got[0]) < len(cur[0]) or len(got[0]) == len(cur[0]) or rnd.random() < 0.02 * (1 - n / tries):
                order, cur = new, got
            if len(cur[0]) < len(best[0]):
                best = cur
        if len(cur[0]) < len(best[0]):
            best = cur
        if not best[0]:
            break
    return best


def shorten(p: Problem, key: dict[int, float]) -> dict[int, float]:
    """The same registers with as few locals as possible out of their present order."""
    slots = sorted(key[v] for v in p.locals)
    order = sorted(p.locals, key=key.__getitem__)
    count = lambda o: sum(a > b for i, a in enumerate(o) for b in o[i + 1:])
    better = True
    while better:
        better = False
        for v in list(order):
            rest = [w for w in order if w != v]
            for k in sorted(range(len(order)), key=lambda k: count(rest[:k] + [v] + rest[k:])):
                new = rest[:k] + [v] + rest[k:]
                if count(new) >= count(order):
                    break
                if not p.wrong(colours(p.r, {**key, **dict(zip(new, slots))}.__getitem__)):
                    order, better = new, True
                    break
    return {**key, **dict(zip(order, slots))}


def place(p: Problem, k: float) -> str:
    """Where in the numbering a number lies, in terms of the source."""
    made = p.f.created_by(p.r.cls, int(k))
    if made.startswith("statement"):
        return f"a temporary, about {made[10:]}"
    if not made.startswith("before"):
        return f"a temporary of {made}"
    if p.locals and k < min(p.locals):
        return "a parameter"
    if p.locals and k < max(p.locals):
        near = min((v for v in p.locals if v > k), default=None)
        return f"a local declared just after {p.name(near)}" if near else "a local"
    return "a value the front end made (result or local of an inlined call, second value of a variable)"


def one_value(p: Problem, budget: int = 6000) -> list[tuple[int, str]]:
    """Values that give all of retail's registers when only their place in the numbering changes."""
    base = {v: float(v) for v in p.r.order}
    wrong = p.wrong(colours(p.r))
    near = set(wrong) | {m for v in wrong for m in p.r.nodes[v]["n"] if m in base}
    found = []
    for v in sorted(near, key=lambda v: (v not in wrong, v)):
        places = sorted({w for w in p.r.nodes[v]["n"] if w in base} | {max(base), min(base)})
        hits = []
        for w in places:
            for at in (w + 0.5, w - 0.5):
                budget -= 1
                if budget < 0:
                    return found
                if not p.wrong(colours(p.r, {**base, v: at}.__getitem__)):
                    hits.append(at)
        if hits:
            ends = [max((h for h in hits if h < v), default=None), min((h for h in hits if h > v), default=None)]
            found.append((v, f"now {v}; right when it is " + " or ".join(f"{place(p, h)} ({h:g})" for h in ends if h is not None)))
    return found


def several_values(p: Problem, tries: int = 6000, seeds: int = 3) -> dict[int, float] | None:
    """A numbering with all of retail's registers in which few values have moved (value -> new place), or None.

    None is no proof, but when the search over every value fails, the graph itself is probably different."""
    base = {v: float(v) for v in p.r.order}
    movable = sorted(p.goal)
    for seed in range(seeds):
        rnd = random.Random(seed)
        key = dict(base)
        col = colours(p.r, key.__getitem__)
        wrong = p.wrong(col)
        for n in range(tries):
            if not wrong:
                break
            v = rnd.choice(wrong) if rnd.random() < 0.7 else rnd.choice(movable)
            near = [m for m in p.r.nodes[v]["n"] if m in key]
            if not near:
                continue
            new = {**key, v: key[rnd.choice(near)] + rnd.choice((0.5, -0.5)) + rnd.random() * 0.01}
            col = colours(p.r, new.__getitem__)
            w = p.wrong(col)
            if len(w) <= len(wrong) or rnd.random() < 0.01:
                key, wrong = new, w
        if wrong:
            continue
        back = True        # put back whatever does not have to move
        while back:
            back = False
            for v in sorted((v for v in key if key[v] != base[v]), key=lambda v: v not in p.locals):
                new = {**key, v: base[v]}
                if not p.wrong(colours(p.r, new.__getitem__)):
                    key, back = new, True
        return {v: k for v, k in key.items() if k != base[v]}
    return None


# --- one function --------------------------------------------------------------------------------------------------

def analyse(f: cap.Function, ours: list[Op], retail: list[Op], tries: int = 1500, wide: bool = False) -> dict:
    res: dict = dict(function=f.link, size=len(retail))
    res["rows"] = abs(len(ours) - len(retail)) or sum(a != b for a, b in zip(ours, retail))
    along, unlike = alongside(ours, retail)
    loose = len(ours) != len(retail) or any(a.text != b.text for a, b in zip(ours, retail))
    if loose:
        res["unlike"] = unlike
        if not wide or unlike > len(ours) * WIDE:
            return dict(res, verdict="schedule")
    votes, placed, total = retail_registers(f, ours, along)
    if loose:       # two registers for one value can come from a wrong partner here: the clear majority, or nothing
        votes = {k: Counter(dict(m[:1])) for k, c in votes.items() if (m := c.most_common(2)) and (len(m) == 1 or m[0][1] > 2 * m[1][1])}
    res["placed"] = round(placed / max(1, total), 3)
    answers = []
    for cls in CLASSES:
        p = problem(f, cls, votes)
        if p is None:
            continue
        if simplify(p.r) != p.r.order or colours(p.r) != {v: p.r.color[v] for v in p.r.order}:
            return dict(res, verdict="none", why=["the simulation does not reproduce the compiler's own result"])
        wrong = p.wrong(colours(p.r))
        if not wrong and not p.split:
            continue
        a = dict(cls=CLASSES[cls], wrong=[f"{p.name(v)} {CLASSES[cls]}{p.r.color[v]} -> {CLASSES[cls]}{p.goal[v]}" for v in wrong])
        spilled = len([r for r in f.rounds if r.cls == cls and not r.ok]) > 0
        why = [f"{p.name(v)} has {len(c)} registers in retail ({', '.join(CLASSES[cls] + str(x) for x in c)}): more than one value there"
               for v, c in p.split.items()] + ruled_out(p)
        if why:
            answers.append(dict(a, verdict="impossible", why=why))
            continue
        left, key = search(p, tries=tries)
        if not left:
            key = shorten(p, key)
            declared = sorted(p.locals, key=key.__getitem__, reverse=True)
            answers.append(dict(a, verdict="order", order=[p.name(v) for v in declared],
                                why=[f"{p.name(v)} declared before {', '.join(p.name(w) for w in m)}" for v, m in moves(p, key)]
                                + (["the function spills: the graph can change with the order"] if spilled else [])))
            continue
        single = one_value(p)
        if single:
            answers.append(dict(a, verdict="value", why=[f"{p.name(v)}: {t}" for v, t in single[:8]]))
            continue
        many = several_values(p)
        if many:
            rank = sorted(p.r.order)
            answers.append(dict(a, verdict="value", why=[f"{len(many)} values have to move together"] + [
                f"{p.name(v)}: {place(p, k)} (now {v}, then {k:.0f} of {rank[0]}..{rank[-1]})" for v, k in sorted(many.items(), key=lambda x: -x[1])]))
        else:
            answers.append(dict(a, verdict="none", why=[f"best order of the locals leaves {len(left)}: " + ", ".join(p.name(v) for v in left[:8]),
                                                        "no numbering of all values was found either: probably other statements"]))
    if loose:
        res["why"] = [f"{unlike} of {len(ours)} instructions have no partner in retail: the graph is not retail's, so this is a hint only"
                      if unlike else f"retail has {len(retail) - len(ours)} more instruction(s): a hint only" if len(retail) > len(ours)
                      else "the same instructions in another order: a hint only"]
    if not answers:
        return dict(res, verdict="none", why=res.get("why", []) + ["every placed value has retail's register: "
                    + ("look at the instructions, not at the registers" if loose else "the rest changed after colouring")])
    rank = ("impossible", "none", "value", "order")
    return dict(res, verdict=min((a["verdict"] for a in answers), key=rank.index), answers=answers)


def load(unit: str, root: Path = REPO, trace: Path | None = None):
    """(captured functions, our instructions, retail's instructions)"""
    u = probe._resolve_unit(unit)
    with tempfile.TemporaryDirectory(prefix="regorder_", dir="/tmp") as td:
        t = trace or cap.capture(unit, Path(td) / "t", cwd=root)
        return ({f.link: f for f in cap.read_functions(t)}, instructions(t.with_suffix(".o")), instructions(REPO / u["target_path"]))


def check(units: list[str]) -> int:
    """Replay the matched functions: order and registers from the graph alone, compared with the object, i.e. with retail."""
    n: Counter = Counter()
    for unit in units:
        fns, ours, retail = load(unit)
        for name, f in fns.items():
            if name not in retail or ours.get(name) != retail[name] or not f.rounds:
                continue
            bad = False
            votes, placed, total = retail_registers(f, ours[name], retail[name])
            for cls in CLASSES:
                p = problem(f, cls, votes)
                if p is None:
                    continue
                n["classes"] += 1
                col = colours(p.r)
                bad |= simplify(p.r) != p.r.order or bool(p.wrong(col)) or bool(p.split) or bool(ruled_out(p))
                n["values"] += len(p.goal)
            n["functions"] += 1
            n["operands"] += total
            n["placed"] += placed
            if bad:
                n["wrong"] += 1
                print(f"  {unit} {name}: differs {[(p.name(v)) for v in p.wrong(col)][:4]} {ruled_out(p)[:2]} {len(p.split)}")
    print(dict(n))
    return 1 if n["wrong"] else 0


def show(res: dict, unit: str = "") -> str:
    out = [f"{res['verdict']:<10} {unit} {res['function']} ({res['rows']} rows)"]
    out += ["    " + w for w in res.get("why", [])]
    for a in res.get("answers", []):
        out.append(f"    {a['cls']}: {a['verdict']}; differs: {', '.join(a['wrong'][:10])}")
        out += ["        " + w for w in a["why"][:10]]
        if "order" in a:
            out.append("        declare in this order: " + ", ".join(a["order"]))
    return "\n".join(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit", nargs="+")
    ap.add_argument("-s", "--symbol", action="append", help="function (default: every open function of the unit)")
    ap.add_argument("--wide", action="store_true", help="also functions whose instructions differ in places (hints only)")
    ap.add_argument("--check", action="store_true", help="replay the units' matched functions instead")
    ap.add_argument("--trace", type=Path, help="saved capture of the unit (PREFIX.trace of wii13_capture.py -o)")
    ap.add_argument("--root", type=Path, default=REPO, help="tree to compile (see wii13_capture.py)")
    ap.add_argument("--tries", type=int, default=1500, help="orders per start of the search")
    ap.add_argument("--json", type=Path, help="append the results to this file, one per line")
    a = ap.parse_args()
    if a.check:
        return check(a.unit)
    for unit in a.unit:
        fns, ours, retail = load(unit, a.root, a.trace)
        for name in a.symbol or [n for n in retail if n in fns and ours.get(n) != retail[n]]:
            if name not in fns or name not in retail:
                print(f"{unit} {name}: not in the capture or in retail")
                continue
            res = analyse(fns[name], ours[name], retail[name], a.tries, a.wide)
            print(show(res, unit), flush=True)
            if a.json:
                with a.json.open("a") as fh:
                    fh.write(json.dumps(dict(res, unit=unit)) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
