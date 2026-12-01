"""Pool-prefix blockers: for each unit with pool-only near-misses, the first .sdata2 offset where our
pool diverges from retail, and the retail function that first uses that slot (the function whose
literal emission must be fixed first).  usage: blockers.py [--unit SUBSTR]"""
import sys, json, os
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from census import Obj
SEC = '.sdata2'
c = json.load(open('/tmp/xb/floatpool/census.json'))
rep = json.load(open('build/us/report.json'))
pct = {(u['name'], f['name']): f.get('fuzzy_match_percent', 0) for u in rep['units'] for f in u.get('functions', [])}
flt = sys.argv[sys.argv.index('--unit') + 1] if '--unit' in sys.argv else None
for u in c:
    if not (u['pool_only'] or u['pool_value_diff']): continue
    if flt and flt not in u['unit']: continue
    p = u['unit'][len('main/'):]
    T = Obj(f'build/us/obj/{p}.o'); B = Obj(f'build/us/src/{p}.o')
    td, bd = T.data.get(SEC, b''), B.data.get(SEC, b'')
    div = next((i for i in range(0, max(len(td), len(bd)), 4) if td[i:i + 4] != bd[i:i + 4]), None)
    funcs = sorted((a, s, n) for n, (a, s) in T.funcs.items())
    users = []
    if div is not None:
        for r in sorted(T.rel):
            if r[3] == SEC and r[4] + r[5] <= div < r[4] + r[5] + 8:
                fn = next((n for a, s, n in funcs if a <= r[0] < a + s), '?'); users.append(fn)
    first = users[0] if users else None
    st = None
    if first:
        st = 'UNPAIRED' if first not in B.funcs else f'{pct.get((u["unit"], first), "?")}%'
    ext = len(u['pool'].get(SEC, {}).get('extern_labels_in_ours', []))
    print(f"{u['unit']}: near-miss={len(u['pool_only'])+len(u['pool_value_diff'])} diverge@+{div:#x} " if div is not None else f"{u['unit']}: pool equal (diffs in .sdata) ", end='')
    print(f"first-user={first} [{st}] ext_labels={ext}" if div is not None else '')
