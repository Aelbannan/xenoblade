#!/usr/bin/env python3
"""Convert retail ``.rodata`` string-pool label references into string literals.

A TU compiled with ``-str reuse,pool,readonly`` emits every string literal
into one ``@stringBase0`` object, in first-use order.  Many hand-written TUs
instead spell the pool as a named blob (``lbl_eu_X``, defined as a
``char[N] = "a\\0b\\0..."`` array or declared ``extern``) and index it as
``lbl_eu_X + 0xNN``.  This tool turns every such reference back into the
literal the retail bytes hold at that offset and removes the blob's
declaration/definition.

It is whole-label and verified:

* a label is converted only if its retail bytes are all NUL-terminated
  strings (plus trailing zero padding) and every reference names a string
  start;
* ``--apply`` builds the unit before/after (``hexdiff --all --json``) and
  keeps a label's conversion only when no function regresses and the unit's
  ``.rodata`` differs from retail in no more bytes than before.

Usage::

    .venv/bin/python3 tools/coop/faithful/string_literals.py --unit <u> [--dry-run|--apply] [--label lbl_eu_X]
"""
from __future__ import annotations

import argparse
import re
import sys
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[3]))

import importlib.util  # noqa: E402

_spec = importlib.util.spec_from_file_location(
    "xb_float_literals", Path(__file__).resolve().with_name("float_literals.py"))
fl = importlib.util.module_from_spec(_spec)
sys.modules[_spec.name] = fl
_spec.loader.exec_module(fl)  # ROOT honours XB_REPO_ROOT
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.objread import section_bytes  # noqa: E402
from tools.coop.lib.project import Project  # noqa: E402

ROOT = fl.ROOT
LABEL_RE = re.compile(r"\blbl_eu_[0-9A-Fa-f]{8}\b")
SYM_RE = re.compile(r"^(\S+) = (\.[a-z0-9_]+):0x([0-9A-Fa-f]+);.*?size:0x([0-9A-Fa-f]+)")


@dataclass
class Pool:
    name: str
    addr: int
    size: int
    data: bytes
    starts: dict[int, str]  # offset -> literal spelling


@dataclass
class Edit:
    path: Path
    start: int
    end: int
    new: str
    label: str


def c_literal(raw: bytes) -> str:
    """A C string literal (UTF-8 source; sjiswrap re-encodes to SJIS)."""
    try:
        text = raw.decode("shift_jis")
        if text.encode("shift_jis") != raw:
            text = None
    except UnicodeDecodeError:
        text = None
    out: list[str] = []
    if text is not None:
        for ch in text:
            o = ord(ch)
            if ch == '"':
                out.append('\\"')
            elif ch == "\\":
                out.append("\\\\")
            elif ch == "\n":
                out.append("\\n")
            elif ch == "\t":
                out.append("\\t")
            elif ch == "\r":
                out.append("\\r")
            elif o < 0x20 or o == 0x7F:
                out.append(f"\\{o:03o}")
            else:
                out.append(ch)
    else:
        for b in raw:
            ch = chr(b)
            if ch == '"':
                out.append('\\"')
            elif ch == "\\":
                out.append("\\\\")
            elif 0x20 <= b < 0x7F:
                out.append(ch)
            else:
                out.append(f"\\{b:03o}")
    return '"' + "".join(out) + '"'


def parse_pool(name: str, addr: int, data: bytes) -> Pool | None:
    """Split *data* into NUL-terminated strings; only zero padding may follow."""
    nonzero = [i for i, b in enumerate(data) if b]
    if not nonzero:
        return None
    str_end = nonzero[-1] + 2  # include the last string's terminator
    if str_end > len(data):
        return None
    starts: dict[int, str] = {}
    i = 0
    while i < str_end:
        j = data.find(b"\0", i)
        starts[i] = c_literal(data[i:j])
        i = j + 1
    return Pool(name, addr, len(data), data, starts)


def unit_ranges(splits: Path, unit_src: str) -> dict[str, tuple[int, int]]:
    out: dict[str, tuple[int, int]] = {}
    cur = None
    for line in splits.read_text().splitlines():
        if line and not line[0].isspace() and line.rstrip().endswith(":"):
            cur = line.rstrip()[:-1]
            continue
        if cur == unit_src and "start:" in line:
            p = line.split()
            out[p[0]] = (int(p[1].split(":")[1], 16), int(p[2].split(":")[1], 16))
    return out


USE_RE_TMPL = r"(?:&\s*{n}\s*\[\s*(?P<idx>0x[0-9A-Fa-f]+|\d+)\s*\])|(?:\(?\s*{n}\s*\+\s*(?P<add>0x[0-9A-Fa-f]+|\d+)\s*\)?)|(?P<bare>{n})"


def scan(paths: list[Path], pools: dict[str, Pool]) -> tuple[dict[Path, str], list[Edit], dict[str, str]]:
    """Edits per label; labels that cannot convert map to a reason."""
    texts = {p: p.read_text(encoding="utf-8") for p in paths}
    edits: list[Edit] = []
    bad: dict[str, str] = {}
    for path, text in texts.items():
        code = fl.mask_comments(text)
        for name, pool in pools.items():
            if name in bad:
                continue
            # declarations / definitions: whole statements naming the label
            for m in re.finditer(r"^[ \t]*(?:__declspec\([^)]*\)[ \t]*(?:__attribute__\(\([^)]*\)\)[ \t]*)?\n?[ \t]*)?"
                                 r"(?:extern[ \t]+(?:\"C\"[ \t]+)?)?(?:const[ \t]+)?(?:unsigned[ \t]+)?(?:char|u8|s8)[ \t]+"
                                 + name + r"\s*\[[^\]]*\][^;]*;[ \t]*\n?", code, re.M):
                edits.append(Edit(path, m.start(), m.end(), "", name))
            decl_spans = [(e.start, e.end) for e in edits if e.path == path and e.label == name and not e.new]
            use_re = re.compile(USE_RE_TMPL.format(n=re.escape(name)))
            for m in use_re.finditer(code):
                if any(a <= m.start() < b for a, b in decl_spans):
                    continue
                if m.group("bare"):
                    nxt = code[m.end():m.end() + 2].lstrip()
                    if nxt.startswith("[") or nxt.startswith("+"):
                        bad[name] = f"unhandled use at {path.name}:{code.count(chr(10), 0, m.start()) + 1}"
                        break
                    off = 0
                    s, e = m.start("bare"), m.end("bare")
                else:
                    raw = m.group("idx") or m.group("add")
                    off = int(raw, 0)
                    s, e = m.start(), m.end()
                    # keep a balancing paren the regex swallowed on one side only
                    frag = code[s:e]
                    if frag.count("(") != frag.count(")"):
                        inner = re.search(re.escape(name) + r"\s*\+\s*" + re.escape(raw), frag)
                        s, e = s + inner.start(), s + inner.end()
                lit = pool.starts.get(off)
                if lit is None:
                    bad[name] = f"offset 0x{off:x} is not a string start"
                    break
                edits.append(Edit(path, s, e, lit, name))
    for name in bad:
        edits = [e for e in edits if e.label != name]
    return texts, edits, bad


def render(texts: dict[Path, str], edits: list[Edit]) -> dict[Path, str]:
    out = dict(texts)
    for path in texts:
        mine = sorted((e for e in edits if e.path == path), key=lambda e: e.start, reverse=True)
        t = texts[path]
        for e in mine:
            t = t[:e.start] + e.new + t[e.end:]
        out[path] = t
    return out


def pool_symbol_edits(name: str, pool: Pool, ranges: dict[str, tuple[int, int]], unit_src: str) -> dict[Path, str]:
    """Config texts with *name* renamed to MWCC's own ``@stringBase0``.

    objdiff pairs the pool by name and size, so a converted pool keeps its retail
    address but takes the compiler's local name and the exact string length
    (trailing alignment padding excluded).  JP is renamed when its split puts a
    same-sized label at the same offset of the unit's ``.rodata``.
    """
    out: dict[Path, str] = {}
    nonzero = [i for i, b in enumerate(pool.data) if b]
    exact = nonzero[-1] + 2
    new_tail = f"// type:object size:0x{exact:X} scope:local data:string_table"
    for region in ("eu", "us", "jp"):
        sym_path = ROOT / "config" / region / "symbols.txt"
        if not sym_path.exists():
            continue
        text = sym_path.read_text()
        if region == "jp":
            jp_ranges = None
            for ext in (".cpp", ".c", ".cp"):
                jp_ranges = unit_ranges(ROOT / "config" / "jp" / "splits.txt", unit_src + ext) or jp_ranges
            if not jp_ranges or ".rodata" not in jp_ranges or ".rodata" not in ranges:
                continue
            want = jp_ranges[".rodata"][0] + (pool.addr - ranges[".rodata"][0])
            pat = re.compile(rf"^(\S+) = \.rodata:0x{want:08X};[^\n]*$", re.M | re.I)
        else:
            pat = re.compile(rf"^{re.escape(name)} = \.rodata:0x{pool.addr:08X};[^\n]*$", re.M | re.I)
        m = pat.search(text)
        if not m:
            continue
        sm = SYM_RE.match(m.group(0))
        if not sm or int(sm.group(4), 16) not in (pool.size, exact):
            continue
        align = re.search(r"\balign:\S+", m.group(0))
        line = f"@stringBase0 = .rodata:0x{int(sm.group(3), 16):08X}; {new_tail}"
        if align:
            line = line.replace(" data:string_table", f" {align.group(0)} data:string_table")
        out[sym_path] = text[:m.start()] + line + text[m.end():]
    return out


def has_pool_symbol(ranges: dict[str, tuple[int, int]]) -> bool:
    lo, hi = ranges[".rodata"]
    for line in (ROOT / "config" / load_config(None, ROOT).region / "symbols.txt").read_text().splitlines():
        if line.startswith("@stringBase0 = .rodata:"):
            m = SYM_RE.match(line)
            if m and lo <= int(m.group(3), 16) < hi:
                return True
    return False


def rodata_diff(decomp_obj: Path, retail_obj: Path) -> int:
    a = section_bytes(decomp_obj, ".rodata") or b""
    b = section_bytes(retail_obj, ".rodata") or b""
    return sum(1 for x, y in zip(a, b) if x != y) + abs(len(a) - len(b))


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--unit", required=True)
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--label", action="append", default=[])
    ap.add_argument("--force", action="store_true", help="write every edit unverified (investigation only)")
    ap.add_argument("--no-symbol", action="store_true", help="keep the label name in config/*/symbols.txt")
    args = ap.parse_args(argv)

    config = load_config(None, ROOT)
    project = Project(config)
    unit = project.resolve_unit(args.unit)
    paths = fl.writable_paths(unit)
    unit_src = unit.name.split("/", 1)[1] if "/" in unit.name else unit.name
    ranges = None
    for ext in (".cpp", ".c", ".cp"):
        r = unit_ranges(ROOT / "config" / config.region / "splits.txt", unit_src + ext)
        if r:
            ranges = r
            break
    if not ranges or ".rodata" not in ranges:
        print("no .rodata split for unit")
        return 1
    ro_start, ro_end = ranges[".rodata"]
    retail_ro = section_bytes(unit.target_path, ".rodata") or b""

    syms: dict[str, tuple[str, int, int]] = {}
    for line in (ROOT / "config" / config.region / "symbols.txt").read_text().splitlines():
        m = SYM_RE.match(line)
        if m:
            syms[m.group(1)] = (m.group(2), int(m.group(3), 16), int(m.group(4), 16))
    used = set()
    for p in paths:
        used |= set(LABEL_RE.findall(fl.mask_comments(p.read_text(encoding="utf-8"))))
    pools: dict[str, Pool] = {}
    for name in sorted(used):
        if args.label and name not in args.label:
            continue
        info = syms.get(name)
        if not info or info[0] != ".rodata" or not (ro_start <= info[1] < ro_end):
            continue
        off = info[1] - ro_start
        pool = parse_pool(name, info[1], retail_ro[off:off + info[2]])
        if pool is None:
            print(f"{name}: not a string pool")
            continue
        pools[name] = pool
    if not pools:
        print("no convertible .rodata string labels")
        return 0
    others = fl.find_other_users(set(pools), {p.resolve() for p in paths})
    for name in sorted(others):
        print(f"{name}: used by another TU; kept")
        pools.pop(name)
    texts, edits, bad = scan(paths, pools)
    for name, why in sorted(bad.items()):
        print(f"{name}: kept ({why})")
    labels = sorted({e.label for e in edits})
    # One pool per TU: only a lone converted label can become @stringBase0.
    sym_edits: dict[str, dict[Path, str]] = {}
    if not args.no_symbol and len(labels) == 1 and not has_pool_symbol(ranges):
        sym_edits[labels[0]] = pool_symbol_edits(labels[0], pools[labels[0]], ranges, unit_src)
    print(f"convertible: {', '.join(labels) or '-'} ({sum(1 for e in edits if e.new)} uses)")
    if args.force:
        for path, text in render(texts, edits).items():
            atomic_write_text(path, text)
        for cfg in sym_edits.values():
            for path, text in cfg.items():
                atomic_write_text(path, text)
        print("forced: wrote all edits unverified")
        return 0
    if not args.apply or not labels:
        return 0

    obj = ROOT / "build" / config.region / unit.source_path.relative_to(ROOT).with_suffix(".o")
    if not obj.exists():
        obj = next((ROOT / "build" / config.region).rglob(unit.source_path.stem + ".o"), obj)
    before = fl.hexdiff_snapshot(unit.name)
    base_diff = rodata_diff(obj, unit.target_path)
    kept: list[str] = []
    active = list(edits)
    cfg_orig = {p: p.read_text() for cfg in sym_edits.values() for p in cfg}
    for name in labels:
        trial = [e for e in active if e.label in kept or e.label == name]
        for path, text in render(texts, trial).items():
            atomic_write_text(path, text)
        for path, text in sym_edits.get(name, {}).items():
            atomic_write_text(path, text)
        try:
            after = fl.hexdiff_snapshot(unit.name)
            ok_build = True
        except Exception as exc:  # build failure
            ok_build = False
            print(f"{name}: build failed ({str(exc).splitlines()[0][:120]})")
        if ok_build:
            bad_fns = fl.regressions(before, after)
            diff = rodata_diff(obj, unit.target_path)
            if not bad_fns and diff <= base_diff:
                kept.append(name)
                before, base_diff = after, diff
                print(f"{name}: converted (.rodata diff {diff})")
                continue
            print(f"{name}: reverted (regressed: {', '.join(bad_fns[:5]) or '-'}; .rodata diff {diff} > {base_diff})"
                  if bad_fns or diff > base_diff else f"{name}: reverted")
        for path in sym_edits.get(name, {}):
            atomic_write_text(path, cfg_orig[path])
    final = [e for e in active if e.label in kept]
    for path, text in render(texts, final).items():
        atomic_write_text(path, text)
    if kept:
        fl.hexdiff_snapshot(unit.name)
    print(f"kept {len(kept)} of {len(labels)} label(s)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
