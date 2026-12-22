import subprocess,re,json,os
from concurrent.futures import ThreadPoolExecutor
OD='build/binutils/powerpc-eabi-objdump'
d=json.load(open('build/us/report.json'))
cfg={o['name']:o for o in json.load(open('objdiff.json'))['units']}
def J(p):
    r={}
    out=subprocess.run([OD,'-r','-j','.data','-j','.rodata',p],capture_output=True,text=True).stdout
    for l in out.splitlines():
        m=re.match(r'\w{8} R_PPC_ADDR32\s+(\S.*)\+0x(\w+)$',l)
        if m: r.setdefault(m[1],[]).append(int(m[2],16))
    return r
def one(u):
    o=cfg.get(u['name']); 
    if not o or not o.get('base_path') or not o.get('target_path'): return
    if not(os.path.exists(o['base_path']) and os.path.exists(o['target_path'])):return
    ok={f['name'] for f in u.get('functions',[]) if f.get('fuzzy_match_percent',0)==100}
    A=J(o['target_path']);B=J(o['base_path'])
    c=bool(u.get('metadata',{}).get('complete'))
    n=sum(k in ok for k in A)
    return n,[(u['name'],c,k,[hex(v) for v in A[k]][:12],[hex(v) for v in B.get(k,[])][:12]) for k in A if k in ok and A[k]!=B.get(k)]
with ThreadPoolExecutor(6) as e: R=[r for r in e.map(one,d['units']) if r]
print('matched functions with tables',sum(r[0] for r in R))
for r in R:
    for x in r[1]: print(*x)
