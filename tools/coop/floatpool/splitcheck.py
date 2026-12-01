"""Split-boundary evidence from retail pools.
 (a) GROUPS: walk each retail .sdata2 in address order; a value already seen in the current group
     starts a new group (MWCC pools are deduplicated per TU).  Map groups -> referencing text.
 (b) XREF: retail objects whose code references another split's .sdata2 symbol (impossible for
     compiler-pooled literals; a split error or a real named const global).
usage: splitcheck.py [-v]"""
import sys, json, os, struct, collections
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from census import Obj
SEC = '.sdata2'
units = [u for u in json.load(open('objdiff.json'))['units'] if u.get('target_path') and os.path.exists(u['target_path'])]
owner = {}; objs = {}
for u in units:
    T = Obj(u['target_path']); objs[u['name']] = T
    for a, s, n in T.pool.get(SEC, []): owner[n] = u['name']
grouped = []
for name, T in objs.items():
    P = T.pool.get(SEC, []); d = T.data.get(SEC, b'')
    if not P: continue
    groups = [[]]; seen = set()
    for a, s, n in P:
        v = d[a:a + s]
        if s in (4, 8) and v in seen and v != bytes(s) * 0 + v[:0]:
            groups.append([]); seen = set()
        seen.add(v); groups[-1].append((a, s, n))
    if len(groups) < 2: continue
    funcs = sorted((a, s, n) for n, (a, s) in T.funcs.items())
    rng = []
    for g in groups:
        addrs = {a for a, s, n in g}
        fa = sorted({next((fa for fa, fs, fn in funcs if fa <= r[0] < fa + fs), -1) for r in T.rel if r[3] == SEC and r[4] + r[5] in addrs})
        rng.append((g[0][0], g[-1][0], fa[0] if fa else None, fa[-1] if fa else None))
    used = [x for x in rng if x[2] is not None]
    clean = all(used[i][3] < used[i + 1][2] for i in range(len(used) - 1))
    grouped.append((name, clean, rng))
xref = collections.defaultdict(set)
for name, T in objs.items():
    for r in T.rel:
        if r[3] is None and r[2] in owner and owner[r[2]] != name:
            xref[(name, owner[r[2]])].add(r[2])
print(f'units with >1 dedup group in retail .sdata2: {len(grouped)}; text-ordered (clean split evidence): {sum(1 for g in grouped if g[1])}')
for n, c, r in grouped:
    print(('CLEAN ' if c else 'mixed ') + n + ' ' + ' | '.join(f'pool+{a:#x}..{b:#x} text {fa:#x}..{fb:#x}' if fa is not None else f'pool+{a:#x}..{b:#x} UNREF' for a, b, fa, fb in r))
print(f'\nretail cross-split .sdata2 references: {len(xref)} (referrer -> owner)')
for (a, b), labs in sorted(xref.items()): print(f'  {a} -> {b}: {sorted(labs)[:6]}{" ..." if len(labs) > 6 else ""} ({len(labs)})')
