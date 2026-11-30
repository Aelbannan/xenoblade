"""Float-pool census.  For every objdiff unit, find functions whose code is identical after masking
relocation fields and whose only differing relocations point into .sdata2/.sdata (objdiff's
reloc_eq: same name+addend, or same section + same address).  Also profile each unit's pool.
usage: .venv/bin/python3 /tmp/xb/floatpool/census.py [--json out.json] [--unit SUBSTR]"""
import json, sys, struct, collections, os
from elftools.elf.elffile import ELFFile

POOLS = ('.sdata2', '.sdata')
MASK = {1: 0xFFFFFFFF, 4: 0xFFFF, 5: 0xFFFF, 6: 0xFFFF, 10: 0x03FFFFFC, 11: 0xFFFC, 109: 0x001FFFFF}

class Obj:
    def __init__(self, path):
        self.f = open(path, 'rb'); e = ELFFile(self.f); self.e = e
        self.secs = list(e.iter_sections())
        self.syms = list(e.get_section_by_name('.symtab').iter_symbols())
        self.secname = {i: s.name for i, s in enumerate(self.secs)}
        self.data = {s.name: s.data() for s in self.secs if s.name in POOLS + ('.text',) and s['sh_type'] != 'SHT_NOBITS'}
        self.funcs = {}
        self.byname = {}
        for s in self.syms:
            sh = s['st_shndx']
            if isinstance(sh, int):
                self.byname.setdefault(s.name, s)
                if self.secname.get(sh) == '.text' and s['st_info']['type'] == 'STT_FUNC':
                    self.funcs[s.name] = (s['st_value'], s['st_size'])
        self.pool = collections.defaultdict(list)
        for s in self.syms:
            sh = s['st_shndx']
            if isinstance(sh, int) and self.secname.get(sh) in POOLS and s['st_info']['type'] != 'STT_SECTION' and s.name:
                self.pool[self.secname[sh]].append((s['st_value'], s['st_size'], s.name))
        for v in self.pool.values(): v.sort()
        self.undef = {s.name for s in self.syms if s['st_shndx'] == 'SHN_UNDEF' and s.name}
        self.rel = []  # (off, type, symname, sec or None, addr or None, addend)
        rs = e.get_section_by_name('.rela.text')
        if rs:
            for r in rs.iter_relocations():
                s = self.syms[r['r_info_sym']]; sh = s['st_shndx']
                sec = self.secname.get(sh) if isinstance(sh, int) else None
                self.rel.append((r['r_offset'], r['r_info_type'], s.name, sec,
                                 s['st_value'] if sec else None, r['r_addend']))
        self.rel.sort()

    def value(self, sec, addr, n=4):
        d = self.data.get(sec)
        if d is None or addr is None or addr + n > len(d): return None
        return d[addr:addr + n]

def resolve(o, other, r):
    """(section, address+addend, value-bytes) for a reloc; undefined names resolved via other obj."""
    off, typ, name, sec, addr, add = r
    if sec is None and name in other.byname:
        s = other.byname[name]; sec = other.secname.get(s['st_shndx']); addr = s['st_value']
        return sec, addr + add, other.value(sec, addr + add), True
    if sec is None: return None, None, None, False
    return sec, addr + add, o.value(sec, addr + add), False

def masked(o, a, size, rels):
    b = bytearray(o.data['.text'][a:a + size])
    for off, typ, *_ in rels:
        w = (off - a) & ~3
        if w + 4 > len(b): continue
        m = MASK.get(typ, 0xFFFFFFFF) if typ != 4 and typ != 6 and typ != 5 else 0xFFFF
        v = struct.unpack('>I', b[w:w + 4])[0] & ~m
        b[w:w + 4] = struct.pack('>I', v)
    return bytes(b)

def frels(o, a, size):
    return [r for r in o.rel if a <= r[0] < a + size]

def analyse(unit, T, B):
    out = {'unit': unit, 'pool_only': [], 'pool_value_diff': []}
    for fn, (ta, ts) in T.funcs.items():
        if fn not in B.funcs: continue
        ba, bs = B.funcs[fn]
        if ts != bs or ts == 0: continue
        tr, br = frels(T, ta, ts), frels(B, ba, bs)
        if [r[0] - ta for r in tr] != [r[0] - ba for r in br]: continue
        if masked(T, ta, ts, tr) != masked(B, ba, bs, br): continue
        bad = []; ok = True; valsame = True
        for x, y in zip(tr, br):
            if x[2] == y[2] and x[5] == y[5]: continue
            ts_, taddr, tval, _ = resolve(T, B, x); bs_, baddr, bval, viaext = resolve(B, T, y)
            if ts_ == bs_ and taddr == baddr and ts_ is not None: continue
            if ts_ not in POOLS: ok = False; break
            bad.append((x[0] - ta, x[2], hex(taddr or 0), y[2], hex(baddr or 0) if baddr is not None else None))
            if tval != bval: valsame = False
        if not ok or not bad: continue
        (out['pool_only'] if valsame else out['pool_value_diff']).append({'fn': fn, 'size': ts, 'diffs': bad})
    # pool profile
    prof = {}
    for sec in POOLS:
        tp = T.pool.get(sec, []); td = T.data.get(sec, b'')
        if not tp: continue
        referenced = {(r[3], r[4] + r[5]) for r in T.rel if r[3] == sec}
        unref = [n for a, s, n in tp if not any(sec == rs and a <= ra < a + max(s, 1) for rs, ra in referenced)]
        vals = collections.Counter(td[a:a + s] for a, s, n in tp if s in (4, 8))
        ext = [n for a, s, n in tp if n in B.undef]
        lit = [n for a, s, n in B.pool.get(sec, []) if n.startswith('@')]
        prof[sec] = {'retail_bytes': len(td), 'ours_bytes': len(B.data.get(sec, b'')),
                     'bytes_equal': td == B.data.get(sec, b''), 'retail_syms': len(tp),
                     'unreferenced': unref, 'dup_values': sum(c - 1 for c in vals.values() if c > 1),
                     'extern_labels_in_ours': ext, 'our_literals': len(lit)}
    out['pool'] = prof
    return out

def main():
    args = sys.argv[1:]
    jout = args[args.index('--json') + 1] if '--json' in args else None
    flt = args[args.index('--unit') + 1] if '--unit' in args else None
    units = json.load(open('objdiff.json'))['units']
    res = []; allundef = collections.defaultdict(set)
    for u in units:
        tp, bp = u.get('target_path'), u.get('base_path')
        if not tp or not bp or not os.path.exists(tp) or not os.path.exists(bp): continue
        try:
            B = Obj(bp)
            for n in B.undef: allundef[n].add(u['name'])
            if flt and flt not in u['name']: continue
            T = Obj(tp)
            res.append(analyse(u['name'], T, B))
        except Exception as ex:
            print('ERR', u['name'], ex, file=sys.stderr)
    # cross-TU referrers of each unit's retail pool labels
    for r in res:
        for sec, p in r['pool'].items():
            pass
    hit = [r for r in res if r['pool_only'] or r['pool_value_diff']]
    nf = sum(len(r['pool_only']) for r in res); nv = sum(len(r['pool_value_diff']) for r in res)
    print(f'units scanned {len(res)}; units with pool-only near-misses {len(hit)}; functions pool-only {nf}; pool-value-diff {nv}')
    for r in sorted(hit, key=lambda r: -len(r['pool_only'])):
        p = r['pool'].get('.sdata2', {})
        print(f"{r['unit']}: pool_only={len(r['pool_only'])} valdiff={len(r['pool_value_diff'])} "
              f"sdata2 retail={p.get('retail_bytes')} ours={p.get('ours_bytes')} eq={p.get('bytes_equal')} "
              f"ext={len(p.get('extern_labels_in_ours', []))} lit={p.get('our_literals')} dup={p.get('dup_values')} unref={len(p.get('unreferenced', []))}")
        for f in r['pool_only'] + r['pool_value_diff']:
            print('    ', f['fn'], f['size'], f['diffs'][:3])
    # systemic profile: units whose sdata2 mixes extern labels and literals
    mixed = [r for r in res if r['pool'].get('.sdata2') and r['pool']['.sdata2']['extern_labels_in_ours'] and r['pool']['.sdata2']['our_literals']]
    extonly = [r for r in res if r['pool'].get('.sdata2') and r['pool']['.sdata2']['extern_labels_in_ours'] and not r['pool']['.sdata2']['our_literals']]
    eq = [r for r in res if r['pool'].get('.sdata2', {}).get('bytes_equal')]
    tot = [r for r in res if r['pool'].get('.sdata2')]
    print(f'\nunits with retail .sdata2: {len(tot)}; sdata2 byte-equal: {len(eq)}; mixed extern+literal: {len(mixed)}; extern-only: {len(extonly)}')
    cross = {}
    for r in tot:
        labs = [n for a, s, n in []]
    if jout:
        for r in res:
            for sec, p in r['pool'].items():
                p['cross_tu_referrers'] = {n: sorted(allundef.get(n, set()) - {r['unit']}) for n in p['extern_labels_in_ours'] if allundef.get(n, set()) - {r['unit']}}
        json.dump(res, open(jout, 'w'), indent=1)

if __name__ == '__main__':
    main()
