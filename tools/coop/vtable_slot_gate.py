#!/usr/bin/env python3
"""Vtable and pointer-table slot gate (``run.py vtable-slot-gate``).

A pointer in ``.data`` is a relocation, so its bytes in the object are zero on
both sides.  hexdiff and ``data diff`` can therefore pass a vtable whose slots
are in another order than retail's, and the linked game would call the wrong
virtual function.  CCol6System was marked Matching like that: two classes
declared ``OnFileEvent`` before ``cbRenderBefore``.

For every unit this walks the ``R_PPC_ADDR32`` relocations of the data objects
(vtables, RTTI records, name lists, command tables) and compares each slot's
target with retail's:

* objects are paired by name, except compiler-made ones (``@123``), whose
  numbers mean nothing; those and unnamed ones (``lbl_...``) are paired through
  the instruction that loads them, at the same offset of the same function,
  through the slots that point at them, and last by their place in the section,
  measured in the object as the linker leaves it (``lib/weak_dedup.py``)
* a slot matches when both targets have the same name and offset, when both are
  data of this unit with the same contents (strings, base lists), compared
  recursively, or when both are at the same place in ``.bss``
* where one side has a plain word, the word has to be the address of the other
  side's target: the splitter takes some table bytes for pointers

A finished unit (objdiff ``metadata.complete``) must have no difference and no
retail table without a partner; there is no baseline.  Other units are only reported.  Objects that only ours has are
ignored (weak copies the linker drops), and switch tables belong to
``jump-table-gate``.

The gate reads existing objects, so build first under the lock.
"""
from __future__ import annotations

import json
import os
import re
import sys
from bisect import bisect_right
from concurrent.futures import ProcessPoolExecutor
from functools import lru_cache
from pathlib import Path
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop.lib.objread import Elf, Reloc, Symbol, read_elf  # noqa: E402
from tools.coop.lib.reloc_canon import parse_symbols  # noqa: E402
from tools.coop.lib.weak_dedup import linked_view  # noqa: E402

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()

STT_OBJECT, STT_FUNC = 1, 2
R_PPC_ADDR32 = 1
COMPILER_MADE = re.compile(r"@\d+")
DATA_SECTIONS = (".data", ".rodata", ".sdata", ".sdata2")


class Place(NamedTuple):
    """What a relocation points at: a symbol, and the offset from its start."""

    symbol: Symbol
    offset: int


class Obj:
    """Name and address lookups over one parsed object."""

    def __init__(self, elf: Elf):
        self.elf = elf
        self.by_section: dict[int, list[Symbol]] = {}
        self.functions: dict[str, Symbol] = {}
        self.tables: dict[str, Symbol] = {}
        for s in elf.symbols:
            if not s.name or s.type not in (STT_OBJECT, STT_FUNC) or not 0 < s.section < len(elf.sections):
                continue
            self.by_section.setdefault(s.section, []).append(s)
            if s.type == STT_FUNC:
                self.functions[s.name] = s
            elif elf.sections[s.section] in DATA_SECTIONS:
                self.tables[s.name] = s
        for symbols in self.by_section.values():
            symbols.sort(key=lambda s: s.value)

    def place(self, r: Reloc) -> Place:
        """The named symbol a relocation lands in (it may be written against the section)."""
        s = r.symbol
        if s.type in (STT_OBJECT, STT_FUNC) or s.section not in self.by_section:
            return Place(s, r.addend)
        address = s.value + r.addend
        symbols = self.by_section[s.section]
        i = bisect_right([x.value for x in symbols], address) - 1
        if i < 0:
            return Place(s, r.addend)
        return Place(symbols[i], address - symbols[i].value)

    def section(self, s: Symbol) -> str:
        return self.elf.sections[s.section] if 0 < s.section < len(self.elf.sections) else ""

    def is_data(self, s: Symbol) -> bool:
        return self.section(s) in DATA_SECTIONS

    def word(self, s: Symbol, offset: int) -> int:
        return int.from_bytes(self.contents(Place(s, offset))[:4], "big")

    def slots(self, s: Symbol) -> dict[int, Place]:
        """Offset in *s* -> target, for its pointer slots."""
        return {r.offset - s.value: self.place(r) for r in self.elf.relocs.get(s.section, ())
                if s.value <= r.offset < s.value + s.size and r.type == R_PPC_ADDR32}

    def contents(self, p: Place) -> bytes:
        s = p.symbol
        return self.elf.bodies[s.section][s.value + p.offset:s.value + s.size]


def is_switch_table(obj: Obj, slots: dict[int, Place]) -> bool:
    """Case labels point inside a function; those tables have their own gate."""
    return any(p.symbol.type == STT_FUNC and p.offset for p in slots.values())


def same_target(retail: Obj, ours: Obj, a: Place, b: Place, seen: frozenset = frozenset()) -> bool:
    if a.symbol.name == b.symbol.name and a.offset == b.offset:
        return True
    if retail.section(a.symbol) == ours.section(b.symbol) == ".bss":
        return a.symbol.value + a.offset == b.symbol.value + b.offset
    if not (retail.is_data(a.symbol) and ours.is_data(b.symbol)):
        return False
    key = (a.symbol, a.offset, b.symbol, b.offset)
    if key in seen:
        return True
    x, y = retail.contents(a), ours.contents(b)
    n = min(len(x), len(y))
    # One side's symbol may run on into padding or the next object (the splitter
    # guesses the size of an unnamed one), so compare what both cover.
    if not n or x[:n] != y[:n]:
        return False
    p = {k - a.offset: v for k, v in retail.slots(a.symbol).items() if a.offset <= k < a.offset + n}
    q = {k - b.offset: v for k, v in ours.slots(b.symbol).items() if b.offset <= k < b.offset + n}
    return p.keys() == q.keys() and all(same_target(retail, ours, p[k], q[k], seen | {key}) for k in p)


@lru_cache(maxsize=1)
def retail_addresses() -> dict[str, tuple[str, int]]:
    return parse_symbols(ROOT / "config/us/symbols.txt")


def is_address_of(word: int, p: Place, addresses: dict) -> bool:
    known = addresses.get(p.symbol.name)
    return known is not None and word == known[1] + p.offset


def pair_tables(retail: Obj, ours: Obj) -> dict[str, str]:
    """Retail data object -> ours: by name, then by the code that loads both."""
    pairs = {n: n for n in retail.tables if n in ours.tables and not COMPILER_MADE.fullmatch(n)}
    for name, f in retail.functions.items():
        g = ours.functions.get(name)
        if g is None or g.size != f.size:
            continue
        def loads(o: Obj, s: Symbol) -> dict[tuple[int, int], Place]:
            return {(r.offset - s.value, r.type): o.place(r) for r in o.elf.relocs.get(s.section, ())
                    if s.value <= r.offset < s.value + s.size}
        b = loads(ours, g)
        for key, p in loads(retail, f).items():
            q = b.get(key)
            if (q and p.offset == q.offset == 0 and p.symbol.name in retail.tables
                    and q.symbol.name in ours.tables):
                pairs.setdefault(p.symbol.name, q.symbol.name)
    return pairs


class Slot(NamedTuple):
    table: str
    offset: int
    retail: str
    ours: str


def show(p: Place | None) -> str:
    if p is None:
        return "(no pointer)"
    return p.symbol.name + (f"+{p.offset:#x}" if p.offset else "")


def pair_by_place(retail: Obj, linked: Obj, names: list[str]) -> dict[str, str]:
    """Pairs for *names*: our object at the same offset of the same section after the link."""
    at = {(linked.section(s), s.value): n for n, s in linked.tables.items()}
    pairs = {}
    for name in names:
        s = retail.tables[name]
        if partner := at.get((retail.section(s), s.value)):
            pairs[name] = partner
    return pairs


def compare(retail_elf: Elf, ours_elf: Elf, addresses=retail_addresses, linked=None,
            ) -> tuple[list[Slot], int, list[str]]:
    """(slots that differ, slots compared, retail tables without a partner).

    *linked* returns our object as the linker leaves it; it is asked for only
    when a table has no partner otherwise.
    """
    retail, ours = Obj(retail_elf), Obj(ours_elf)
    pairs = pair_tables(retail, ours)
    wrong, compared, lone = compare_pairs(retail, ours, pairs, addresses)
    if lone and linked is not None:
        found = pair_by_place(retail, Obj(linked()), lone)
        if found:
            return compare_pairs(retail, ours, pairs | found, addresses)
    return wrong, compared, lone


def compare_pairs(retail: Obj, ours: Obj, pairs: dict[str, str], addresses
                  ) -> tuple[list[Slot], int, list[str]]:
    wrong: list[Slot] = []
    unpaired: list[str] = []
    reached: set[str] = set()
    compared = 0
    for name, table in retail.tables.items():
        a = retail.slots(table)
        if name in pairs:
            partner = ours.tables[pairs[name]]
            b = ours.slots(partner)
        elif a and not is_switch_table(retail, a):
            unpaired.append(name)
            continue
        else:
            continue
        if is_switch_table(retail, a):
            continue
        size = min(table.size, partner.size)
        for off in sorted(k for k in a.keys() | b.keys() if k < size):
            p, q = a.get(off), b.get(off)
            compared += 1
            if p is None or q is None:
                same = (is_address_of(ours.word(partner, off), p, addresses()) if q is None
                        else is_address_of(retail.word(table, off), q, addresses()))
            else:
                same = same_target(retail, ours, p, q)
            if not same:
                wrong.append(Slot(name, off, show(p), show(q)))
            elif p and retail.is_data(p.symbol):
                reached.add(p.symbol.name)
    return wrong, compared, [n for n in unpaired if n not in reached]


def check_unit(unit: tuple[str, bool, tuple[str, str]]) -> tuple[list[Slot], int, list[str]]:
    name, finished, (retail, ours) = unit

    def linked() -> Elf:
        view = linked_view(Path(ours), ROOT, "us", name.removeprefix("main/"), retail_object=Path(retail))
        return read_elf(view.path)

    return compare(read_elf(retail), read_elf(ours), linked=linked if finished else None)


def scan(root: Path = ROOT, jobs: int = 4) -> tuple[dict, dict, int, list[str], dict]:
    """(finished unit -> wrong slots, other unit -> wrong slots, slots compared,
    finished units without an object, finished unit -> retail tables without a partner)."""
    units = []
    missing: list[str] = []
    for u in json.loads((root / "objdiff.json").read_text())["units"]:
        if not u.get("target_path") or not u.get("base_path"):
            continue
        finished = bool((u.get("metadata") or {}).get("complete"))
        a, b = root / u["target_path"], root / u["base_path"]
        if a.is_file() and b.is_file():
            units.append((u["name"], finished, (str(a), str(b))))
        elif finished:
            missing.append(u["name"])
    failing: dict[str, list[Slot]] = {}
    open_units: dict[str, list[Slot]] = {}
    unpaired: dict[str, list[str]] = {}
    compared = 0
    with ProcessPoolExecutor(jobs) as pool:
        for (name, finished, _), (wrong, n, lone) in zip(
                units, pool.map(check_unit, units, chunksize=16)):
            compared += n
            if finished and lone:
                unpaired[name] = lone
            if wrong:
                (failing if finished else open_units)[name] = wrong
    return failing, open_units, compared, missing, unpaired


def gate(verbose: bool = False, jobs: int = 4) -> int:
    failing, open_units, compared, missing, lone = scan(ROOT, jobs)
    print(f"vtable-slot-gate: {compared} pointer slot(s) compared, "
          f"{sum(map(len, lone.values()))} table(s) of finished units not paired")
    if open_units:
        print(f"vtable-slot-gate: {sum(map(len, open_units.values()))} slot(s) differ in "
              f"{len(open_units)} unfinished unit(s) (reported only)")
        if verbose:
            for unit, slots in sorted(open_units.items()):
                for s in slots:
                    print(f"  open: {unit} {s.table}+{s.offset:#x}: retail {s.retail}, ours {s.ours}")
    for unit, slots in sorted(failing.items()):
        for s in slots:
            print(f"FAIL: {unit} {s.table}+{s.offset:#x}: retail {s.retail}, ours {s.ours}", file=sys.stderr)
    for unit, tables in sorted(lone.items()):
        print(f"FAIL: {unit}: nothing of ours pairs with {' '.join(tables)}", file=sys.stderr)
    if missing:
        print(f"FAIL: {len(missing)} finished unit(s) without a built object (build first): "
              + ", ".join(missing[:5]), file=sys.stderr)
    if failing or missing or lone:
        print("  (a swapped vtable slot usually means the class declares its virtuals in another order)",
              file=sys.stderr)
        return 1
    print("vtable-slot-gate: OK")
    return 0


if __name__ == "__main__":
    import argparse

    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--verbose", action="store_true", help="also list the slots of unfinished units")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    args = ap.parse_args()
    sys.exit(gate(args.verbose, args.jobs))
