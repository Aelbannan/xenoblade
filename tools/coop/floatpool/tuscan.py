"""Per-function data-section reference ranges in retail text order (TU-boundary evidence).
usage: tuscan.py <unit> [<unit2> ...]   (units concatenated in order given)"""
import sys; sys.path.insert(0, '/tmp/xb/floatpool')
from census import Obj
SECS = ('.sdata2', '.sdata', '.sbss', '.data', '.rodata', '.bss')
for unit in sys.argv[1:]:
    T = Obj(f'build/us/obj/{unit}.o')
    base = {}
    print(f'== {unit}')
    for a, s, n in sorted((a, s, n) for n, (a, s) in T.funcs.items()):
        refs = {}
        for r in T.rel:
            if a <= r[0] < a + s and r[3] in SECS:
                refs.setdefault(r[3], set()).add(r[4] + r[5])
        undef = sorted({r[2] for r in T.rel if a <= r[0] < a + s and r[3] is None and r[2].startswith('lbl_')})
        cols = ' '.join(f'{k[1:]}[{min(v):#x}-{max(v):#x}]' for k, v in sorted(refs.items()))
        print(f'{a:#07x} {s:#06x} {n[:44]:44s} {cols} {"EXT:" + ",".join(undef) if undef else ""}')
