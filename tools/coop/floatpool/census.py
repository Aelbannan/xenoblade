"""Float-pool census.  For every objdiff unit, find functions whose code is identical after masking
relocation fields and whose only differing relocations point into .sdata2/.sdata (objdiff's
reloc_eq: same name+addend, or same section + same address).  Also profile each unit's pool.
usage: .venv/bin/python3 /tmp/xb/floatpool/census.py [--json out.json] [--unit SUBSTR]"""
import collections
import json
import os
import struct
import sys
from pathlib import Path
from typing import Iterable
from elftools.elf.elffile import ELFFile

POOLS = ('.sdata2', '.sdata')
MASK = {1: 0xFFFFFFFF, 4: 0xFFFF, 5: 0xFFFF, 6: 0xFFFF, 10: 0x03FFFFFC, 11: 0xFFFC, 109: 0x001FFFFF}


class Obj:
    def __init__(self, path):
        with open(path, 'rb') as f:
            e = ELFFile(f)
            secs = list(e.iter_sections())
            sym_sec = e.get_section_by_name('.symtab')
            syms = list(sym_sec.iter_symbols()) if sym_sec is not None else []
            self.secname = {i: s.name for i, s in enumerate(secs)}
            self.data = {
                s.name: s.data()
                for s in secs
                if s.name in POOLS + ('.text',) and s['sh_type'] != 'SHT_NOBITS'
            }
            self.funcs = {}
            self.byname = {}
            for s in syms:
                sh = s['st_shndx']
                if isinstance(sh, int):
                    self.byname.setdefault(s.name, (sh, s['st_value'], s['st_size']))
                    if self.secname.get(sh) == '.text' and s['st_info']['type'] == 'STT_FUNC':
                        self.funcs[s.name] = (s['st_value'], s['st_size'])
            self.pool = collections.defaultdict(list)
            for s in syms:
                sh = s['st_shndx']
                if (
                    isinstance(sh, int)
                    and self.secname.get(sh) in POOLS
                    and s['st_info']['type'] != 'STT_SECTION'
                    and s.name
                ):
                    self.pool[self.secname[sh]].append((s['st_value'], s['st_size'], s.name))
            for v in self.pool.values():
                v.sort()
            self.undef = {s.name for s in syms if s['st_shndx'] == 'SHN_UNDEF' and s.name}
            self.rel = []  # (off, type, symname, sec or None, addr or None, addend)
            rs = e.get_section_by_name('.rela.text')
            if rs:
                for r in rs.iter_relocations():
                    s = syms[r['r_info_sym']]
                    sh = s['st_shndx']
                    sec = self.secname.get(sh) if isinstance(sh, int) else None
                    self.rel.append((
                        r['r_offset'],
                        r['r_info_type'],
                        s.name,
                        sec,
                        s['st_value'] if sec else None,
                        r['r_addend'],
                    ))
            self.rel.sort()

    def value(self, sec, addr, n=4):
        d = self.data.get(sec)
        if d is None or addr is None or addr + n > len(d):
            return None
        return d[addr:addr + n]


def resolve(o, other, r):
    """(section, address+addend, value-bytes) for a reloc; undefined names resolved via other obj."""
    off, typ, name, sec, addr, add = r
    if sec is None and name in other.byname:
        sh, val, _sz = other.byname[name]
        sec = other.secname.get(sh)
        return sec, val + add, other.value(sec, val + add), True
    if sec is None:
        return None, None, None, False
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
    td2 = T.data.get('.sdata2', b'')
    bd2 = B.data.get('.sdata2', b'')
    out['sdata2_prefix_bytes'] = sdata2_prefix_bytes(td2, bd2)
    div, blocker = first_diverge_blocker(T, B)
    out['first_diverge_offset'] = div
    out['first_user_blocker'] = blocker
    return out


def sdata2_prefix_bytes(retail: bytes, decomp: bytes) -> int:
    """Longest retail-equal `.sdata2` prefix in bytes (padding-tolerant).

    Compares 4-byte aligned slots (and any trailing <4-byte remainder). If the
    shorter buffer matches the prefix of the longer one and the extra tail is
    < 8 zero bytes (MWCC / linker 8-byte alignment padding), credits full
    ``len(retail)``.
    """
    if not retail:
        return 0
    common = min(len(retail), len(decomp))
    matched = 0
    full_words = common - (common % 4)
    for off in range(0, full_words, 4):
        if retail[off:off + 4] != decomp[off:off + 4]:
            return matched
        matched = off + 4
    if common > full_words and retail[full_words:common] == decomp[full_words:common]:
        matched = common
    if matched == common:
        diff = abs(len(retail) - len(decomp))
        if diff == 0:
            return len(retail)
        if diff < 8:
            tail = retail[common:] if len(retail) > len(decomp) else decomp[common:]
            if all(b == 0 for b in tail):
                return len(retail)
    return matched


def first_diverge_blocker(T: Obj, B: Obj, sec: str = '.sdata2') -> tuple[int | None, str | None]:
    """Return ``(first_diverge_offset, first_retail_function)`` for differing `.sdata2`.

    Returns ``(None, None)`` if the pools match (up to trailing <8-byte zero padding).
    """
    td, bd = T.data.get(sec, b''), B.data.get(sec, b'')
    if sdata2_prefix_bytes(td, bd) == len(td) and (
        len(bd) <= len(td) or (len(bd) - len(td) < 8 and all(b == 0 for b in bd[len(td):]))
    ):
        return None, None
    div = next(
        (i for i in range(0, max(len(td), len(bd)), 4) if td[i:i + 4] != bd[i:i + 4]),
        None,
    )
    if div is None:
        return None, None
    funcs = sorted((a, s, n) for n, (a, s) in T.funcs.items())
    for r in T.rel:
        if r[3] == sec and r[4] is not None and r[4] + r[5] <= div < r[4] + r[5] + 8:
            fn = next((n for a, s, n in funcs if a <= r[0] < a + s), None)
            if fn is not None:
                return div, fn
    return div, None


def _read_section_bytes(path: Path, sec_name: str = '.sdata2') -> bytes:
    with open(path, 'rb') as f:
        e = ELFFile(f)
        sec = e.get_section_by_name(sec_name)
        if sec is None or sec['sh_type'] == 'SHT_NOBITS':
            return b''
        return sec.data()


def measure_sdata2_prefix_bytes(root: Path) -> dict[str, int]:
    """Return ``{unit_name: sdata2_prefix_bytes}`` for all objdiff units with retail `.sdata2`."""
    od_path = root / 'objdiff.json'
    if not od_path.is_file():
        return {}
    units = json.loads(od_path.read_text(encoding='utf-8')).get('units', [])
    out: dict[str, int] = {}
    for u in units:
        tp, bp = u.get('target_path'), u.get('base_path')
        if not tp or not bp:
            continue
        tp_p = root / tp
        bp_p = root / bp
        if not tp_p.is_file() or not bp_p.is_file():
            continue
        try:
            td = _read_section_bytes(tp_p, '.sdata2')
            if not td:
                continue
            bd = _read_section_bytes(bp_p, '.sdata2')
            out[str(u['name'])] = sdata2_prefix_bytes(td, bd)
        except Exception:
            continue
    return out


def scan_floatpool(
    root: Path,
    *,
    unit_filter: Iterable[str] | None = None,
) -> list[dict]:
    """Run float-pool analysis over objdiff units under *root* (optionally filtered).

    *unit_filter*, if given, matches either full ``main/...`` unit names or
    ``main/``-stripped names.
    """
    od_path = root / 'objdiff.json'
    if not od_path.is_file():
        return []
    want = (
        {u.removeprefix('main/') for u in unit_filter}
        if unit_filter is not None
        else None
    )
    units = json.loads(od_path.read_text(encoding='utf-8')).get('units', [])
    res: list[dict] = []
    for u in units:
        uname = str(u.get('name') or '')
        if want is not None and uname.removeprefix('main/') not in want:
            continue
        tp, bp = u.get('target_path'), u.get('base_path')
        if not tp or not bp:
            continue
        tp_p = root / tp
        bp_p = root / bp
        if not tp_p.is_file() or not bp_p.is_file():
            continue
        try:
            T = Obj(tp_p)
            B = Obj(bp_p)
            res.append(analyse(uname, T, B))
        except Exception:
            continue
    return res


def scan_splitcheck(root: Path, sec: str = '.sdata2') -> dict:
    """Return retail dedup-group and cross-split `.sdata2` reference evidence."""
    od_path = root / 'objdiff.json'
    if not od_path.is_file():
        return {'dedup_groups': [], 'cross_split_refs': []}
    units = json.loads(od_path.read_text(encoding='utf-8')).get('units', [])
    owner: dict[str, str] = {}
    objs: dict[str, Obj] = {}
    for u in units:
        tp = u.get('target_path')
        if not tp:
            continue
        tp_p = root / tp
        if not tp_p.is_file():
            continue
        try:
            T = Obj(tp_p)
        except Exception:
            continue
        uname = str(u['name'])
        objs[uname] = T
        for _a, _s, n in T.pool.get(sec, []):
            owner[n] = uname
    grouped: list[dict] = []
    for name, T in objs.items():
        P = T.pool.get(sec, [])
        d = T.data.get(sec, b'')
        if not P:
            continue
        groups: list[list[tuple[int, int, str]]] = [[]]
        seen: set[bytes] = set()
        for a, s, n in P:
            v = d[a:a + s]
            if s in (4, 8) and v in seen:
                groups.append([])
                seen = set()
            seen.add(v)
            groups[-1].append((a, s, n))
        if len(groups) < 2:
            continue
        funcs = sorted((a, s, n) for n, (a, s) in T.funcs.items())
        rng = []
        for g in groups:
            addrs = {a for a, _s, _n in g}
            fa = sorted({
                next((fa_ for fa_, fs_, _fn in funcs if fa_ <= r[0] < fa_ + fs_), -1)
                for r in T.rel
                if r[3] == sec and r[4] is not None and (r[4] + r[5]) in addrs
            })
            fa = [x for x in fa if x >= 0]
            rng.append({
                'pool_start': g[0][0],
                'pool_end': g[-1][0],
                'text_start': fa[0] if fa else None,
                'text_end': fa[-1] if fa else None,
            })
        used = [x for x in rng if x['text_start'] is not None]
        clean = all(used[i]['text_end'] < used[i + 1]['text_start'] for i in range(len(used) - 1))
        grouped.append({'unit': name, 'clean': clean, 'groups': rng})
    xref: dict[tuple[str, str], set[str]] = collections.defaultdict(set)
    for name, T in objs.items():
        for r in T.rel:
            if r[3] is None and r[2] in owner and owner[r[2]] != name:
                xref[(name, owner[r[2]])].add(r[2])
    cross = [
        {'referrer': a, 'owner': b, 'labels': sorted(labs)}
        for (a, b), labs in sorted(xref.items())
    ]
    return {'dedup_groups': grouped, 'cross_split_refs': cross}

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
