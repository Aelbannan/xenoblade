#!/usr/bin/env python3
"""Git merge driver: per-address 3-way merge for config/<region>/symbols.txt.

Key = (section, address) — the stable identity of a symbols.txt entry. Keying
by name (the old behaviour) turned every rename into delete+add and left both
the old and the new name at the same address after a merge.

For each key: equal on both sides -> keep; only one side changed it vs base
(including renames, edits and deletions) -> that side; both changed it
differently -> conflict (ours is kept, the entry is reported, exit 1 so git
marks the file unmerged). Ours order is preserved; theirs-only entries are
inserted after their predecessor in theirs. Lines sharing one address (rare
local labels) are disambiguated by name.

Usage (git merge driver): merge_symbols.py %O %A %B — result written to %A.
"""
import re
import sys

_ENTRY = re.compile(r"^(\S+)\s*=\s*(\S+?):(0x[0-9A-Fa-f]+)")


def index(lines):
    d, order = {}, []
    for line in lines:
        m = _ENTRY.match(line)
        k = (m.group(2), int(m.group(3), 16)) if m else ("#", line)
        if k in d:
            k = k + (line.split(None, 1)[0],)
        d[k] = line
        order.append(k)
    return d, order


def merge(base_lines, ours_lines, theirs_lines):
    b, _ = index(base_lines)
    o, o_order = index(ours_lines)
    t, t_order = index(theirs_lines)
    merged, conflicts = {}, []
    for k in set(b) | set(o) | set(t):
        bv, ov, tv = b.get(k), o.get(k), t.get(k)
        if ov == tv:
            r = ov
        elif ov == bv:
            r = tv
        elif tv == bv:
            r = ov
        else:
            conflicts.append((k, bv, ov, tv))
            r = ov
        if r is not None:
            merged[k] = r
    res = [k for k in o_order if k in merged]
    pos = {k: i for i, k in enumerate(res)}
    for i, k in enumerate(t_order):
        if k not in merged or k in pos:
            continue
        j = next((pos[p] for p in reversed(t_order[:i]) if p in pos), None)
        res.insert(len(res) if j is None else j + 1, k)
        pos = {kk: ii for ii, kk in enumerate(res)}
    return [merged[k] for k in res], conflicts


def main():
    if len(sys.argv) != 4:
        sys.stderr.write("usage: merge_symbols.py %O %A %B\n")
        return 2
    base_p, ours_p, theirs_p = sys.argv[1:4]
    with open(base_p) as f:
        base_lines = f.read().splitlines()
    with open(ours_p) as f:
        ours_lines = f.read().splitlines()
    with open(theirs_p) as f:
        theirs_lines = f.read().splitlines()
    out, conflicts = merge(base_lines, ours_lines, theirs_lines)
    with open(ours_p, "w") as f:
        f.write("\n".join(out) + ("\n" if out else ""))
    for k, bv, ov, tv in conflicts:
        sys.stderr.write(f"merge_symbols: CONFLICT at {k[0]}:{k[1]:#x}\n  base:   {bv}\n  ours:   {ov}\n  theirs: {tv}\n")
    return 1 if conflicts else 0


if __name__ == "__main__":
    sys.exit(main())
