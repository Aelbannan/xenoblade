#!/usr/bin/env python3
"""Data-owner sweep: list US data symbols whose owning TU differs from JP's.

The JP config (``config/jp/{splits,symbols}.txt``) carries the retail map's
object ownership.  For every symbol in a data section of the US build this
finds its JP counterpart and compares the TU that owns it in each region's
splits.  A mismatch is a candidate split fix: the symbol (and usually a run of
neighbours) belongs to another TU in retail.

US and JP addresses differ, so symbols are paired through *anchors*: real
(non-generated) names that occur exactly once in the same section of both
regions.  Between two consecutive anchors whose spans are equal, a US symbol
at offset ``d`` from the left anchor pairs with the JP symbol at the same
offset if the sizes agree ("offset" confidence).  Where the spans differ, the
symbol sizes in the gap are aligned with difflib ("aligned" confidence).

    python tools/coop/data_owner_sweep.py                    # summary + runs
    python tools/coop/data_owner_sweep.py --rows             # every symbol
    python tools/coop/data_owner_sweep.py --json OUT         # machine-readable
    python tools/coop/data_owner_sweep.py --section .sbss --unit kyoshin/CGame.cpp

Every finding is a candidate, not a fix: check it against hexdiff (and the
symbol order in the retail object) before moving a boundary.  Runs where US
and JP genuinely differ (region-specific TUs such as ErrMesData/encjapanese)
are reported as ``jp_unit_missing_in_us``.
"""
from __future__ import annotations

import argparse
import bisect
import difflib
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DATA_SECTIONS = (".rodata", ".data", ".bss", ".sdata", ".sbss", ".sdata2", ".sbss2")

SYM_RE = re.compile(r"^(?P<name>\S+)\s*=\s*(?P<sec>\.\w+):0x(?P<addr>[0-9A-Fa-f]+);(?P<rest>.*)$")
SIZE_RE = re.compile(r"\bsize:0x([0-9A-Fa-f]+)")
SPLIT_RE = re.compile(r"^\s+(\S+)\s+start:0x([0-9A-Fa-f]+)\s+end:0x([0-9A-Fa-f]+)")
GENERATED = re.compile(r"^(?:lbl_|@|\.\.|jumptable_|float_|double_|string_|switch_|gap_|pad_|__tail_)")


def parse_splits(region: str) -> dict[str, list[tuple[int, int, str]]]:
    """{section: sorted [(start, end, unit)]}."""
    out: dict[str, list[tuple[int, int, str]]] = defaultdict(list)
    cur = None
    for line in (ROOT / "config" / region / "splits.txt").read_text().splitlines():
        if line and not line[0].isspace() and line.endswith(":"):
            cur = line[:-1]
            continue
        m = SPLIT_RE.match(line)
        if m and cur and cur != "Sections":
            out[m.group(1)].append((int(m.group(2), 16), int(m.group(3), 16), cur))
    for v in out.values():
        v.sort()
    return out


def parse_symbols(region: str) -> dict[str, list[tuple[int, int, str]]]:
    """{section: sorted [(addr, size, name)]}."""
    out: dict[str, list[tuple[int, int, str]]] = defaultdict(list)
    for line in (ROOT / "config" / region / "symbols.txt").read_text().splitlines():
        m = SYM_RE.match(line)
        if not m or m.group("sec") not in DATA_SECTIONS:
            continue
        sm = SIZE_RE.search(m.group("rest"))
        out[m.group("sec")].append((int(m.group("addr"), 16), int(sm.group(1), 16) if sm else 0, m.group("name")))
    for v in out.values():
        v.sort()
    return out


def owner(splits: list[tuple[int, int, str]], addr: int) -> str | None:
    i = bisect.bisect_right(splits, (addr, 1 << 40, "")) - 1
    if i >= 0 and splits[i][0] <= addr < splits[i][1]:
        return splits[i][2]
    return None


def pair_section(us: list[tuple[int, int, str]], jp: list[tuple[int, int, str]]):
    """Yield (us_sym, jp_sym, confidence) for every US symbol that pairs."""
    def uniq(syms):
        c = Counter(n for _, _, n in syms)
        return {n: (a, s) for a, s, n in syms if c[n] == 1 and not GENERATED.match(n)}

    uu, ju = uniq(us), uniq(jp)
    anchors = sorted((uu[n][0], ju[n][0]) for n in set(uu) & set(ju))
    # keep only monotonic anchors (drop reordered ones)
    mono, last_jp = [], -1
    for ua, ja in anchors:
        if ja > last_jp:
            mono.append((ua, ja))
            last_jp = ja
    jp_by_addr = {a: (a, s, n) for a, s, n in jp}
    us_addrs = [a for a, _, _ in us]
    jp_addrs = [a for a, _, _ in jp]
    bounds = [(us[0][0] if us else 0, jp[0][0] if jp else 0)] + mono + [(1 << 40, 1 << 40)]
    for (ua0, ja0), (ua1, ja1) in zip(bounds, bounds[1:]):
        ui0, ui1 = bisect.bisect_left(us_addrs, ua0), bisect.bisect_left(us_addrs, ua1)
        ji0, ji1 = bisect.bisect_left(jp_addrs, ja0), bisect.bisect_left(jp_addrs, ja1)
        useg, jseg = us[ui0:ui1], jp[ji0:ji1]
        if not useg or not jseg:
            continue
        same_span = (ua1 - ua0) == (ja1 - ja0) and ua1 != 1 << 40
        if same_span:
            # equal span between anchors: layouts agree, pair by offset (sizes
            # may differ by trailing alignment padding, which dtk folds in)
            for u in useg:
                j = jp_by_addr.get(ja0 + (u[0] - ua0))
                if j is not None:
                    yield u, j, "offset"
            continue
        if len(useg) == len(jseg) and all(a[1] == b[1] for a, b in zip(useg, jseg)):
            for u, j in zip(useg, jseg):
                yield u, j, "offset"
            continue
        sm = difflib.SequenceMatcher(None, [s for _, s, _ in useg], [s for _, s, _ in jseg], autojunk=False)
        for blk in sm.get_matching_blocks():
            for k in range(blk.size):
                yield useg[blk.a + k], jseg[blk.b + k], "aligned"


def sweep(sections=DATA_SECTIONS):
    us_sp, jp_sp = parse_splits("us"), parse_splits("jp")
    us_sy, jp_sy = parse_symbols("us"), parse_symbols("jp")
    us_units = {u for v in us_sp.values() for _, _, u in v}
    rows = []
    for sec in sections:
        for u, j, conf in pair_section(us_sy.get(sec, []), jp_sy.get(sec, [])):
            uo, jo = owner(us_sp.get(sec, []), u[0]), owner(jp_sp.get(sec, []), j[0])
            if uo == jo:
                continue
            if jo is None:
                kind = "jp_unowned"
            elif jo not in us_units:
                kind = "jp_unit_missing_in_us"
            elif uo is None:
                kind = "us_unowned"
            else:
                kind = "misowned"
            rows.append({"section": sec, "us_addr": u[0], "size": u[1], "us_name": u[2], "jp_name": j[2],
                         "us_unit": uo, "jp_unit": jo, "kind": kind, "confidence": conf})
    return rows


def runs(rows):
    """Group contiguous rows with the same (section, us_unit, jp_unit, kind)."""
    out = []
    for r in sorted(rows, key=lambda r: (r["section"], r["us_addr"])):
        last = out[-1] if out else None
        key = (r["section"], r["us_unit"], r["jp_unit"], r["kind"])
        if last and last["key"] == key and r["us_addr"] <= last["end"] + 8:
            last["end"] = r["us_addr"] + r["size"]
            last["rows"].append(r)
        else:
            out.append({"key": key, "start": r["us_addr"], "end": r["us_addr"] + r["size"], "rows": [r]})
    return out


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--section", action="append", help="restrict to these sections")
    ap.add_argument("--unit", help="only rows whose US or JP owner is this unit")
    ap.add_argument("--kind", action="append", help="only these kinds (misowned, us_unowned, jp_unowned, jp_unit_missing_in_us)")
    ap.add_argument("--rows", action="store_true", help="print every symbol row")
    ap.add_argument("--trusted", action="store_true",
                    help="'offset' pairings whose JP name is a real (map) name; JP splits around "
                         "generated lbl_ names are themselves guesses and can be off by a TU")
    ap.add_argument("--confident", action="store_true",
                    help="only 'offset' pairings (equal spans between anchors); 'aligned' ones are size-sequence guesses")
    ap.add_argument("--json", help="write rows + runs to this path")
    a = ap.parse_args(argv)
    rows = sweep(tuple(a.section) if a.section else DATA_SECTIONS)
    if a.unit:
        rows = [r for r in rows if a.unit in (r["us_unit"], r["jp_unit"])]
    if a.kind:
        rows = [r for r in rows if r["kind"] in a.kind]
    if a.confident or a.trusted:
        rows = [r for r in rows if r["confidence"] == "offset"]
    if a.trusted:
        rows = [r for r in rows if not GENERATED.match(r["jp_name"]) and "_typestr" not in r["jp_name"]]
    rs = runs(rows)
    by = Counter((r["section"], r["kind"], r["confidence"]) for r in rows)
    print(f"data-owner sweep US vs JP: {len(rows)} symbols in {len(rs)} runs, {sum(r['size'] for r in rows):#x} bytes")
    for (sec, kind, conf), n in sorted(by.items()):
        print(f"  {sec:<8} {kind:<22} {conf:<8} {n}")
    for run in rs:
        sec, uo, jo, kind = run["key"]
        conf = "offset" if all(r["confidence"] == "offset" for r in run["rows"]) else "aligned"
        print(f"{sec:<8} {run['start']:#x}-{run['end']:#x} {len(run['rows']):>3} syms  US {uo} -> JP {jo}  [{kind}, {conf}]")
        if a.rows:
            for r in run["rows"]:
                print(f"    {r['us_addr']:#x} {r['size']:#6x} {r['us_name']}  (JP {r['jp_name']})")
    if a.json:
        Path(a.json).write_text(json.dumps({"rows": rows, "runs": [
            {"section": k[0], "us_unit": k[1], "jp_unit": k[2], "kind": k[3], "start": r["start"], "end": r["end"],
             "symbols": [x["us_name"] for x in r["rows"]]} for r in rs for k in [r["key"]]]}, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
