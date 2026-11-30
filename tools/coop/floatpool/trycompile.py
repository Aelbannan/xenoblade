"""Compile a modified copy of a TU out-of-tree and report per-function pool-reloc status vs retail.
usage: trycompile.py <unit e.g. monolib/src/math/CQuat> <modified.cpp>
Writes /tmp/xb/floatpool/exp/<name>.o only (never touches build/ or the source tree)."""
import sys, re, os, subprocess, shlex
sys.path.insert(0, '/tmp/xb/floatpool')
from census import Obj, analyse
unit, mod = sys.argv[1], sys.argv[2]
nin = open('build.ninja').read()
m = re.search(r'^build build/us/src/' + re.escape(unit) + r'\.o: (\S+) \$\n(.*?)\n(?=build |\n)', nin, re.S | re.M)
blk = m.group(0).replace('$\n', ' ')
src = blk.split()[3]
cflags = re.search(r'cflags = (.*?)\s+basedir', blk, re.S).group(1)
ver = re.search(r'mw_version = (\S+)', blk).group(1)
out = f'/tmp/xb/floatpool/exp/{os.path.basename(unit)}'
os.makedirs(out, exist_ok=True)
cmd = f'build/tools/wibo build/tools/sjiswrap.exe build/compilers/{ver}/mwcceppc.exe {cflags} -i {os.path.dirname(src)} -c {mod} -o {out}'
r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
if r.returncode: print(r.stdout[-3000:], r.stderr[-2000:]); sys.exit(1)
o = os.path.join(out, os.path.splitext(os.path.basename(mod))[0] + '.o')
T = Obj(f'build/us/obj/{unit}.o'); B = Obj(o); B0 = Obj(f'build/us/src/{unit}.o')
from census import frels, masked
def status(X):
    res = {}
    a = analyse(unit, T, X)
    bad = {f['fn'] for f in a['pool_only'] + a['pool_value_diff']}
    return a, bad
a1, bad1 = status(B); a0, bad0 = status(B0)
print('sdata2 retail', T.data.get('.sdata2', b'').hex(' ', 4)); print('sdata2 new   ', B.data.get('.sdata2', b'').hex(' ', 4))
print('pool-only before:', sorted(bad0)); print('pool-only after :', sorted(bad1))
# exact function check: masked bytes + all relocs eq
def exact(X):
    ok = set()
    for fn, (ta, ts) in T.funcs.items():
        if fn not in X.funcs or X.funcs[fn][1] != ts: continue
        xa = X.funcs[fn][0]; tr, xr = frels(T, ta, ts), frels(X, xa, ts)
        if [r[0]-ta for r in tr] != [r[0]-xa for r in xr] or masked(T, ta, ts, tr) != masked(X, xa, ts, xr): continue
        from census import resolve
        good = True
        for x, y in zip(tr, xr):
            if x[2] == y[2] and x[5] == y[5]: continue
            s1, a1_, _, _ = resolve(T, X, x); s2, a2, _, _ = resolve(X, T, y)
            if not (s1 == s2 and a1_ == a2 and s1): good = False; break
        if good: ok.add(fn)
    return ok
e0, e1 = exact(B0), exact(B)
print(f'exact-match functions before {len(e0)} after {len(e1)}; gained {sorted(e1-e0)}; lost {sorted(e0-e1)}')
