"""Dump .sdata2/.sdata pool contents and per-function pool references for a target/base object pair.
usage: pooldump.py <unit-path-without-.o e.g. monolib/src/lod/LODManager> [--sec .sdata2]"""
import sys, struct, collections
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

def load(path, secname):
    f = open(path, 'rb'); e = ELFFile(f)
    secs = list(e.iter_sections())
    idx = {s.name: i for i, s in enumerate(secs)}
    symtab = e.get_section_by_name('.symtab')
    syms = list(symtab.iter_symbols())
    pool = []
    data = b''
    if secname in idx:
        data = secs[idx[secname]].data()
        for s in syms:
            if s['st_shndx'] == idx[secname] and s['st_info']['type'] != 'STT_SECTION':
                pool.append((s['st_value'], s['st_size'], s.name))
    pool.sort()
    # functions in .text
    funcs = []
    tidx = idx.get('.text')
    for s in syms:
        if s['st_shndx'] == tidx and s['st_info']['type'] == 'STT_FUNC':
            funcs.append((s['st_value'], s['st_size'], s.name))
    funcs.sort()
    refs = collections.defaultdict(list)  # func -> [(off_in_func, poolname, target_off, value)]
    rs = e.get_section_by_name('.rela.text')
    if rs:
        for r in rs.iter_relocations():
            sym = syms[r['r_info_sym']]
            if sym['st_shndx'] != idx.get(secname): continue
            toff = sym['st_value'] + r['r_addend']
            o = r['r_offset']
            fn = next((n for a, sz, n in funcs if a <= o < a + sz), '?')
            val = val_at(data, toff)
            refs[fn].append((o, sym.name, toff, val))
    return pool, data, funcs, refs

def val_at(data, off):
    if off + 4 > len(data): return '?'
    u = struct.unpack('>I', data[off:off+4])[0]
    f = struct.unpack('>f', data[off:off+4])[0]
    return f'{f:g}' if 0x30000000 < (u & 0x7fffffff) < 0x50000000 or u == 0 else f'0x{u:08x}'

def fmtpool(pool, data):
    out = []
    for a, sz, n in pool:
        if sz == 8:
            d = struct.unpack('>d', data[a:a+8])[0]; v = f'{d:g}d/{val_at(data,a)}'
        else: v = val_at(data, a)
        out.append(f'  +{a:#05x} sz{sz} {n:28s} {v}')
    return out

if __name__ == '__main__':
    unit = sys.argv[1]; sec = sys.argv[3] if len(sys.argv) > 3 else '.sdata2'
    T = f'build/us/obj/{unit}.o'; B = f'build/us/src/{unit}.o'
    tp, td, tf, tr = load(T, sec); bp, bd, bf, br = load(B, sec)
    print(f'## {unit} {sec}: target {len(td):#x} bytes / {len(tp)} syms; ours {len(bd):#x} bytes / {len(bp)} syms')
    print('target pool:'); print('\n'.join(fmtpool(tp, td)))
    print('our pool:'); print('\n'.join(fmtpool(bp, bd)))
    only = sys.argv[2] if len(sys.argv) > 2 and sys.argv[2] != '-' else None
    for fn in sorted(set(tr) | set(br)):
        if only and only not in fn: continue
        a = [(x[2], x[3]) for x in tr.get(fn, [])]; b = [(x[2], x[3]) for x in br.get(fn, [])]
        same = 'SAME' if a == b else ('VALUES-SAME' if [v for _, v in a] == [v for _, v in b] else 'DIFF')
        print(f'{fn}: {same}\n   T {[(hex(o), v) for o, v in a]}\n   B {[(hex(o), v) for o, v in b]}')
