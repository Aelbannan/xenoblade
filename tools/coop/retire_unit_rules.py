#!/usr/bin/env python3
"""Classify UNIT_RULES and generate dry-run Class-A retirement plans.

Inspects ``tools/postprocess_reloc_names.py`` (``UNIT_RULES``), retail and
decompiled ELF objects, ``config/<region>/{splits,symbols}.txt``,
``build.ninja``, and ``weak_dedup`` / ``data_match`` gates.

Every entry is assigned a fix class:
  - ``A``: mechanical ``splits.txt`` / ``symbols.txt`` edit or already-obsolete
    rule (zero source changes);
  - ``B``: ``configure.py`` / LCF / compiler-flag / gate alignment fix;
  - ``C``: single-TU source or data reconstruction;
  - ``D``: cross-TU ownership, over-split TU merge, or shared hub/header work;
  - ``E``: unknown.

Dry-run only: this script NEVER edits ``config/``, ``src/``, ``libs/``,
``configure.py``, or ``tools/postprocess_reloc_names.py``.  It writes a
machine-applicable JSON plan (default ``/tmp/xb/postproc/plan.json``) that the
orchestrator can apply between matching waves.

Usage:
  .venv/bin/python3 tools/coop/retire_unit_rules.py --out /tmp/xb/postproc/plan.json --summary
  .venv/bin/python3 tools/coop/retire_unit_rules.py --unit btu_init.o --unit g3d_anmchr.o
"""
from __future__ import annotations

import argparse
import collections
import contextlib
import dataclasses
import hashlib
import io
import json
import re
import shutil
import struct
import sys
import tempfile
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools import postprocess_reloc_names as pp  # noqa: E402
from tools.coop import section_owners as so  # noqa: E402
from tools.coop.lib import data_match as dm  # noqa: E402
from tools.coop.lib import reloc_canon as rc  # noqa: E402
from tools.coop.lib import weak_dedup as wd  # noqa: E402

SCHEMA = 1
DEFAULT_OUT = Path("/tmp/xb/postproc/plan.json")

SYM_LINE_RE = re.compile(r"^(\S+)\s*=\s*(\S+?):0x([0-9A-Fa-f]+);\s*(.*)$")
SPLIT_RANGE_RE = re.compile(
    r"^(\s*)(\S+)(\s+)start:0x([0-9A-Fa-f]+)(\s+)end:0x([0-9A-Fa-f]+)(.*)$"
)
SIZE_RE = re.compile(r"size:0x([0-9A-Fa-f]+)")

# Known cross-TU / hub / header-design keys (verified against retail relocs,
# header references, and docs/evidence/pool_ownership_2026-10-23.md).
CROSS_TU_KEYS: dict[str, tuple[str, str]] = {
    "CArtsSet.o": (
        "D_cross_tu_symbol_api",
        "Placeholder C names (getArtsSlotRC etc.) are called from 15+ TUs; migrate header + callers + symbols.txt together.",
    ),
    "CView.o": (
        "D_cross_tu_symbol_api",
        "Placeholder __ct__CFontLayer and RTTI labels are referenced across CFontLayer/CDeviceFont/data_vtables.hpp.",
    ),
    "db_assert.o": (
        "D_cross_tu_symbol_api",
        "Placeholder lbl_eu_8066543C is declared in nw4r/db/db_assert.h; migrate header + TU + symbols.txt.",
    ),
    "CAttrTransform.o": (
        "D_header_inline_assert",
        "nw4r::math header inline assert strings (@STRING@AsinRad) deduplicate to CtrlAct.cpp.",
    ),
    "CCamUtil.o": (
        "D_header_inline_assert",
        "nw4r::math header inline assert strings (@STRING@AsinRad) deduplicate to CtrlAct.cpp.",
    ),
    "CMat34.o": (
        "D_header_inline_assert",
        "nw4r::math header inline assert strings (@STRING@AcosRad/AsinRad/FSqrt) deduplicate to CtrlAct/CActParamAnim.",
    ),
    "CDeviceGX.o": (
        "D_cross_tu_singleton_rtti",
        "Cross-TU RTTI/base vtable ownership (lbl_eu_80663758 hand-declared across headers + weak base dtors/vtables).",
    ),
    "CLibStaticData.o": (
        "D_cross_tu_singleton_rtti",
        "Singleton storage currently lives as filler bytes in CLibLayout.cpp plus cross-TU weak base RTTI.",
    ),
    "CGXCache.o": (
        "D_shared_pool_hub",
        "Owns shared monolib .sdata2/.rodata/.sdata hub labels (add_symbols) plus switch addend_patches.",
    ),
    "CLib.o": (
        "D_cross_tu_data_owner",
        "Shared @stringBase0 -> lbl_eu_80522F88 owned by CException.cpp plus -RTTI off.",
    ),
    "CBattleManager.o": (
        "D_cross_tu_data_owner",
        "Shared @stringBase0 -> lbl_eu_804FCC78 (CfObjectEnumList.cpp), add_symbols, and oversized .data/.rodata/.sdata2.",
    ),
    "CChainTimer.o": (
        "D_cross_tu_data_owner",
        "Vtable lbl_eu_80538278 currently owned by CChainActorList.cpp.",
    ),
    "CUICfManager.o": (
        "D_cross_tu_data_owner",
        "Base vtable __vt__10IWorkEvent -> lbl_eu_80525A10 owned by CTaskGame.cpp.",
    ),
    "CTaskCulling.o": (
        "D_cross_tu_data_owner",
        "Shared .bss object lbl_eu_80575820 owned by CtrlMoveNpc.cpp plus .sdata2 pool.",
    ),
    "LODMemMan.o": (
        "D_cross_tu_data_owner",
        "Vtable slot 0 retargets to lbl_eu_80663848 owned by UnkClass_80471EC8.cpp.",
    ),
    "CScnItemPool.o": (
        "D_cross_tu_data_owner",
        "Vtable/base-list retargets to unowned .sdata gap 0x80663940/0x80663948.",
    ),
    "sfd_adxt.o": (
        "D_cross_tu_data_owner",
        "References .rodata constant lbl_eu_8051CF40 owned by sfx_cnv.c.",
    ),
    "CScnItemCamera.o": (
        "D_oversplit_tu_or_shared_const",
        "Retail .sdata2 runs are scattered across 5 locations, indicating a .text split-boundary issue.",
    ),
    "code_804B2FF0.o": (
        "D_oversplit_tu_or_shared_const",
        "Catalog stub adjacent to CColiProc (shared TU boundary) plus stand-in sdata_ref_needle and align-4.",
    ),
}


# ---------------------------------------------------------------- pure parsers
def parse_splits(text: str) -> tuple[dict[str, dict[str, dict[str, Any]]], list[dict[str, Any]]]:
    """Parse ``splits.txt`` into per-unit section dicts and a flat slice list."""
    units: dict[str, dict[str, dict[str, Any]]] = {}
    slices: list[dict[str, Any]] = []
    cur: str | None = None
    for lineno, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        if not line[0].isspace() and stripped.endswith(":"):
            name = stripped[:-1]
            cur = None if name == "Sections" else name
            if cur is not None:
                units.setdefault(cur, {})
            continue
        if cur is None:
            continue
        m = SPLIT_RANGE_RE.match(line)
        if not m:
            continue
        sec = m.group(2)
        start = int(m.group(4), 16)
        end = int(m.group(6), 16)
        rec = {
            "unit": cur,
            "section": sec,
            "start": start,
            "end": end,
            "lineno": lineno,
            "line": line,
            "extra": m.group(7).strip(),
        }
        units[cur][sec] = rec
        slices.append(rec)
    return units, slices


def format_splits_trim_line(line: str, new_end: int) -> str:
    """Replace the ``end:0x...`` token on a ``splits.txt`` line, preserving formatting."""
    m = SPLIT_RANGE_RE.match(line)
    if not m:
        raise ValueError(f"not a splits.txt section range line: {line!r}")
    old_hex = m.group(6)
    use_upper = any(c in "ABCDEF" for c in old_hex)
    new_hex = f"{new_end:08X}" if use_upper else f"{new_end:08x}"
    return f"{m.group(1)}{m.group(2)}{m.group(3)}start:0x{m.group(4)}{m.group(5)}end:0x{new_hex}{m.group(7)}"


def parse_symbols(text: str) -> tuple[dict[str, dict[str, Any]], dict[str, list[dict[str, Any]]]]:
    """Parse ``symbols.txt`` into ``{name: rec}`` and ``{section: sorted [rec]}``."""
    by_name: dict[str, dict[str, Any]] = {}
    by_sec: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for lineno, line in enumerate(text.splitlines(), 1):
        m = SYM_LINE_RE.match(line)
        if not m:
            continue
        name, sec, addr_s, rest = m.groups()
        addr = int(addr_s, 16)
        sm = SIZE_RE.search(rest)
        rec = {
            "name": name,
            "section": sec,
            "address": addr,
            "size": int(sm.group(1), 16) if sm else 0,
            "lineno": lineno,
            "line": line,
        }
        by_name[name] = rec
        by_sec[sec].append(rec)
    for lst in by_sec.values():
        lst.sort(key=lambda r: r["address"])
    return by_name, by_sec


def format_symbols_rename_line(line: str, old_name: str, new_name: str) -> str:
    """Replace the leading symbol identifier on a ``symbols.txt`` line."""
    prefix = old_name + " = "
    if not line.startswith(prefix):
        raise ValueError(f"line does not start with {prefix!r}: {line!r}")
    return new_name + " = " + line[len(prefix):]


def format_symbols_size_line(line: str, new_size: int) -> str:
    """Replace ``size:0x...`` on a ``symbols.txt`` line so a trimmed slice doesn't split a symbol."""
    m = SIZE_RE.search(line)
    if not m:
        raise ValueError(f"no size:0x... token in symbols.txt line: {line!r}")
    old_hex = m.group(1)
    use_upper = any(c in "ABCDEF" for c in old_hex)
    new_hex = f"{new_size:X}" if use_upper else f"{new_size:x}"
    return line[: m.start(1)] + new_hex + line[m.end(1) :]


def is_standin_identifier(old_sym: str, new_sym: str) -> bool:
    """True when ``old_sym`` looks like a hand-invented C stand-in rather than a real C++ symbol."""
    if old_sym.startswith(("@", "$", "...")):
        return True
    if new_sym.startswith(("@", "lbl_eu_")) and not (
        old_sym.startswith(("__vt__", "__RTTI__")) or "__" in old_sym
    ):
        return True
    return False


def classify_exact_rename_pair(
    old_sym: str,
    new_sym: str,
    *,
    sym_by_name: dict[str, dict[str, Any]],
    decomp_syms: dict[str, dict[str, Any]],
    retail_syms: dict[str, dict[str, Any]],
    src_mentions: dict[str, list[str]],
) -> dict[str, Any]:
    """Classify one ``exact_renames`` ``(old_sym, new_sym)`` pair."""
    in_sym_new = sym_by_name.get(new_sym)
    in_sym_old = sym_by_name.get(old_sym)
    in_d = decomp_syms.get(old_sym)
    in_r = retail_syms.get(new_sym)
    same_offset = bool(
        in_d and in_r and in_d["sec"] == in_r["sec"] and in_d["value"] == in_r["value"]
    )
    if in_sym_old and not in_sym_new:
        return {"status": "STALE", "old": old_sym, "new": new_sym}
    if in_sym_new and not in_sym_old and same_offset and not old_sym.startswith(("@", "$", "...")):
        if is_standin_identifier(old_sym, new_sym):
            return {"status": "STANDIN_SRC", "old": old_sym, "new": new_sym}
        new_refs = src_mentions.get(new_sym, [])
        old_refs = src_mentions.get(old_sym, [])
        if new_refs:
            return {"status": "NEW_IN_REAL_SRC", "old": old_sym, "new": new_sym, "refs": new_refs[:6]}
        if old_sym.startswith("__RTTI__") and old_refs:
            return {"status": "RTTI_COLLISION", "old": old_sym, "new": new_sym, "refs": old_refs[:6]}
        return {
            "status": "SAFE_SYMTXT",
            "old": old_sym,
            "new": new_sym,
            "section": in_sym_new["section"],
            "address": f"0x{in_sym_new['address']:08X}",
            "old_line": in_sym_new["line"],
            "new_line": format_symbols_rename_line(in_sym_new["line"], new_sym, old_sym),
        }
    return {"status": "OTHER", "old": old_sym, "new": new_sym, "same_offset": same_offset}


def is_trimmable_pad(
    retail_bytes: bytes,
    decomp_bytes: bytes,
    slice_rec: dict[str, Any] | None,
    sec_symbols: list[dict[str, Any]],
) -> dict[str, Any]:
    """Check whether a padded retail slice's tail is pure symbol-free zero alignment padding."""
    r_sz = len(retail_bytes)
    d_sz = len(decomp_bytes)
    if slice_rec is None or r_sz <= d_sz:
        return {"trimmable": False, "r_sz": r_sz, "d_sz": d_sz}
    prefix_eq = retail_bytes[:d_sz] == decomp_bytes
    tail = retail_bytes[d_sz:]
    tail_all_zero = tail == b"\x00" * len(tail)
    t_start = slice_rec["start"] + d_sz
    t_end = slice_rec["start"] + r_sz
    tail_syms = [s["name"] for s in sec_symbols if t_start <= s["address"] < t_end]
    trimmable = prefix_eq and tail_all_zero and not tail_syms
    new_end = slice_rec["start"] + d_sz
    # Trailing symbols whose declared size extends past new_end into the zero
    # padding must also shrink in symbols.txt so dtk dol split accepts the trim.
    overlapping_sym_sizes = []
    if trimmable:
        for s in sec_symbols:
            if slice_rec["start"] <= s["address"] < new_end < s["address"] + s["size"]:
                new_sz = new_end - s["address"]
                overlapping_sym_sizes.append(
                    {
                        "name": s["name"],
                        "section": s.get("section", slice_rec["section"]),
                        "address": f"0x{s['address']:08X}",
                        "old_size": f"0x{s['size']:X}",
                        "new_size": f"0x{new_sz:X}",
                        "lineno": s.get("lineno"),
                        "old_line": s["line"],
                        "new_line": format_symbols_size_line(s["line"], new_sz),
                    }
                )
    out: dict[str, Any] = {
        "trimmable": trimmable,
        "r_sz": r_sz,
        "d_sz": d_sz,
        "prefix_eq": prefix_eq,
        "tail_all_zero": tail_all_zero,
        "tail_syms": tail_syms,
        "old_start": f"0x{slice_rec['start']:08X}",
        "old_end": f"0x{slice_rec['end']:08X}",
        "new_end": f"0x{new_end:08X}",
        "lineno": slice_rec["lineno"],
        "old_line": slice_rec["line"],
        "overlapping_sym_sizes": overlapping_sym_sizes,
    }
    if trimmable:
        out["new_line"] = format_splits_trim_line(slice_rec["line"], new_end)
    return out


# --------------------------------------------------------------- ELF inspection
def read_elf_summary(path: Path) -> tuple[dict[str, dict[str, Any]], dict[str, dict[str, Any]]]:
    """Return ``(sections, symbols)`` for a big-endian ELF32 object."""
    data = path.read_bytes()
    shoff = struct.unpack_from(">I", data, 0x20)[0]
    shentsize = struct.unpack_from(">H", data, 0x2E)[0]
    shnum = struct.unpack_from(">H", data, 0x30)[0]
    shstrndx = struct.unpack_from(">H", data, 0x32)[0]
    shstr_sh = struct.unpack_from(">IIIIIIIIII", data, shoff + shstrndx * shentsize)
    shstrtab = data[shstr_sh[4] : shstr_sh[4] + shstr_sh[5]]

    secs: dict[str, dict[str, Any]] = {}
    sec_names: dict[int, str] = {}
    symtab_hdr = strtab_hdr = None
    for i in range(shnum):
        sh = struct.unpack_from(">IIIIIIIIII", data, shoff + i * shentsize)
        end = shstrtab.index(b"\0", sh[0])
        nm = shstrtab[sh[0] : end].decode(errors="replace")
        sec_names[i] = nm
        secs[nm] = {
            "idx": i,
            "type": sh[1],
            "size": sh[5],
            "align": sh[8],
            "bytes": b"" if sh[1] == 8 else data[sh[4] : sh[4] + sh[5]],
        }
        if nm == ".symtab":
            symtab_hdr = sh
        elif nm == ".strtab":
            strtab_hdr = sh

    syms: dict[str, dict[str, Any]] = {}
    if symtab_hdr and strtab_hdr:
        strtab = data[strtab_hdr[4] : strtab_hdr[4] + strtab_hdr[5]]
        for so_off in range(symtab_hdr[4], symtab_hdr[4] + symtab_hdr[5], 16):
            st_name, st_value, st_size, st_info, _st_other, st_shndx = struct.unpack_from(
                ">IIIBBH", data, so_off
            )
            if st_name == 0:
                continue
            end = strtab.index(b"\0", st_name)
            nm = strtab[st_name:end].decode(errors="replace")
            syms[nm] = {
                "value": st_value,
                "size": st_size,
                "bind": st_info >> 4,
                "sec": sec_names.get(st_shndx, "") if st_shndx != 0 else "UNDEF",
            }
    return secs, syms


def _defaults() -> dict[str, Any]:
    out: dict[str, Any] = {}
    for f in dataclasses.fields(pp.UnitRules):
        if f.default is not dataclasses.MISSING:
            out[f.name] = f.default
        elif f.default_factory is not dataclasses.MISSING:  # type: ignore[misc]
            out[f.name] = f.default_factory()  # type: ignore[misc]
    return out


def _sha(path: Path) -> str:
    return hashlib.sha1(path.read_bytes()).hexdigest()


def _run_pp_sha(src: Path, rules: pp.UnitRules, tmpdir: str) -> str:
    dst = Path(tmpdir) / src.name
    shutil.copyfile(src, dst)
    with contextlib.redirect_stdout(io.StringIO()), contextlib.redirect_stderr(io.StringIO()):
        try:
            pp.postprocess_object(dst, rules)
        except Exception as exc:  # noqa: BLE001
            return "EXC:" + repr(exc)[:100]
    return _sha(dst)


def scan_real_source_mentions(root: Path, tokens: set[str]) -> dict[str, list[str]]:
    """Scan ``src/``, ``libs/``, ``include/`` (excluding ``*.ctx.c``) for identifier mentions."""
    found: dict[str, list[str]] = collections.defaultdict(list)
    if not tokens:
        return {}
    tok_re = re.compile(r"\b(?:" + "|".join(re.escape(t) for t in sorted(tokens)) + r")\b")
    for base in ("src", "libs", "include"):
        bdir = root / base
        if not bdir.is_dir():
            continue
        for p in bdir.rglob("*"):
            if p.name.endswith((".ctx.c", ".ctx.cpp")):
                continue
            if p.suffix not in (".c", ".cpp", ".cp", ".h", ".hpp", ".inl", ".s"):
                continue
            try:
                txt = p.read_text(errors="ignore")
            except OSError:
                continue
            for m in set(tok_re.findall(txt)):
                found[m].append(str(p.relative_to(root)))
    return dict(found)


def _resolve_od_units(key: str, root: Path, od_units: list[dict[str, Any]]) -> list[dict[str, Any]]:
    """Return every objdiff unit whose built object ``select_unit_rules`` routes to *key*."""
    base, _, scope = key.partition("#")
    if "/" in base:
        cands = [
            u for u in od_units
            if u.get("base_path") and pp.unit_path_for_rules(u["base_path"]) == base
        ]
    else:
        cands = [u for u in od_units if u.get("base_path") and Path(u["base_path"]).name == base]
    if not cands:
        return []
    if scope:
        out = []
        for u in cands:
            p = root / u["base_path"]
            if p.is_file() and any(scope in s for s in pp._all_symbols(p)):
                out.append(u)
        return out
    scoped_conds = [
        k.partition("#")[2] for k in pp.UNIT_RULES if k.partition("#")[0] == base and "#" in k
    ]
    out = []
    for u in cands:
        p = root / u["base_path"]
        if not p.is_file():
            continue
        if scoped_conds:
            syms = pp._all_symbols(p)
            if any(any(c in s for s in syms) for c in scoped_conds):
                continue
        out.append(u)
    return out or [cands[0]]


def _resolve_split_name(od_unit: dict[str, Any] | None, splits: dict[str, Any]) -> str | None:
    if not od_unit:
        return None
    uname = od_unit["name"]
    if uname.startswith("main/"):
        uname = uname[5:]
    for ext in (".cpp", ".c", ".cp", ".s"):
        if uname + ext in splits:
            return uname + ext
    for sn in splits:
        if sn.rsplit(".", 1)[0] == uname:
            return sn
    return None


def _verification_commands(key: str, unit_name: str | None, live: bool) -> list[str]:
    cmds = []
    if unit_name:
        cmds.append(f".venv/bin/python3 tools/coop/run.py data diff {unit_name}")
        cmds.append(f".venv/bin/python3 tools/coop/run.py size {unit_name}")
        cmds.append(f".venv/bin/python3 tools/coop/hexdiff.py {unit_name} --all")
    cmds.append(".venv/bin/python3 tools/check_unit_rules_frozen.py --check")
    if live:
        cmds.append(".venv/bin/python3 tools/coop/run.py link-gate")
    return cmds


# --------------------------------------------------------------- main planner
def build_plan(
    root: Path = ROOT,
    region: str = "us",
    *,
    unit_filter: set[str] | None = None,
) -> dict[str, Any]:
    """Analyze every ``UNIT_RULES`` entry and build the dry-run retirement plan."""
    splits_path = root / "config" / region / "splits.txt"
    symbols_path = root / "config" / region / "symbols.txt"
    splits, _ = parse_splits(splits_path.read_text())
    sym_by_name, sym_by_sec = parse_symbols(symbols_path.read_text())
    layout = rc.LinkerLayout.load(root, region)

    od_units = json.loads((root / "objdiff.json").read_text()).get("units", [])
    ninja_path = root / "build.ninja"
    live_objs: set[str] = set()
    if ninja_path.is_file():
        ninja = ninja_path.read_text().replace("$\n", " ")
        live_objs = {
            inp
            for _, inp in re.findall(r"build\s+(\S+\.reloc\.o):\s+link_reloc_postprocess\s+(\S+)", ninja)
        }

    # Retail .sdata2 cross-TU ownership from retail relocations (excludes MathConstants).
    ranges, _, refs, _ = so.collect(region)
    owner_by_addr: dict[int, tuple[str, str]] = {}
    for u, s, a, b in ranges:
        if s == ".sdata2":
            # Only look up referenced addresses below
            pass

    def _owner_of(addr: int) -> tuple[str | None, str | None]:
        for u, s, a, b in ranges:
            if a <= addr < b:
                return u, s
        return None, None

    shared_sdata2_units: dict[str, list[str]] = collections.defaultdict(list)
    for addr, ref_list in refs.items():
        ow, sec = _owner_of(addr)
        if sec != ".sdata2" or ow == "monolib/src/math/MathConstants.cpp":
            continue
        ref_units = {u for u, _, _ in ref_list}
        for src_u in ref_units:
            if ow != src_u or len(ref_units) > 1:
                shared_sdata2_units[src_u].append(f"0x{addr:08X}({ow or 'gap'},refs={len(ref_units)})")

    # Pre-scan real sources for exact_renames identifiers.
    er_tokens: set[str] = set()
    for rules in pp.UNIT_RULES.values():
        for old_s, new_s in rules.exact_renames:
            er_tokens.add(old_s)
            er_tokens.add(new_s)
    src_mentions = scan_real_source_mentions(root, er_tokens)

    defaults = _defaults()
    noop_entries: list[str] = []
    noop_fields: list[dict[str, Any]] = []
    class_a_entries: list[dict[str, Any]] = []
    class_a_partial_fields: list[dict[str, Any]] = []
    non_class_a: dict[str, dict[str, Any]] = {}

    class_counts: collections.Counter[str] = collections.Counter()
    class_live_counts: collections.Counter[str] = collections.Counter()
    subclass_counts: collections.Counter[str] = collections.Counter()
    field_by_class: dict[str, collections.Counter[str]] = collections.defaultdict(collections.Counter)

    keys = sorted(pp.UNIT_RULES)
    if unit_filter:
        keys = [k for k in keys if k in unit_filter]

    with tempfile.TemporaryDirectory(prefix="retire-rules-") as tmpdir:
        for key in keys:
            rules = pp.UNIT_RULES[key]
            fields = sorted(
                f.name for f in dataclasses.fields(rules) if getattr(rules, f.name) != defaults[f.name]
            )
            fset = set(fields)
            matched_units = _resolve_od_units(key, root, od_units)
            od_unit = matched_units[0] if matched_units else None
            split_name = _resolve_split_name(od_unit, splits)
            retail_p = root / od_unit["target_path"] if (od_unit and od_unit.get("target_path")) else None
            decomp_p = root / od_unit["base_path"] if (od_unit and od_unit.get("base_path")) else None
            live = any(u.get("base_path") in live_objs for u in matched_units)

            # Byte-level no-op check across ALL built objects routed to this key
            # (mirrors tools/coop/census_unit_rules.py across same-basename twins).
            entry_noop_fields: list[str] = []
            entry_full_noop = False
            matched_decomp_paths = [
                root / u["base_path"]
                for u in matched_units
                if u.get("base_path") and (root / u["base_path"]).is_file()
            ]
            if matched_decomp_paths:
                entry_full_noop = True
                field_noop_map = {fn: True for fn in fields}
                for dp_i in matched_decomp_paths:
                    orig_sha = _sha(dp_i)
                    full_sha = _run_pp_sha(dp_i, rules, tmpdir)
                    entry_full_noop &= full_sha == orig_sha
                    for fn in fields:
                        alt = dataclasses.replace(rules, **{fn: defaults[fn]})
                        field_noop_map[fn] &= _run_pp_sha(dp_i, alt, tmpdir) == full_sha
                if entry_full_noop:
                    noop_entries.append(key)
                else:
                    for fn in sorted(f for f, is_no in field_noop_map.items() if is_no):
                        entry_noop_fields.append(fn)
                        noop_fields.append({"key": key, "field": fn})

            # ELF + gate diagnostics (require ALL matched twins to pass lv_dm for Class A).
            r_secs, r_syms = (
                read_elf_summary(retail_p) if retail_p and retail_p.is_file() else ({}, {})
            )
            d_secs, d_syms = (
                read_elf_summary(decomp_p) if decomp_p and decomp_p.is_file() else ({}, {})
            )

            raw_dm = lv_dm = lv_strict = text_ok_lv = None
            lv_strict_fails: list[tuple[str, str]] = []
            if matched_units:
                all_raw = []
                all_lv = []
                all_lvs = []
                all_txt = []
                for mu in matched_units:
                    rp_i = root / mu["target_path"] if mu.get("target_path") else None
                    dp_i = root / mu["base_path"] if mu.get("base_path") else None
                    if not (rp_i and dp_i and rp_i.is_file() and dp_i.is_file()):
                        continue
                    r_raw = dm.check_data_sections(rp_i, dp_i, strict_relocs=False, layout=layout)
                    lv = wd.linked_view(dp_i, root, region, mu["name"], retail_object=rp_i)
                    r_lv = dm.check_data_sections(rp_i, lv.path, strict_relocs=False, layout=layout)
                    r_lvs = dm.check_data_sections(rp_i, lv.path, strict_relocs=True, layout=layout)
                    all_raw.append(r_raw.ok)
                    all_lv.append(r_lv.ok)
                    all_lvs.append(r_lvs.ok)
                    lv_strict_fails.extend((s.name, s.detail) for s in r_lvs.sections if not s.ok)
                    r_secs_i, _ = read_elf_summary(rp_i)
                    lv_secs_i, _ = read_elf_summary(lv.path)
                    all_txt.append(
                        lv_secs_i.get(".text", {}).get("size", 0)
                        <= r_secs_i.get(".text", {}).get("size", 0)
                    )
                if all_lv:
                    raw_dm = all(all_raw)
                    lv_dm = all(all_lv)
                    lv_strict = all(all_lvs)
                    text_ok_lv = all(all_txt)

            # Inspect exact_renames
            er_info = [
                classify_exact_rename_pair(
                    old_s,
                    new_s,
                    sym_by_name=sym_by_name,
                    decomp_syms=d_syms,
                    retail_syms=r_syms,
                    src_mentions=src_mentions,
                )
                for old_s, new_s in rules.exact_renames
            ]
            er_statuses = {x["status"] for x in er_info}
            er_all_stale = bool(er_info) and er_statuses == {"STALE"}
            er_all_safe_or_stale = bool(er_info) and er_statuses <= {"SAFE_SYMTXT", "STALE"}
            er_has_safe = "SAFE_SYMTXT" in er_statuses

            # Inspect pad_* fields
            pad_items: list[tuple[str, int]] = list(rules.pad_data_section)
            if rules.pad_sdata2_size is not None:
                pad_items.append((".sdata2", rules.pad_sdata2_size))
            if rules.pad_text_size is not None:
                pad_items.append((".text", rules.pad_text_size))
            pad_checks = []
            for sec, _tgt in pad_items:
                sl = splits.get(split_name, {}).get(sec) if split_name else None
                pc = is_trimmable_pad(
                    r_secs.get(sec, {}).get("bytes", b""),
                    d_secs.get(sec, {}).get("bytes", b""),
                    sl,
                    sym_by_sec.get(sec, []),
                )
                pc["section"] = sec
                pad_checks.append(pc)
            all_pads_trimmable = bool(pad_checks) and all(p["trimmable"] for p in pad_checks)

            r_s2 = r_secs.get(".sdata2", {}).get("size", 0)
            d_s2 = d_secs.get(".sdata2", {}).get("size", 0)
            benign_text_only_strict = all(
                "sec', '.text'" in detail for _, detail in lv_strict_fails
            )

            # Classify entry into A / B / C / D / E
            cls = sub = reason = ""
            symbols_edits: list[dict[str, Any]] = []
            splits_edits: list[dict[str, Any]] = []

            def _add_safe_sym_edits() -> None:
                for x in er_info:
                    if x["status"] == "SAFE_SYMTXT":
                        symbols_edits.append(
                            {
                                "regions": ["us", "eu", "jp"],
                                "old_name": x["new"],
                                "new_name": x["old"],
                                "section": x["section"],
                                "address": x["address"],
                                "old_line": x["old_line"],
                                "new_line": x["new_line"],
                                "rename_syms_arg": f"{x['new']}={x['old']}",
                            }
                        )

            def _add_trim_splits_edits() -> None:
                for p in pad_checks:
                    if p["trimmable"]:
                        splits_edits.append(
                            {
                                "region": region,
                                "unit": split_name,
                                "section": p["section"],
                                "lineno": p["lineno"],
                                "old_start": p["old_start"],
                                "old_end": p["old_end"],
                                "new_end": p["new_end"],
                                "old_line": p["old_line"],
                                "new_line": p["new_line"],
                                "symbols_size_edits": p["overlapping_sym_sizes"],
                            }
                        )

            if od_unit is None:
                cls, sub = "A", "A1_orphan_tu"
                reason = "TU already merged and removed from configure.py/splits.txt; delete entry."
            elif entry_full_noop:
                cls, sub = "A", "A1_byte_noop"
                reason = "postprocess_object produces a byte-identical object; delete entry."
            elif fset <= {"pad_data_section", "pad_sdata2_size", "pad_text_size"} and all_pads_trimmable and lv_dm and lv_strict:
                cls, sub = "A", "A3_splits_trim"
                reason = "Retail slice includes pure zero linker-alignment tail padding; trim end in splits.txt and delete entry."
                _add_trim_splits_edits()
            elif fset == {"exact_renames"} and er_all_stale:
                cls, sub = "A", "A1_stale_exact_rename"
                reason = "All target placeholder names were already renamed in symbols.txt; delete stale entry."
            elif fset == {"exact_renames"} and er_all_safe_or_stale and er_has_safe:
                cls, sub = "A", "A2_symbols_rename"
                reason = "Compiler emits real C++ symbols at exact retail offsets with zero real-source refs to placeholders; rename in config/*/symbols.txt and delete entry."
                _add_safe_sym_edits()
            elif (
                lv_dm
                and lv_strict
                and fset
                <= {
                    "pool_patterns",
                    "extern_data_sections",
                    "data_pool_patterns",
                    "retarget_relocs",
                    "repack_after_drop",
                    "pad_data_section",
                    "exact_renames",
                    "set_data_align",
                }
                and (not er_info or er_all_safe_or_stale)
            ):
                if fset == {"set_data_align"}:
                    if key == "adx_tlk.o":
                        cls, sub = "A", "A1_stale_align"
                        reason = "Retail .bss is already 8-aligned (0x805E4EF0); set_data_align(4) is stale/wrong; delete entry."
                    elif key == "CScnFilter.o":
                        cls, sub = "A", "A1_superseded_weak_dedup"
                        reason = "weak_dedup excludes weak __RTTI__10CScnFilter + local @76 leaving .rodata empty; delete entry."
                    else:
                        cls, sub = "B", "B_align_gate_lcf"
                        reason = "File-backed section starts at 4 mod 8 while MWCC emits sh_addralign=8; verify link address and retire."
                elif fset == {"repack_after_drop"}:
                    cls, sub = "A", "A1_superseded_weak_dedup"
                    reason = "weak_dedup (PLAN §17.8) dead-strips unreferenced weak LinkList dtors; linked_view matches retail."
                elif key in (
                    "g3d_scnobj.o",
                    "CDrawGX.o",
                    "g3d_resanmamblight.o",
                    "g3d_resanmlight.o",
                    "math_arithmetic.o",
                ):
                    cls, sub = "A", "A1_superseded_splits_or_weak_dedup"
                    reason = "Unit already owns its retail slice and raw/linked_view passes data_match (strict) + text budget; delete entry."
                elif fset <= {"data_pool_patterns"}:
                    cls, sub = "A", "A1_superseded_local_pool"
                    reason = "Unit already owns its local .data/.rodata pool and passes data_match (strict); local @N rename unnecessary."
                else:
                    cls, sub = "A", "A1_superseded_self_owned_pool"
                    reason = "Unit already owns its slice and raw/linked_view passes data_match (strict); pool_patterns/EDS/stale-ER obsolete."
                    _add_safe_sym_edits()
            elif key in ("HBMAnmController.o", "lyt_textBox.o", "lyt_picture.o") and lv_dm:
                cls, sub = "A", "A1_superseded_weak_dedup_rtti"
                reason = "Retail symbols.txt already names the weak base RTTI; mwldeppc and weak_dedup deduplicate natively."
            elif (
                lv_dm
                and benign_text_only_strict
                and fset <= {"pool_patterns", "extern_data_sections", "data_pool_patterns", "exact_renames", "drop_data_range"}
                and (not er_info or er_all_safe_or_stale)
                and (not rules.drop_data_range or "drop_data_range" in entry_noop_fields)
                and (not rules.pool_patterns or (r_s2 >= d_s2 and r_s2 > 0))
            ):
                if er_has_safe:
                    cls, sub = "A", "A2_symbols_rename_plus_retire"
                    reason = "Unit owns its slice and linked_view matches retail bytes; rename placeholder symbols in config/*/symbols.txt and retire entry."
                    _add_safe_sym_edits()
                else:
                    cls, sub = "A", "A1_superseded_self_owned_data"
                    reason = "Unit owns its slice and linked_view matches retail bytes (strict reloc diff is only NonMatching .text func offsets); delete entry."
            elif fset == {"set_data_align"}:
                cls, sub = "B", "B_align_gate_lcf"
                secs = [sec for sec, _ in rules.set_data_align]
                reason = f"MWCC emits sh_addralign=8 on {secs} while retail slice starts at 4 mod 8; fix NOBITS align check in data_match.py / LCF packing."
            elif key == "CChildListNode.o":
                cls, sub = "B", "B_rtti_off_flag_plus_sym"
                reason = "configure.py passes extra_cflags=['-RTTI off'] suppressing the vtable RTTI slot (inject_relocs); drop -RTTI off and rename lbl_eu_8056BBB0."
            elif key in CROSS_TU_KEYS:
                cls = "D"
                sub, reason = CROSS_TU_KEYS[key]
            elif split_name and shared_sdata2_units.get(split_name):
                cls, sub = "D", "D_oversplit_tu_or_shared_const"
                sample = ", ".join(shared_sdata2_units[split_name][:3])
                reason = f"Retail .text references foreign/shared .sdata2 labels ({sample}); needs adjacent-TU merge or shared extern const."
            else:
                cls = "C"
                if fset & {"addend_sets", "addend_patches"}:
                    sub = "C_switch_addend_text_len"
                    reason = "Switch jumptable case-label addends drift from unmatched function length in this TU."
                elif fset & {"swap_data_blocks", "swap_sdata2_leading_f32_pair"}:
                    sub = "C_data_or_pool_order"
                    reason = "Declaration or float-literal first-use order differs from retail in this TU."
                elif "trim_sdata2_size" in fset:
                    sub = "C_extra_pooled_const"
                    reason = "MWCC pools an extra unused constant in .sdata2 not present in retail."
                elif key == "lyt_window.o":
                    sub = "C_text_size_and_weak_rtti"
                    reason = "linked_view .text is 4B over retail (0x2634 vs 0x2630) hidden by repack_after_drop=16."
                elif fset & {
                    "drop_data_tail",
                    "drop_data_range",
                    "drop_nobits_range",
                    "zero_nobits",
                    "zero_data_range",
                    "drop_text_symbols_as_undef",
                }:
                    sub = "C_tu_data_layout_or_rtti"
                    reason = "Extra/misaligned data, hand-built vtable/RTTI, or un-reconstructed layout in this TU."
                elif "inject_relocs" in fset:
                    sub = "C_missing_vtable_relocs"
                    reason = "Hand-built/incomplete vtable missing function/RTTI relocs in this TU."
                elif "add_symbols" in fset:
                    sub = "C_blob_data_typing"
                    reason = "Untyped blob data needing named subobject definitions in this TU."
                elif fset & {"exact_renames", "prefix_renames"}:
                    sub = "C_src_naming_or_sig"
                    reason = "Stand-in C symbol names, wrong parameter signature, or local static naming in this TU."
                elif "extern_data_sections" in fset:
                    sub = "C_tu_extern_data_and_pool"
                    reason = "TU emits incomplete/wrong data or uses extern lbl_eu_* instead of literals/real definitions."
                elif fset & {"pool_patterns", "data_pool_patterns"}:
                    sub = "C_tu_partial_pool"
                    reason = "TU owns its slice but source still uses extern lbl_eu_* or unmatched code, leaving local pool incomplete."
                else:
                    cls, sub = "E", "E_unknown"
                    reason = f"Unclassified field set: {fields}"

            class_counts[cls] += 1
            if live:
                class_live_counts[cls] += 1
            subclass_counts[f"{cls}/{sub}"] += 1
            for fn in fields:
                field_by_class[fn][cls] += 1

            if cls == "A":
                class_a_entries.append(
                    {
                        "key": key,
                        "unit": od_unit["name"] if od_unit else None,
                        "split_name": split_name,
                        "live": live,
                        "subclass": sub,
                        "fields": fields,
                        "reason": reason,
                        "symbols_edits": symbols_edits,
                        "splits_edits": splits_edits,
                        "unit_rules_edit": {
                            "action": "delete_entry",
                            "key": key,
                            "fields": fields,
                        },
                        "verification": {
                            "live_in_ninja": live,
                            "raw_dm": raw_dm,
                            "lv_dm": lv_dm,
                            "lv_strict": lv_strict,
                            "text_ok_lv": text_ok_lv,
                            "commands": _verification_commands(
                                key, od_unit["name"] if od_unit else None, live
                            ),
                        },
                    }
                )
            else:
                non_class_a[key] = {
                    "class": cls,
                    "subclass": sub,
                    "live": live,
                    "unit": od_unit["name"] if od_unit else None,
                    "split_name": split_name,
                    "fields": fields,
                    "reason": reason,
                }
                # Emit safe Class-A partial field retirements on mixed B/C/D entries!
                partial_sym_edits = []
                partial_split_edits = []
                retirable_fields = list(entry_noop_fields)
                if er_all_stale:
                    if "exact_renames" not in retirable_fields:
                        retirable_fields.append("exact_renames")
                elif er_all_safe_or_stale and er_has_safe:
                    if "exact_renames" not in retirable_fields:
                        retirable_fields.append("exact_renames")
                    for x in er_info:
                        if x["status"] == "SAFE_SYMTXT":
                            partial_sym_edits.append(
                                {
                                    "regions": ["us", "eu", "jp"],
                                    "old_name": x["new"],
                                    "new_name": x["old"],
                                    "section": x["section"],
                                    "address": x["address"],
                                    "old_line": x["old_line"],
                                    "new_line": x["new_line"],
                                    "rename_syms_arg": f"{x['new']}={x['old']}",
                                }
                            )
                if all_pads_trimmable and "pad_data_section" in fset:
                    if "pad_data_section" not in retirable_fields:
                        retirable_fields.append("pad_data_section")
                    for p in pad_checks:
                        if p["trimmable"]:
                            partial_split_edits.append(
                                {
                                    "region": region,
                                    "unit": split_name,
                                    "section": p["section"],
                                    "lineno": p["lineno"],
                                    "old_start": p["old_start"],
                                    "old_end": p["old_end"],
                                    "new_end": p["new_end"],
                                    "old_line": p["old_line"],
                                    "new_line": p["new_line"],
                                    "symbols_size_edits": p["overlapping_sym_sizes"],
                                }
                            )
                if retirable_fields:
                    class_a_partial_fields.append(
                        {
                            "key": key,
                            "parent_class": cls,
                            "unit": od_unit["name"] if od_unit else None,
                            "split_name": split_name,
                            "live": live,
                            "retire_fields": sorted(set(retirable_fields)),
                            "remaining_fields": sorted(fset - set(retirable_fields)),
                            "symbols_edits": partial_sym_edits,
                            "splits_edits": partial_split_edits,
                            "unit_rules_edit": {
                                "action": "delete_fields",
                                "key": key,
                                "fields": sorted(set(retirable_fields)),
                            },
                        }
                    )

    # Order Class-A entries safely: latent before live, simplest first.
    order_rank = {
        "A1_orphan_tu": 0,
        "A1_byte_noop": 1,
        "A1_stale_align": 2,
        "A1_stale_exact_rename": 3,
        "A1_superseded_empty_sdata2": 4,
        "A1_superseded_local_pool": 5,
        "A1_superseded_self_owned_pool": 6,
        "A1_superseded_self_owned_data": 7,
        "A1_superseded_splits_or_weak_dedup": 8,
        "A1_superseded_weak_dedup": 9,
        "A1_superseded_weak_dedup_rtti": 10,
        "A2_symbols_rename": 11,
        "A2_symbols_rename_plus_retire": 12,
        "A3_splits_trim": 13,
    }
    class_a_entries.sort(key=lambda e: (e["live"], order_rank.get(e["subclass"], 99), e["key"]))

    return {
        "schema": SCHEMA,
        "dry_run": True,
        "region": region,
        "summary": {
            "total_unit_rules": len(keys),
            "live_in_ninja": sum(class_live_counts.values()),
            "class_counts": {c: class_counts.get(c, 0) for c in ("A", "B", "C", "D", "E")},
            "class_live_counts": {c: class_live_counts.get(c, 0) for c in ("A", "B", "C", "D", "E")},
            "subclass_counts": dict(sorted(subclass_counts.items())),
            "field_counts_by_class": {
                fn: {c: ctr.get(c, 0) for c in ("A", "B", "C", "D", "E") if ctr.get(c, 0)}
                for fn, ctr in sorted(field_by_class.items(), key=lambda kv: -sum(kv[1].values()))
            },
            "byte_noop_entries": sorted(noop_entries),
            "byte_noop_fields": noop_fields,
            "class_a_entry_count": len(class_a_entries),
            "class_a_partial_field_entry_count": len(class_a_partial_fields),
            "other_scripts": {
                "tools/postprocess_mtrand_object.py": {
                    "class": "B",
                    "affected_units": 0,
                    "wiring": "None (dead backward-compatible wrapper around postprocess_reloc_names.postprocess_object).",
                    "action": "Delete script.",
                },
                "tools/postprocess_notesplit.py": {
                    "class": "B",
                    "affected_units": 1174,
                    "wiring": "Tooling-only (tools/coop/run.py, tools/coop/hexdiff.py, tools/coop/probe.py); NOT in configure.py, tools/project.py, or build.ninja.",
                    "action": "Remove 3 tool call sites (objdiff-cli already reports matched_data_percent=100.0 without .note.split) and delete script.",
                },
            },
        },
        "class_a_entries": class_a_entries,
        "class_a_partial_fields": class_a_partial_fields,
        "non_class_a": non_class_a,
    }


def print_summary(plan: dict[str, Any]) -> None:
    s = plan["summary"]
    print(f"UNIT_RULES total={s['total_unit_rules']} live_in_ninja={s['live_in_ninja']}")
    print("By class:", s["class_counts"], "live:", s["class_live_counts"])
    print("Byte-identical no-op entries:", s["byte_noop_entries"])
    print("Byte-identical no-op fields:", s["byte_noop_fields"])
    print(
        f"Class-A full-entry retirements: {s['class_a_entry_count']} "
        f"(symbols_edits={sum(len(e['symbols_edits']) for e in plan['class_a_entries'])}, "
        f"splits_edits={sum(len(e['splits_edits']) for e in plan['class_a_entries'])})"
    )
    print(
        f"Class-A partial-field retirements on B/C/D entries: {s['class_a_partial_field_entry_count']} "
        f"(symbols_edits={sum(len(e['symbols_edits']) for e in plan['class_a_partial_fields'])}, "
        f"splits_edits={sum(len(e['splits_edits']) for e in plan['class_a_partial_fields'])})"
    )
    print("\nSubclasses:")
    for sc, cnt in s["subclass_counts"].items():
        print(f"  {sc:46s}: {cnt:3d}")


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT, help="Output plan JSON path")
    ap.add_argument("--region", default="us", help="Target region (default: us)")
    ap.add_argument("--unit", action="append", default=[], help="Restrict to specific UNIT_RULES key(s)")
    ap.add_argument("--summary", action="store_true", help="Print compact summary to stdout")
    args = ap.parse_args(argv)

    plan = build_plan(ROOT, args.region, unit_filter=set(args.unit) if args.unit else None)
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(json.dumps(plan, indent=2) + "\n")
    if args.summary:
        print_summary(plan)
    print(f"wrote {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
