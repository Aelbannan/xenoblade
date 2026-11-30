"""Root-cause classification of every unit whose .sdata2 differs from retail.
usage: .venv/bin/python3 /tmp/xb/floatpool/classify.py [--unit SUBSTR] [-v]"""
import sys, json, os, collections
sys.path.insert(0, '/tmp/xb/floatpool')
from census import Obj
SEC = '.sdata2'

def entries(o, ref8=None):
    """Atoms: doubles stay 8 bytes; float pairs / aggregates / trailing pad split into words."""
    d = o.data.get(SEC, b''); out = []; P = o.pool.get(SEC, [])
    for i, (a, s, n) in enumerate(P):
        v = d[a:a + s]
        if s == 4 or (s == 8 and ref8 is None) or (s == 8 and a % 8 == 0 and (v in ref8 or v[:4] == bytes.fromhex('43300000'))):
            out.append((a, s, n, v)); continue
        for k in range(0, s - s % 4, 4):
            w = v[k:k + 4]
            if k and w == bytes(4) and i == len(P) - 1 and k + 4 == s: continue  # TU alignment pad
            out.append((a + k, 4, n if k == 0 else f'{n}+{k}', w))
    return out

def classify(T, B):
    be = entries(B); te = entries(T, {v for a, s, n, v in be if s == 8})
    tv = collections.Counter(v for *_, v in te)
    ext = [(a, s, n, v) for a, s, n, v in te if n in B.undef]
    # values our build would need to emit itself if all extern labels became literals
    bv = collections.Counter(v for *_, v in be)
    have = bv | collections.Counter(v for *_, v in ext)
    missing = tv - have; extra = have - tv
    # functions in retail not in ours that reference the pool
    unpaired = sorted({fn for fn, (a, sz) in T.funcs.items() if fn not in B.funcs and
                       any(a <= r[0] < a + sz and r[3] == SEC for r in T.rel)})
    refd = {r[4] + r[5] for r in T.rel if r[3] == SEC}
    unref = [n for a, s, n, v in te if '+' not in n and not any(a <= x < a + max(s, 1) for x in refd)]
    tags = []
    if ext: tags.append('EXTERN')
    if unpaired: tags.append('UNPAIRED')
    if unref: tags.append('UNREF')
    if sum(c - 1 for c in tv.values() if c > 1): tags.append('RETAIL_DUP')
    if extra: tags.append('EXTRA')
    if missing and not unpaired and not unref: tags.append('MISSING')
    if not ext and not missing and not extra: tags.append('ORDER_OR_ALIGN')
    if any(n.startswith('@LOCAL@') or '$' in n for a, s, n, v in be): tags.append('LOCAL_STATIC')
    return tags, dict(ext=len(ext), missing=sum(missing.values()), extra=sum(extra.values()),
                      unpaired=unpaired, unref=unref, extra_vals=[v.hex() for v in extra], missing_vals=[v.hex() for v in missing])

if __name__ == '__main__':
    flt = sys.argv[sys.argv.index('--unit') + 1] if '--unit' in sys.argv else None
    verbose = '-v' in sys.argv
    tagc = collections.Counter(); prim = collections.Counter(); rows = []
    for u in json.load(open('objdiff.json'))['units']:
        tp, bp = u.get('target_path'), u.get('base_path')
        if flt and flt not in u['name']: continue
        if not tp or not os.path.exists(tp) or not bp or not os.path.exists(bp): continue
        T = Obj(tp)
        if not T.pool.get(SEC): continue
        B = Obj(bp)
        if T.data.get(SEC) == B.data.get(SEC): continue
        tags, info = classify(T, B)
        for t in tags: tagc[t] += 1
        prim[tags[0] if tags else '?'] += 1
        rows.append((u['name'], tags, info))
    print('differing units', len(rows)); print('tag counts', dict(tagc)); print('primary', dict(prim))
    for n, t, i in rows:
        if verbose or flt: print(n, t, {k: v for k, v in i.items() if v})
    json.dump(rows, open('/tmp/xb/floatpool/classify.json', 'w'), indent=1)
