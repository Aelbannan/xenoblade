#!/usr/bin/env python3
"""Generate docs/evidence/rtti/rtti_plan.json for an orchestrated ``rtti-real`` wave.

Uses dry-run ``tools/coop/rename_from_jp.py`` data (class (b)
``agent_task_candidates_by_unit`` plus ``rtti_typestr`` candidates from
``renames``), ``configure.py`` (``-RTTI off`` flags), ``data_vtables.hpp``,
``tools/coop/land/bans.py`` (``ban:hand_vtable``, ``ban:byte_blob``), compiled
objects under ``build/us/src/*.o``, and ``build/us/report.json``.

Outputs the same TU-wide plan schema consumed by ``wave select --pool plan``
and ``wave prep`` (matching ``docs/evidence/floatpool/poolflip_plan.json`` with
``skip_matched: false`` and per-task ``plan_acceptance``).  Units whose class
is defined in a hub header shared by more than 3 TUs are excluded from
``functions`` and recorded in ``hub_units`` for Opus design passes.

Usage:
    .venv/bin/python3 tools/coop/gen_rtti_plan.py [--out PATH] [--root DIR]
"""
from __future__ import annotations

import argparse
import ast
import json
import re
import shlex
import struct
import sys
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import rename_from_jp as rfj  # noqa: E402
from tools.coop.land import bans, pack  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402
from tools.coop.lib.mwcc_demangle import DemangleError, _Parser  # noqa: E402

OUT_PATH = ROOT / "docs" / "evidence" / "rtti" / "rtti_plan.json"

TARGET_KINDS = frozenset({"vtable", "rtti", "rtti_hierarchy", "rtti_typestr", "local_static"})
HUB_TU_THRESHOLD = 3

PLAN_TITLE = "Plan diagnosis (real class / compiler-emitted vtable & RTTI)"
PLAN_RULE = (
    "Declare the real class (virtual dtor/functions, correct base access, e.g. private IWorkEvent "
    "where retail RTTI shows `{name, 0}` with no base list — see `docs/design/hub_batch1.md` "
    "Q8.3-Q8.5: CPackItem, CWorkRoot, CProcRoot) so MWCC emits the vtable/RTTI itself; "
    "delete hand-written vtable/RTTI arrays (`ban:hand_vtable`, `ban:byte_blob`), `data_vtables.hpp` "
    "include/externs, `__declspec(novtable)`, and raw `lbl_` vptr stores/externs; "
    "remove `-RTTI off` for the TU in `configure.py` where present (orchestrator prestep); "
    "do NOT edit `config/` (including `config/{us,eu}/symbols.txt`) — write the `old=new` "
    "rename list (one per line) to `/tmp/xb/plans/<task>.renames` (the land gate applies them "
    "to `config/{us,eu}/symbols.txt`) and verify locally with "
    "`hexdiff.py <unit> --all --pair-alias OLD=NEW ...`; "
    "gate: no lost ✓, data bytes not reduced (linked-view data diff MATCH where it was), link-gate OK. "
    "Honest source only (PLAN.md §17)."
)

REFERENCE_SHAPES = [
    "docs/design/hub_batch1.md Q8.3 (CPackItem): private base `class CPackItem : IWorkEvent` reproduces `{name, 0}` RTTI without a base list",
    "docs/design/hub_batch1.md Q8.4 (CWorkRoot): delete hand RTTI/type-name/base-list objects and `data_vtables.hpp` include, remove `-RTTI off`, use real `reslist.hpp`",
    "docs/design/hub_batch1.md Q8.5 (CProcRoot): real `class CProcRoot : public CWorkThread`, drop `__declspec(novtable)` / hand tables / pre-mangled ctor call / raw vptr store, remove `-RTTI off`",
]

_INC_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
_CLS_DEF_RE = re.compile(
    r"(?m)^[ \t]*(?:class|struct)\s+(?:__declspec\s*\([^)]*\)\s*)?([A-Za-z_]\w*)\b(?![ \t]*;)[^{;]*\{"
)
_DATA_VTABLES_SYM_RE = re.compile(
    r'\bextern\s+"C"\s+[^;]+\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]|\([^)]*\))?\s*;'
)
_KNOWN_NAMESPACES = frozenset(
    {
        "cf",
        "ml",
        "UI",
        "nw4r",
        "ut",
        "g3d",
        "lyt",
        "snd",
        "math",
        "db",
        "detail",
        "LOD",
        "mpfsys",
        "mtl",
        "std",
        "homebutton",
        "gui",
        "nw4hbm",
    }
)
_HDR_EXTS = (".h", ".hpp")
_TU_EXTS = (".c", ".cpp", ".cp")


# --------------------------------------------------------------------------- demangling
def demangle_vtable_or_rtti(symbol: str) -> str | None:
    """Demangle an MWCC ``__vt__`` / ``__RTTI__`` / ``__ti__`` symbol to a class name."""
    for pref in ("__vt__", "__RTTI__", "__ti__"):
        if symbol.startswith(pref):
            tail = symbol[len(pref) :]
            if not tail:
                return None
            try:
                p = _Parser(tail)
                parts = list(p.read_qualified_name())
                # Tolerate minor JP hand-mangling length typos (e.g. ``5CfResImpl``, ``4CScnItem``).
                if not p.eof():
                    rem = tail[p.pos :]
                    if re.fullmatch(r"[A-Za-z0-9_]+", rem):
                        parts[-1] += rem
                    else:
                        return tail
                return "::".join(parts)
            except DemangleError:
                return tail
    return None


def _canon_class_key(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9]+", "_", name).strip("_")


def build_jp_class_index(root: Path) -> dict[str, str]:
    """Index all ``__vt__`` / ``__RTTI__`` / ``__ti__`` JP symbols for stem lookup."""
    index: dict[str, str] = {}
    jp_path = root / "config" / "jp" / "symbols.txt"
    for sym in rfj.parse_symbols(jp_path):
        if sym.name.startswith(("__vt__", "__RTTI__", "__ti__")):
            cls = demangle_vtable_or_rtti(sym.name)
            if cls:
                index[_canon_class_key(cls)] = cls
                stripped = cls.replace("*", "").replace("const ", "")
                index[_canon_class_key(stripped)] = cls
    return index


def _fallback_demangle_stem(stem: str) -> str:
    """Best-effort class name from a ``*_hierarchy`` / ``*_typestr`` stem when absent from JP index."""
    m = re.match(r"^_unnamed_([A-Za-z0-9_]+_cpp)_(.+)$", stem)
    if m:
        return f"@unnamed@{m.group(1)}@::{m.group(2)}"
    for ns in ("nw4r_ut_", "nw4r_g3d_", "nw4r_lyt_", "nw4r_snd_", "cf_", "UI_", "ml_", "LOD_", "mpfsys_"):
        if stem.startswith(ns):
            prefix = ns.rstrip("_").replace("_", "::")
            return f"{prefix}::{stem[len(ns):]}"
    return stem


def demangle_jp_class(
    new_name: str,
    kind: str,
    jp_class_index: dict[str, str],
) -> str | None:
    """Return the demangled C++ class name for a JP vtable/RTTI/hierarchy/typestr symbol."""
    if kind in ("vtable", "rtti"):
        return demangle_vtable_or_rtti(new_name)
    if kind == "rtti_hierarchy":
        stem = new_name.removesuffix("_hierarchy")
        return jp_class_index.get(_canon_class_key(stem)) or _fallback_demangle_stem(stem)
    if kind == "rtti_typestr":
        stem = new_name.removesuffix("_typestr")
        return jp_class_index.get(_canon_class_key(stem)) or _fallback_demangle_stem(stem)
    return None


def outer_class_name(cls: str) -> str | None:
    """Return the outermost non-namespace, non-template, non-unnamed class identifier."""
    if not cls or "<" in cls or "@unnamed@" in cls:
        return None
    parts = [p for p in cls.split("::") if p]
    while parts and (parts[0] in _KNOWN_NAMESPACES or parts[0].startswith("@unnamed@")):
        parts.pop(0)
    return parts[0] if parts else None


# --------------------------------------------------------------------------- repo scanners
def parse_rtti_off_units(root: Path) -> set[str]:
    """Return the set of ``configure.py`` ``Object(..., extra_cflags=[...])`` paths with ``-RTTI off``."""
    cfg_path = root / "configure.py"
    if not cfg_path.is_file():
        return set()
    src = cfg_path.read_text(encoding="utf-8", errors="replace")
    try:
        tree = ast.parse(src)
    except SyntaxError:
        return set()
    out: set[str] = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Call) and isinstance(node.func, ast.Name) and node.func.id == "Object":
            if len(node.args) >= 2 and isinstance(node.args[1], ast.Constant) and isinstance(node.args[1].value, str):
                obj_path = node.args[1].value
                for kw in node.keywords:
                    if kw.arg == "extra_cflags":
                        seg = ast.get_source_segment(src, kw.value) or ""
                        if "-RTTI off" in seg:
                            out.add(obj_path)
    return out


def parse_data_vtables_externs(root: Path) -> set[str]:
    """Return all ``extern "C"`` symbol names declared in ``monolib/data_vtables.hpp``."""
    p = root / "libs" / "monolib" / "include" / "monolib" / "data_vtables.hpp"
    if not p.is_file():
        return set()
    txt = p.read_text(encoding="utf-8", errors="replace")
    masked = bans._COMMENT.sub(" ", txt)
    return set(_DATA_VTABLES_SYM_RE.findall(masked))


def scan_headers(root: Path) -> tuple[dict[str, int], dict[str, list[tuple[str, int]]]]:
    """Compute exact Path-resolved transitive TU includer counts and class definition map.

    Resolves both include-root-relative paths (``kyoshin/Foo.hpp``) and repo-root-relative
    paths (``libs/monolib/src/scn/CScnItemModel.hpp``) so hub headers are never missed.

    Returns ``(hdr_tu_counts, class_hdr_defs)`` where:
      - ``hdr_tu_counts`` maps repo-relative header path -> distinct TU includer count;
      - ``class_hdr_defs`` maps bare class/struct name -> ``[(hdr_rel, tu_count), ...]``.
    """
    r = root.resolve()
    inc_roots: list[Path] = []
    for cand in (r / "include", r / "src"):
        if cand.is_dir():
            inc_roots.append(cand)
    libs = r / "libs"
    if libs.is_dir():
        for lib in sorted(libs.iterdir()):
            if lib.is_dir():
                for sub in ("include", "src"):
                    if (lib / sub).is_dir():
                        inc_roots.append(lib / sub)

    hdr_by_key: dict[str, Path] = {}
    hdr_paths: list[Path] = []
    seen_rp: set[Path] = set()
    for base in inc_roots:
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name or p.suffix.lower() not in _HDR_EXTS:
                continue
            rp = p.resolve()
            if rp not in seen_rp:
                seen_rp.add(rp)
                hdr_paths.append(rp)
            hdr_by_key.setdefault(rp.relative_to(base.resolve()).as_posix(), rp)
            hdr_by_key.setdefault(rp.relative_to(r).as_posix(), rp)

    def _resolve(inc: str, cur_dir: Path) -> Path | None:
        cand = cur_dir / inc
        if cand.is_file():
            return cand.resolve()
        return hdr_by_key.get(inc)

    hdr_texts: dict[Path, str] = {}
    edges: dict[Path, list[Path]] = {}
    for rp in hdr_paths:
        txt = rp.read_text(encoding="utf-8", errors="replace")
        hdr_texts[rp] = txt
        edges[rp] = [tgt for m in _INC_RE.finditer(txt) if (tgt := _resolve(m.group(1), rp.parent))]

    closure_cache: dict[Path, frozenset[Path]] = {}

    def _closure(rp: Path) -> frozenset[Path]:
        if rp in closure_cache:
            return closure_cache[rp]
        seen: set[Path] = set()
        stack = [rp]
        while stack:
            cur = stack.pop()
            if cur in seen:
                continue
            seen.add(cur)
            for nxt in edges.get(cur, ()):
                if nxt not in seen:
                    stack.append(nxt)
        res = frozenset(seen)
        closure_cache[rp] = res
        return res

    tu_counts: Counter[str] = Counter()
    for sub in ("src", "libs"):
        base = r / sub
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or ".ctx." in p.name or p.suffix.lower() not in _TU_EXTS:
                continue
            txt = p.read_text(encoding="utf-8", errors="replace")
            included: set[Path] = set()
            for m in _INC_RE.finditer(txt):
                tgt = _resolve(m.group(1), p.parent)
                if tgt is not None:
                    included.update(_closure(tgt))
            for h in included:
                tu_counts[h.relative_to(r).as_posix()] += 1

    hdr_tu_counts = dict(tu_counts)
    class_hdr_defs: dict[str, list[tuple[str, int]]] = defaultdict(list)
    for rp in hdr_paths:
        rel = rp.relative_to(r).as_posix()
        cnt = hdr_tu_counts.get(rel, 0)
        masked = bans.mask(hdr_texts[rp])
        for m in _CLS_DEF_RE.finditer(masked):
            class_hdr_defs[m.group(1)].append((rel, cnt))

    return hdr_tu_counts, dict(class_hdr_defs)


def elf_defined_symbols(obj_path: Path) -> set[str]:
    """Read defined ELF32-BE symbol names from a compiled PPC ``.o`` without external tools."""
    if not obj_path.is_file():
        return set()
    data = obj_path.read_bytes()
    if len(data) < 52 or data[:4] != b"\x7fELF":
        return set()
    (e_shoff,) = struct.unpack_from(">I", data, 32)
    e_shentsize, e_shnum, _ = struct.unpack_from(">HHH", data, 46)
    if e_shoff == 0 or e_shentsize < 40 or e_shoff + e_shnum * e_shentsize > len(data):
        return set()
    shdrs = [
        struct.unpack_from(">IIIIIIIIII", data, e_shoff + i * e_shentsize)
        for i in range(e_shnum)
    ]
    out: set[str] = set()
    for sh in shdrs:
        sh_type, sh_offset, sh_size, sh_link, sh_entsize = sh[1], sh[4], sh[5], sh[6], sh[9]
        if sh_type != 2 or sh_entsize < 16 or sh_link >= len(shdrs):
            continue
        str_sh = shdrs[sh_link]
        strtab = data[str_sh[4] : str_sh[4] + str_sh[5]]
        for off in range(0, sh_size, sh_entsize):
            if sh_offset + off + 16 > len(data):
                break
            st_name, _val, _sz, _info, _other, st_shndx = struct.unpack_from(
                ">IIIBBH", data, sh_offset + off
            )
            if st_shndx != 0 and st_name and st_name < len(strtab):
                end = strtab.find(b"\x00", st_name)
                if end == -1:
                    end = len(strtab)
                out.add(strtab[st_name:end].decode("latin1"))
    return out


def _load_report_units(root: Path) -> dict[str, dict[str, Any]]:
    p = root / "build" / "us" / "report.json"
    if not p.is_file():
        return {}
    data = json.loads(p.read_text(encoding="utf-8"))
    return {u["name"]: u for u in data.get("units", []) if u.get("name")}


def _pick_representative_symbol(
    unit_key: str,
    classes: list[str],
    report_units: dict[str, dict[str, Any]],
) -> tuple[str, int, float]:
    """Pick a representative function symbol in *unit_key* (``main/...``) for ``wave select``/``pack``.

    Prefers a constructor or destructor of one of the unit's target classes so the pack
    shows the exact function installing/clearing the vptr, falling back to any ctor/dtor,
    then the first function in ``report.json``.
    """
    uinfo = report_units.get(unit_key) or {}
    fns = [f for f in uinfo.get("functions", []) if f.get("name")]
    if not fns:
        return "", 0, 0.0

    bare_classes = {c.split("::")[-1].split("<", 1)[0] for c in classes if c}

    def _score(fn: dict[str, Any]) -> tuple[int, int, str]:
        nm = str(fn["name"])
        is_cdtor = nm.startswith(("__ct__", "__dt__"))
        matches_cls = any(bc and bc in nm for bc in bare_classes)
        if is_cdtor and matches_cls:
            tier = 0
        elif is_cdtor:
            tier = 1
        elif matches_cls:
            tier = 2
        else:
            tier = 3
        pct = float(fn.get("fuzzy_match_percent") or 0.0)
        # Prefer matched or high-% ctor/dtor so the baseline is clean.
        return (tier, 0 if pct >= 100.0 else 1, nm)

    best = min(fns, key=_score)
    return (
        str(best["name"]),
        int(best.get("size") or 0),
        round(float(best.get("fuzzy_match_percent") or 0.0), 2),
    )


def _strip_ext(unit_path: str) -> str:
    return re.sub(r"\.(?:cpp|c|cp)$", "", unit_path)


def _summarize_reductions(records: list[dict[str, Any]]) -> dict[str, int]:
    return {
        "units": len(records),
        "symbols": sum(len(r["symbols"]) for r in records),
        "faithful_label_hits": sum(int(r["faithful_label_hits"]) for r in records),
        "own_label_hits": sum(int(r["own_label_hits"]) for r in records),
        "hand_vtable": sum(int(r["hand_vtable_count"]) for r in records),
        "byte_blob": sum(int(r["byte_blob_count"]) for r in records),
        "data_vtables_externs": sum(int(r["data_vtables_extern_count"]) for r in records),
        "data_vtables_units": sum(1 for r in records if r["includes_data_vtables"]),
        "rtti_off_units": sum(1 for r in records if r["rtti_off"]),
    }


# --------------------------------------------------------------------------- plan builder
def build_plan(
    root: Path = ROOT,
    *,
    jp_plan: dict[str, Any] | None = None,
    hub_threshold: int = HUB_TU_THRESHOLD,
) -> dict[str, Any]:
    """Build the ``rtti-real`` wave plan dictionary from dry-run ``rename_from_jp`` data."""
    root = Path(root).resolve()
    if jp_plan is None:
        jp_plan = rfj.build_plan(root)

    jp_class_index = build_jp_class_index(root)
    rtti_off_units = parse_rtti_off_units(root)
    dv_extern_names = parse_data_vtables_externs(root)
    hdr_tu_counts, class_hdr_defs = scan_headers(root)
    pack_inc_counts = pack.header_includer_counts(root, refresh=True)
    report_units = _load_report_units(root)

    # Group target-kind candidates by owning split unit (from rename_from_jp's dry-run output:
    # class (b) agent_task_candidates_by_unit plus rtti_typestr from renames).
    by_unit: dict[str, list[dict[str, Any]]] = defaultdict(list)
    for rec in jp_plan.get("renames", []):
        if rec.get("kind") in TARGET_KINDS:
            by_unit[rec["unit"]].append(rec)

    task_entries: list[dict[str, Any]] = []
    hub_units: list[dict[str, Any]] = []
    rename_only_units: list[dict[str, Any]] = []

    for split_unit in sorted(by_unit):
        items = sorted(by_unit[split_unit], key=lambda x: (x["section"], int(x["us_addr"], 16)))
        uc = _strip_ext(split_unit)
        unit_key = f"main/{uc}"

        src_path = pack._source_for(uc, root=root)
        if src_path is None or not src_path.is_file():
            continue
        src_rel = src_path.resolve().relative_to(root).as_posix()
        hdr_path = pack._header_for(src_path, root=root)
        hdr_rel = (
            hdr_path.resolve().relative_to(root).as_posix()
            if (hdr_path is not None and hdr_path.is_file())
            else None
        )
        owned, excl_hdr, _ = pack.owned_files(uc, root=root, counts=pack_inc_counts)

        src_text = src_path.read_text(encoding="utf-8", errors="replace")
        hdr_text = hdr_path.read_text(encoding="utf-8", errors="replace") if hdr_rel else ""
        src_bans = bans.count(src_text)
        hdr_bans = bans.count(hdr_text) if hdr_rel else {"hand_vtable": 0, "byte_blob": 0}

        hand_vtable_count = src_bans["hand_vtable"] + hdr_bans["hand_vtable"]
        byte_blob_count = src_bans["byte_blob"] + hdr_bans["byte_blob"]
        includes_data_vtables = ("data_vtables.hpp" in src_text) or ("data_vtables.hpp" in hdr_text)
        if includes_data_vtables and dv_extern_names:
            code_tokens = set(re.findall(r"\b[A-Za-z_]\w*\b", bans.mask(src_text + "\n" + hdr_text)))
            dv_used = sorted(code_tokens & dv_extern_names)
        else:
            dv_used = []
        dv_count = len(dv_used)
        has_rtti_off = split_unit in rtti_off_units

        # Check which JP __vt__ / __RTTI__ symbols are NOT yet emitted in our compiled .o
        our_syms = elf_defined_symbols(root / "build" / "us" / "src" / f"{uc}.o")
        missing_emitted = sorted(
            x["new_name"]
            for x in items
            if x["kind"] in ("vtable", "rtti") and x["new_name"] not in our_syms
        )

        # Resolve demangled class names & label hit counts
        own_files_set = {src_rel} | ({hdr_rel} if hdr_rel else set())
        classes_set: set[str] = set()
        sym_records: list[dict[str, Any]] = []
        renames_list: list[str] = []
        cross_tu_refs: list[str] = []
        total_label_hits = 0
        own_label_hits = 0

        for x in items:
            cls_name = demangle_jp_class(x["new_name"], x["kind"], jp_class_index)
            if cls_name:
                classes_set.add(cls_name)
            rename_pair = f"{x['old_name']}={x['new_name']}"
            renames_list.append(rename_pair)
            hits = int(x.get("faithful_label_hits") or 0)
            total_label_hits += hits
            srefs = x.get("source_refs") or []
            for sr in srefs:
                if sr["file"] in own_files_set:
                    own_label_hits += int(sr.get("count") or 0)
                else:
                    cross_tu_refs.append(f"{x['old_name']} in {sr['file']} ({sr['count']})")
            sym_records.append(
                {
                    "old_name": x["old_name"],
                    "new_name": x["new_name"],
                    "rename": rename_pair,
                    "section": x["section"],
                    "size": int(x.get("size") or 0),
                    "us_addr": x["us_addr"],
                    "kind": x["kind"],
                    "class_name": cls_name,
                    "faithful_label_hits": hits,
                    "source_ref_count": int(x.get("source_ref_count") or 0),
                    "source_refs": srefs,
                }
            )

        classes = sorted(classes_set)

        # Actionability check: skip units whose vtable/RTTI are already compiler-emitted
        # with no label references, no hand_vtable/data_vtables, and no -RTTI off.
        is_actionable = bool(
            has_rtti_off
            or hand_vtable_count > 0
            or includes_data_vtables
            or total_label_hits > 0
            or missing_emitted
        )
        if not is_actionable:
            rename_only_units.append(
                {
                    "unit": unit_key,
                    "source_path": src_rel,
                    "classes": classes,
                    "renames": renames_list,
                    "kinds": sorted({x["kind"] for x in items}),
                }
            )
            continue

        # Hub header check (> hub_threshold TUs): inspect both the TU's paired header
        # and every header defining a non-template, non-unnamed class of this unit.
        hub_reasons_map: dict[tuple[str, int], list[str]] = defaultdict(list)
        if hdr_rel is not None:
            hcnt = hdr_tu_counts.get(hdr_rel, 0)
            if hcnt > hub_threshold:
                hub_reasons_map[(hdr_rel, hcnt)].append("paired_header")
        for cls in classes:
            oc = outer_class_name(cls)
            if not oc:
                continue
            for def_hdr, def_cnt in class_hdr_defs.get(oc, []):
                if def_cnt > hub_threshold:
                    hub_reasons_map[(def_hdr, def_cnt)].append(cls)

        hub_headers = [
            {
                "header": hrel,
                "tu_includers": hcnt,
                "reasons": sorted(set(reasons)),
            }
            for (hrel, hcnt), reasons in sorted(
                hub_reasons_map.items(), key=lambda kv: (-kv[0][1], kv[0][0])
            )
        ]

        primary_sym, sym_size, sym_pct = _pick_representative_symbol(unit_key, classes, report_units)
        if not primary_sym:
            # Fallback if report.json is absent (e.g. unit test fixture)
            primary_sym = f"__dt__{uc.rsplit('/', 1)[-1]}Fv"

        has_hand_tables = bool(hand_vtable_count > 0 or byte_blob_count > 0 or dv_count > 0)

        # Build proposed_edits strictly over owned files (so wave select never rejects them
        # for touching config/ or unowned headers).
        cls_display = ", ".join(f"`{c}`" for c in classes) if classes else "(local static / unnamed)"
        delete_parts: list[str] = []
        if hand_vtable_count:
            delete_parts.append(f"{hand_vtable_count} `ban:hand_vtable` hit(s)")
        if byte_blob_count:
            delete_parts.append(f"{byte_blob_count} `ban:byte_blob` hit(s)")
        if includes_data_vtables:
            delete_parts.append(f"`#include \"monolib/data_vtables.hpp\"` and {dv_count} extern ref(s)")
        if own_label_hits:
            delete_parts.append(f"{own_label_hits} TU-local `lbl_` vtable/RTTI ref(s)")
        delete_desc = "; ".join(delete_parts) if delete_parts else "any hand vtable/RTTI stubs and raw vptr stores"

        cpp_action = (
            f"TU-wide real-class/RTTI conversion for {cls_display}: define the real virtual "
            f"dtor/methods so MWCC emits the vtable and RTTI natively, remove {delete_desc}, "
            f"and drop any raw vptr stores or `__declspec(novtable)` hacks. "
            f"See `docs/design/hub_batch1.md` Q8.3-Q8.5 (CPackItem private base, CWorkRoot, CProcRoot)."
        )
        proposed_edits: list[dict[str, str]] = [{"file": src_rel, "action": cpp_action}]
        if hdr_rel and hdr_rel in owned:
            proposed_edits.append(
                {
                    "file": hdr_rel,
                    "action": (
                        f"Declare real class(es) {cls_display} with virtual dtor/functions and "
                        f"correct base access (e.g. private `IWorkEvent` where retail RTTI has no base list); "
                        f"drop `__declspec(novtable)` and hand vtable/RTTI/lbl_ extern declarations."
                    ),
                }
            )

        coll_parts: list[str] = []
        if excl_hdr:
            coll_parts.append(
                f"Header `{excl_hdr}` is excluded from owned files (reserved or >10-TU hub) — "
                f"do NOT edit it; report BLOCKED if class declaration edits there are required."
            )
        if not owned:
            coll_parts.append(
                f"`{src_rel}` is currently reserved (`pack.is_reserved_file`); wave select will hold it until unreserved."
            )
        if has_rtti_off:
            coll_parts.append(
                f"Orchestrator prestep required: remove `extra_cflags=[\"-RTTI off\"]` for `{split_unit}` in `configure.py`."
            )
        if cross_tu_refs:
            uniq_ctu = sorted(set(cross_tu_refs))
            shown = ", ".join(uniq_ctu[:6]) + (f" (+{len(uniq_ctu) - 6} more)" if len(uniq_ctu) > 6 else "")
            coll_parts.append(
                f"Cross-TU references to these `lbl_` symbols exist outside this unit ({shown}); "
                f"do NOT edit `config/` — record symbol renames in `/tmp/xb/plans/<task>.renames` "
                f"(the land gate applies them to `config/{{us,eu}}/symbols.txt`)."
            )
        collateral_note = " ".join(coll_parts) if coll_parts else None

        pair_flags = " ".join(f"--pair-alias {shlex.quote(r)}" for r in renames_list)
        verify_cmd = f".venv/bin/python3 tools/coop/hexdiff.py {uc} --all" + (f" {pair_flags}" if pair_flags else "")

        evidence: list[str] = [
            f"classes ({len(classes)}): {', '.join(classes) if classes else '(none)'}",
            (
                f"flags/bans: -RTTI off={'YES' if has_rtti_off else 'no'}, "
                f"ban:hand_vtable={hand_vtable_count}, ban:byte_blob={byte_blob_count}, "
                f"data_vtables.hpp={'YES' if includes_data_vtables else 'no'} ({dv_count} externs), "
                f"faithful_label_hits={total_label_hits} (own={own_label_hits})"
            ),
            f"renames ({len(renames_list)}, write one `old=new` per line to `/tmp/xb/plans/<task>.renames`; do NOT edit `config/`): "
            + " ".join(renames_list),
        ]
        if missing_emitted:
            evidence.append(
                f"missing compiler-emitted symbols in `build/us/src/{uc}.o`: {', '.join(missing_emitted)}"
            )
        if dv_used:
            dv_preview = ", ".join(dv_used[:10]) + (f" (+{len(dv_used) - 10} more)" if len(dv_used) > 10 else "")
            evidence.append(f"data_vtables.hpp externs referenced ({dv_count}): {dv_preview}")
        for sr in sym_records[:12]:
            evidence.append(
                f"sym `{sr['old_name']}` -> `{sr['new_name']}` [{sr['kind']} {sr['section']} "
                f"sz=0x{sr['size']:X} {sr['us_addr']}] hits={sr['faithful_label_hits']}"
            )
        if len(sym_records) > 12:
            evidence.append(f"... (+{len(sym_records) - 12} more JP symbols in `symbols` list)")
        evidence.append(
            "reference shapes: `docs/design/hub_batch1.md` Q8.3 (CPackItem: private IWorkEvent -> `{name, 0}` RTTI), "
            "Q8.4 (CWorkRoot: delete hand RTTI & data_vtables.hpp), Q8.5 (CProcRoot: real CWorkThread subclass)"
        )
        evidence.append(
            f"verify: `{verify_cmd}` (no lost ✓), "
            f"data bytes not reduced (linked-view data diff MATCH where it was), link-gate OK"
        )

        summary = (
            f"Replace hand vtable/RTTI with real class(es) {', '.join(classes[:3])}"
            + (f" (+{len(classes) - 3} more)" if len(classes) > 3 else "")
            + f" in `{uc}` ({len(renames_list)} JP sym(s), {total_label_hits} label hit(s)"
            + (f", hand_vtable={hand_vtable_count}" if hand_vtable_count else "")
            + (f", byte_blob={byte_blob_count}" if byte_blob_count else "")
            + (f", data_vtables={dv_count}" if dv_count else "")
            + (", -RTTI off" if has_rtti_off else "")
            + ")."
        )

        rtti_off_clause = (
            f"remove `-RTTI off` for `{split_unit}` in `configure.py` (orchestrator prestep), "
            if has_rtti_off
            else ""
        )
        plan_acceptance = (
            f"declare real class(es) ({', '.join(classes) if classes else uc}) with virtual dtor/functions "
            f"and correct base access (e.g. private `IWorkEvent` where RTTI shows no base list) so MWCC emits "
            f"the vtable/RTTI itself; delete hand tables/externs in owned files; {rtti_off_clause}"
            f"do NOT edit `config/` — write the `old=new` rename list (one per line) to "
            f"`/tmp/xb/plans/<task>.renames` (applied by the land gate to `config/{{us,eu}}/symbols.txt`) "
            f"and verify locally with `{verify_cmd}`; gate: no lost ✓ in `{uc}`, "
            f"data bytes not reduced (linked-view data diff MATCH where it was), link-gate OK."
        )

        entry: dict[str, Any] = {
            "unit": unit_key,
            "source_path": src_rel,
            "header_path": hdr_rel,
            "symbol": primary_sym,
            "size": sym_size,
            "pct": sym_pct,
            "root_cause": "rtti_real_class",
            "group_key": f"rtti::rtti_real_class::{unit_key}",
            "summary": summary,
            "proposed_edits": proposed_edits,
            "evidence": evidence,
            "confidence": "high",
            "est_gain": 0,
            "collateral_note": collateral_note,
            "mechanical": False,
            "validated": False,
            "plan_acceptance": plan_acceptance,
            "classes": classes,
            "class_count": len(classes),
            "renames": renames_list,
            "renames_file_template": "/tmp/xb/plans/<task>.renames",
            "symbols": sym_records,
            "faithful_label_hits": total_label_hits,
            "own_label_hits": own_label_hits,
            "rtti_off": has_rtti_off,
            "has_hand_tables": has_hand_tables,
            "hand_vtable_count": hand_vtable_count,
            "byte_blob_count": byte_blob_count,
            "includes_data_vtables": includes_data_vtables,
            "data_vtables_extern_count": dv_count,
            "data_vtables_externs": dv_used,
            "missing_emitted_symbols": missing_emitted,
        }

        if hub_headers:
            entry["hub_headers"] = hub_headers
            entry["max_header_includers"] = max(h["tu_includers"] for h in hub_headers)
            hub_units.append(entry)
        else:
            task_entries.append(entry)

    # Order tasks by (fewest classes, most label hits removed, unit name).
    sort_key = lambda e: (e["class_count"], -e["faithful_label_hits"], -e["hand_vtable_count"], e["unit"])
    task_entries.sort(key=sort_key)
    hub_units.sort(key=sort_key)

    task_red = _summarize_reductions(task_entries)
    hub_red = _summarize_reductions(hub_units)
    total_red = {k: task_red[k] + hub_red[k] for k in task_red}

    return {
        "schema_version": 1,
        "plan_kind": "rtti_real",
        "plan_title": PLAN_TITLE,
        "plan_rule": PLAN_RULE,
        "skip_matched": False,
        "default_skip_causes": [],
        "generated_from": (
            "tools/coop/rename_from_jp.py (dry-run class b agent_task_candidates_by_unit + "
            "rtti_typestr) + configure.py + libs/monolib/include/monolib/data_vtables.hpp + "
            "build/us/report.json"
        ),
        "reference_shapes": REFERENCE_SHAPES,
        "hub_includer_threshold": hub_threshold,
        "total_functions": len(task_entries),
        "total_units": len(task_entries),
        "total_hub_units": len(hub_units),
        "total_skipped_rename_only_units": len(rename_only_units),
        "total_expected_gain": 0,
        "expected_reductions": {
            "tasks": task_red,
            "hub_units": hub_red,
            "total_actionable": total_red,
        },
        "mechanical_tool": "tools/coop/gen_rtti_plan.py",
        "mechanical_functions": 0,
        "non_mechanical_actionable_functions": len(task_entries),
        "summary_by_root_cause": [
            {
                "root_cause": "rtti_real_class",
                "title": "TU-wide real class / compiler-emitted vtable & RTTI recovery (non-hub <= 3 TUs)",
                "count": len(task_entries),
                "expected_gain": 0,
                "mechanical": "No (agent TU-wide real-class/RTTI edit + orchestrator rename/configure prestep)",
                "mechanical_count": 0,
                "units": [e["unit"] for e in task_entries],
            }
        ],
        "functions": task_entries,
        "hub_units": hub_units,
        "rename_only_units": rename_only_units,
    }


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Generate docs/evidence/rtti/rtti_plan.json for an orchestrated rtti-real wave."
    )
    ap.add_argument("--root", type=Path, default=ROOT, help="Repository root")
    ap.add_argument("--out", type=Path, default=OUT_PATH, help="Output plan JSON path")
    ap.add_argument(
        "--hub-threshold",
        type=int,
        default=HUB_TU_THRESHOLD,
        help="Exclude units whose class header is shared by more than this many TUs (default: 3)",
    )
    return ap


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    plan = build_plan(args.root, hub_threshold=args.hub_threshold)
    atomic_write_text(
        args.out,
        json.dumps(plan, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )
    tr = plan["expected_reductions"]["tasks"]
    hr = plan["expected_reductions"]["hub_units"]
    try:
        out_disp = args.out.resolve().relative_to(args.root.resolve())
    except ValueError:
        out_disp = args.out
    print(
        f"wrote {out_disp}: "
        f"tasks={plan['total_units']} (label_hits={tr['faithful_label_hits']}, "
        f"hand_vtable={tr['hand_vtable']}, byte_blob={tr['byte_blob']}, "
        f"data_vtables_externs={tr['data_vtables_externs']}, rtti_off={tr['rtti_off_units']}); "
        f"hub_units={plan['total_hub_units']} (label_hits={hr['faithful_label_hits']}, "
        f"hand_vtable={hr['hand_vtable']}, byte_blob={hr['byte_blob']}, "
        f"data_vtables_externs={hr['data_vtables_externs']}, rtti_off={hr['rtti_off_units']}); "
        f"rename_only_skipped={plan['total_skipped_rename_only_units']}"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
