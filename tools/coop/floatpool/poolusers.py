"""For a unit: each retail pool slot -> referencing retail functions (address order), and the
first-use order of slots by function address.  usage: poolusers.py <unit> [.sdata2]"""
import sys; sys.path.insert(0, '/tmp/xb/floatpool')
from census import Obj
unit = sys.argv[1]; sec = sys.argv[2] if len(sys.argv) > 2 else '.sdata2'
T = Obj(f'build/us/obj/{unit}.o')
import os
B = Obj(f'build/us/src/{unit}.o') if os.path.exists(f'build/us/src/{unit}.o') else None
funcs = sorted((a, s, n) for n, (a, s) in T.funcs.items())
def fn_at(o):
    return next(((a, n) for a, s, n in funcs if a <= o < a + s), (None, '?'))
users = {}
for r in T.rel:
    if r[3] != sec: continue
    users.setdefault(r[4] + r[5], []).append(fn_at(r[0]))
d = T.data[sec]
for a, s, n in T.pool[sec]:
    u = sorted(set(users.get(a, [])))
    import struct
    v = struct.unpack('>f', d[a:a+4])[0] if a + 4 <= len(d) else 0
    print(f'+{a:#05x} {n:20s} {v:<12g} ' + ', '.join(f'{x:#x}:{m[:38]}{"" if (B and m in B.funcs) else "[UNPAIRED]"}' for x, m in u[:4]) + (' ...' if len(u) > 4 else '') + ('  <UNREFERENCED>' if not u else ''))
