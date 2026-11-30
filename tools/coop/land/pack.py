"""Context packs for cheap matching agents.

A pack is one self-contained markdown brief for a single function or a small
unit (1–3 functions in ``--mode unit``): the acceptance rules, the class
declaration and includes once, the current decomp source, the retail vs decomp
side-by-side (hexdiff --symbol), and the exact commands the agent uses to check
itself.  The land gate is the only judge.

    python -m tools.coop.land pack <unit> <symbol[,symbol2,...]> [--task T] [--out DIR]
"""
from __future__ import annotations

import fnmatch
import json
import re
import shlex
import subprocess
import sys
from collections import Counter
from pathlib import Path
from typing import Mapping, Sequence

ROOT = Path(__file__).resolve().parents[3]
PY = sys.executable
_ANSI = re.compile(r"\x1b\[[0-9;]*m")
_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]', re.M)
_LOCAL_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)

HUB_INCLUDER_LIMIT = 10
_TU_SUFFIXES = (".cpp", ".c", ".cp")
_HDR_SUFFIXES = (".hpp", ".h")
_INCLUDER_CACHE: dict[Path, dict[str, int]] = {}
ORACLE_CAPTURE_SCRIPT = "/Users/ahmed/projects/mwcc-tools/wii_detour/capture.py"

_HEXDIFF_SUMMARY_RE = re.compile(
    r"\|\s*(\d+)\s+structural\s*\|\s*(\d+)\s+reg_swap\s*\|\s*(0x[0-9a-fA-F]+)/(0x[0-9a-fA-F]+)"
)
_SIZE_MISMATCH_RE = re.compile(
    r"WARNING:\s*size mismatch\s*[—-]\s*retail=(0x[0-9a-fA-F]+)\s+decomp=(0x[0-9a-fA-F]+)"
)
_DIFF_BOTH_RE = re.compile(
    r"^\s*\+0x([0-9a-fA-F]+)\s+(0x[0-9A-Fa-f]{8})\s+(.*?)\s{2,}(0x[0-9A-Fa-f]{8})\s+(.*)$"
)
_DIFF_RETAIL_ONLY_RE = re.compile(
    r"^\s*\+0x([0-9a-fA-F]+)\s+(0x[0-9A-Fa-f]{8})\s+(.*?)\s*$"
)
_DIFF_DECOMP_ONLY_RE = re.compile(
    r"^\s*\+0x([0-9a-fA-F]+)\s{12,}(0x[0-9A-Fa-f]{8})\s+(.*)$"
)
_STWU_SP_RE = re.compile(r"^stwu\s+sp,\s*(-?\d+)\(sp\)$")
_SP_DISP_RE = re.compile(r"(-?\d+)\(sp\)")
_ADDI_SP_RE = re.compile(r"^addi\s+(?:r\d+|sp),\s*sp,\s*(-?\d+)$")
_REG_TOKEN_RE = re.compile(r"\b(?:r(?:[12]\d|3[01]|\d)|sp|f(?:[12]\d|3[01]|\d)|cr[0-7])\b")
_REGALLOC_DIAG_PREFIXES = (
    "regalloc",
    "saved_",
    "volatile_",
    "fpr_",
    "high_degree_",
    "missing_volatile_",
    "direct_virtual_",
    "direct_physical_",
    "fixed_graph_",
    "precolored_",
    "pool_mismatch_",
    "unreachable_by_order",
    "other_order_reachable",
)

PLAN_RULE = (
    "Fix the data/declaration, don't touch instruction-generating code; "
    "never add an extern to paper over missing data; never forced-section padding."
)
REGALLOC_PLAN_RULE = (
    "Honest source only (PLAN.md §17): no `register` keyword, no `asm`, "
    "no fake temporaries whose only purpose is steering registers, no `#pragma`. "
    "Acceptance: ✓ via hexdiff (and no existing ✓ in the unit may regress)."
)


def is_reserved_file(path: str | Path) -> bool:
    """Return True if *path* is reserved by a parallel hub/header owner."""
    p = Path(path)
    name = p.name
    stem = p.stem
    return (
        fnmatch.fnmatch(name, "CScnEnvLgtCtrl*")
        or stem in ("CCol3", "CCol4")
        or fnmatch.fnmatch(name, "CfObject*.hpp")
        or fnmatch.fnmatch(name, "CView*")
    )

RULES = """\
## Rules (the land gate rejects any violation; there is no partial credit)

- Goal: the ORIGINAL source shape. Match bytes by writing the code a Monolith
  programmer wrote in 2010, never by steering the compiler.
- Banned: asm, codegen #pragma, new noinline, intrinsics, #line, volatile,
  #define shields, pre-mangled names (foo__3BarFv) in calls/externs, hand
  vtables/RTTI/PTMF tables, view structs / overlays / offset casts
  (*(T*)((u8*)p + 0x10)), *View/*Sub types, void*/uintptr_t laundering, byte
  blobs, forced sections, dead stores, calls retail does not make, invented
  names without a `// name-guess:` comment.
- Also rejected (each was tried in wave 1 and held):
  - a local pointer to a scalar member/local used to re-read it
    (`const u32* p = &self->flags; if (*p & ...)`), or a pointer to a cast
    address of a local (`Vec* p = (Vec*)&tmp;`) — both only steer reloads /
    register allocation;
  - an extern under an address-suffixed name (`Foo_8066B550`): if data is
    "missing", report `BLOCKED data-layout: <what>` (it is a split/symbol issue
    the orchestrator fixes);
  - a new file-local `static inline` helper with a single call site invented
    to change inlining or register allocation;
  - moving a banned construct (an offset cast, a view) into a helper or
    another spelling instead of removing it — the ban counts per unit, and
    relocation is still a rejection on review;
  - reordering statements against the known order of an SDK/middleware
    original (nw4r, CRI, BTE, MSL, RVL SDK).
- If only register swaps remain after honest attempts, stop and report
  `BLOCKED regalloc: <what>`; that is a good result, not a failure.
- Members: access fields through the real class (add/rename members only in your
  own non-hub header listed under "Files", with evidence); do not add new lbl_
  externs.
- Ownership: you may edit ONLY the files listed under "Files" (the TU source
  and, when non-hub, its own header — at most those two files). Hub headers
  (>10 TUs), other TUs, config/*/symbols.txt, splits.txt, configure.py,
  tools/, and *.ctx.c are strictly READ-ONLY. If the fix needs a hub-header or
  callee change outside those files, stop and report `BLOCKED <class>: <what>`
  (e.g. `BLOCKED type-missing: <header/member>` or `BLOCKED callee-signature: <callee>`).
  Never run git.
- Symbol renames: NEVER edit `config/` (including `config/*/symbols.txt`). If
  your task needs retail symbol renames (e.g. `lbl_` or short names to
  compiler-emitted names), write one `old=new` pair per line to
  `/tmp/xb/plans/<task>.renames` and verify locally with
  `.venv/bin/python3 tools/coop/hexdiff.py <unit> --all --pair-alias OLD=NEW ...`
  (repeatable). The land gate applies those renames to `config/*/symbols.txt`
  when landing your patch.
- Use `.venv/bin/python3`.  Scratch files go under /tmp/xb/<you>/ only.
- A function already at ✓ must stay ✓; data bytes must not drop.
- SDK / middleware code with a known public lineage (Broadcom BTE, nw4r,
  CRI, MSL, RVL SDK) keeps that code's idioms (its macros, its pointer-walk
  style).  Rewriting a known idiom into an unnatural form that happens to
  match (e.g. replacing `BE_STREAM_TO_UINT16(x, p)` advances with fixed
  `p + 4` offsets) is rejected; report `BLOCKED other: idiom` instead.
"""


def _hexdiff(unit: str, symbol: str) -> str:
    r = subprocess.run([PY, "tools/coop/hexdiff.py", unit, "--symbol", symbol, "--no-build"],
                       cwd=ROOT, capture_output=True, text=True, timeout=300)
    return _ANSI.sub("", r.stdout + r.stderr).strip()


def _source_for(unit: str, root: Path | None = None) -> Path | None:
    r = root or ROOT
    u = unit.removeprefix("main/")
    for ext in _TU_SUFFIXES:
        for base in ("src", "libs"):
            p = r / base / (u + ext)
            if p.is_file():
                return p
    # libs/<lib>/src/... layout
    libs = r / "libs"
    if libs.is_dir():
        for h in sorted(libs.glob(f"*/src/{u}.c*")):
            if h.is_file() and ".ctx." not in h.name and h.suffix.lower() in _TU_SUFFIXES:
                return h
    return None


def _header_for(src_path: Path | None, root: Path | None = None) -> Path | None:
    """Locate the TU's own header (sibling .hpp/.h, or matching include/ path)."""
    if src_path is None:
        return None
    r = root or ROOT
    for ext in _HDR_SUFFIXES:
        cand = src_path.with_suffix(ext)
        if cand.is_file():
            return cand
    try:
        rel = src_path.resolve().relative_to(r.resolve())
    except ValueError:
        return None
    parts = rel.parts
    if parts and parts[0] == "src":
        for ext in _HDR_SUFFIXES:
            cand = r / "include" / Path(*parts[1:]).with_suffix(ext)
            if cand.is_file():
                return cand
    if len(parts) >= 3 and parts[0] == "libs" and parts[2] == "src":
        lib = parts[1]
        sub = Path(*parts[3:])
        inc_base = r / "libs" / lib / "include"
        # Libraries place headers either directly under include/ (RVL_SDK) or under include/<lib>/ (monolib, nw4r, CriWare).
        prefixes = [inc_base, inc_base / lib]
        if lib.lower() != lib:
            prefixes.append(inc_base / lib.lower())
        for pref in prefixes:
            for ext in _HDR_SUFFIXES:
                cand = pref / sub.with_suffix(ext)
                if cand.is_file():
                    return cand
    return None


def _header_include_key(hdr_path: Path, root: Path | None = None) -> str:
    """Normalize a header path to the include-directive key (e.g. ``kyoshin/Foo.hpp``)."""
    r = (root or ROOT).resolve()
    try:
        rel = str(hdr_path.resolve().relative_to(r)).replace("\\", "/")
    except ValueError:
        rel = str(hdr_path).replace("\\", "/")
    return re.sub(r"^(?:src|include|libs/[^/]+/include|libs/[^/]+/src)/", "", rel)


def header_includer_counts(root: Path | None = None, *, refresh: bool = False) -> dict[str, int]:
    """Count distinct TUs (``.cpp``/``.c``/``.cp``) that include each header (directly or transitively)."""
    r = (root or ROOT).resolve()
    if not refresh and r in _INCLUDER_CACHE:
        return _INCLUDER_CACHE[r]

    # Index all headers by their compiler include-path key (include/ before src/ to mirror -I order).
    inc_roots: list[Path] = [r / "include", r / "src"]
    libs = r / "libs"
    if libs.is_dir():
        for lib in sorted(libs.iterdir()):
            if lib.is_dir():
                for sub in ("include", "src"):
                    if (lib / sub).is_dir():
                        inc_roots.append(lib / sub)

    hdr_by_key: dict[str, Path] = {}
    hdr_paths: set[Path] = set()
    for base in inc_roots:
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or ".ctx." in p.name or p.suffix.lower() not in _HDR_SUFFIXES:
                continue
            rp = p.resolve()
            hdr_paths.add(rp)
            key = str(rp.relative_to(base.resolve())).replace("\\", "/")
            hdr_by_key.setdefault(key, rp)
            hdr_by_key.setdefault(str(rp.relative_to(r)).replace("\\", "/"), rp)

    def _resolve(inc: str, cur_dir: Path) -> Path | None:
        cand = cur_dir / inc
        if cand.is_file():
            return cand.resolve()
        return hdr_by_key.get(inc)

    hdr_edges: dict[Path, list[Path]] = {}
    for rp in hdr_paths:
        try:
            text = rp.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        hdr_edges[rp] = [tgt for m in _INCLUDE_RE.finditer(text) if (tgt := _resolve(m.group(1), rp.parent))]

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
            for nxt in hdr_edges.get(cur, ()):
                if nxt not in seen:
                    stack.append(nxt)
        res = frozenset(seen)
        closure_cache[rp] = res
        return res

    counts: Counter[str] = Counter()
    for sub in ("src", "libs"):
        base = r / sub
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or ".ctx." in p.name or p.suffix.lower() not in _TU_SUFFIXES:
                continue
            try:
                text = p.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            included_keys: set[str] = set()
            for m in _INCLUDE_RE.finditer(text):
                inc = m.group(1)
                tgt = _resolve(inc, p.parent)
                if tgt is not None:
                    for h in _closure(tgt):
                        included_keys.add(_header_include_key(h, r))
                else:
                    included_keys.add(inc)
            for k in included_keys:
                counts[k] += 1

    out = dict(counts)
    _INCLUDER_CACHE[r] = out
    return out


def is_hub_header(
    hdr_path: Path,
    *,
    root: Path | None = None,
    limit: int = HUB_INCLUDER_LIMIT,
    counts: Mapping[str, int] | None = None,
) -> tuple[bool, int]:
    """Return ``(is_hub, tu_includer_count)`` for *hdr_path* using the >10-TU rule."""
    c = counts if counts is not None else header_includer_counts(root)
    key = _header_include_key(hdr_path, root)
    n = c.get(key, 0)
    return n > limit, n


def _include_search_roots(src_path: Path, root: Path) -> list[Path]:
    """Ordered search roots for resolving local ``#include "..."`` directives."""
    r = root.resolve()
    roots: list[Path] = [src_path.resolve().parent, r / "include", r / "src", r]
    libs = r / "libs"
    if libs.is_dir():
        for lib in sorted(libs.iterdir()):
            if lib.is_dir():
                for sub in ("include", "src"):
                    cand = lib / sub
                    if cand.is_dir():
                        roots.append(cand)
    return roots


def _resolve_local_includes(src_path: Path, src_text: str, root: Path) -> list[Path]:
    """Return resolved existing header paths for direct local ``#include "..."`` in *src_text*."""
    r = root.resolve()
    roots = _include_search_roots(src_path, r)
    found: list[Path] = []
    seen: set[Path] = set()
    for m in _LOCAL_INCLUDE_RE.finditer(src_text):
        inc = m.group(1).strip()
        if not inc:
            continue
        for base in roots:
            cand = base / inc
            if not cand.is_file() or ".ctx." in cand.name:
                continue
            rp = cand.resolve()
            try:
                rp.relative_to(r)
            except ValueError:
                continue
            if rp not in seen:
                seen.add(rp)
                found.append(rp)
            break
    return found


def _symbol_class_name(symbol: str) -> str:
    """Innermost C++ class name from a CodeWarrior mangled symbol, or ``''``."""
    idx = symbol.find("__", 2 if symbol.startswith("__") else 0)
    if idx == -1:
        return ""
    rest = symbol[idx + 2:]
    if not rest or rest.startswith("F"):
        return ""
    return _mangled_class(rest)


def find_symbol_in_includes(
    src_path: Path,
    src_text: str,
    symbol: str,
    *,
    root: Path | None = None,
    _inc_cache: list[tuple[Path, str]] | None = None,
) -> tuple[Path | None, str]:
    """Locate *symbol*'s definition in *src_path* or its direct local ``#include`` headers.

    Returns ``(defining_path, body)`` or ``(None, '')`` when not found.
    """
    body = function_source(src_text, symbol)
    if body:
        return src_path, body

    r = root or ROOT
    if _inc_cache is None:
        hdrs: list[tuple[Path, str]] = []
        for hp in _resolve_local_includes(src_path, src_text, r):
            try:
                hdrs.append((hp, hp.read_text(encoding="utf-8", errors="replace")))
            except OSError:
                continue
    else:
        hdrs = _inc_cache

    cls = _symbol_class_name(symbol)
    base = _demangled_base(symbol)
    pass1_names: list[str] = [symbol]
    if base and "::" in base:
        pass1_names.append(base)
    elif cls and base and base != symbol:
        pass1_names.append(f"{cls}::{base}")
    elif not cls and base and base != symbol:
        pass1_names.append(base)

    for hp, htxt in hdrs:
        for name in pass1_names:
            body = _find_def(htxt, name)
            if body:
                return hp, body

    inline_name = base.split("::", 1)[-1] if "::" in base else base
    if cls and inline_name:
        cls_re = re.compile(rf"\b{re.escape(cls)}\b")
        for hp, htxt in hdrs:
            if cls_re.search(htxt):
                body = _find_def(htxt, inline_name)
                if body:
                    return hp, body
    return None, ""


def resolve_symbol_def_headers(
    src_path: Path,
    symbols: Sequence[str],
    *,
    root: Path | None = None,
    hub_limit: int = HUB_INCLUDER_LIMIT,
    counts: Mapping[str, int] | None = None,
    src_text: str | None = None,
) -> tuple[list[str], list[tuple[str, str, int]], dict[str, tuple[str, str]]]:
    """Find headers included by *src_path* that define any target in *symbols*.

    Returns ``(extra_owned_rel_paths, blocked_defs, sym_defs)`` where:
    - ``extra_owned_rel_paths`` are non-hub, non-reserved included headers defining
      a target symbol (to be added to owned files and snapshotted in ``orig/``);
    - ``blocked_defs`` is ``[(symbol, hdr_rel, includer_count), ...]`` for target
      symbols defined in a hub (> ``hub_limit`` TUs) or reserved header;
    - ``sym_defs`` maps ``symbol -> (defining_rel_path, body)``.
    """
    r = (root or ROOT).resolve()
    text = src_text if src_text is not None else src_path.read_text(encoding="utf-8", errors="replace")
    src_rp = src_path.resolve()
    src_rel = str(src_rp.relative_to(r)).replace("\\", "/")

    inc_cache: list[tuple[Path, str]] | None = None
    extra_owned: list[str] = []
    blocked_defs: list[tuple[str, str, int]] = []
    sym_defs: dict[str, tuple[str, str]] = {}

    for sym in symbols:
        body = function_source(text, sym)
        if body:
            sym_defs[sym] = (src_rel, body)
            continue
        if inc_cache is None:
            inc_cache = []
            for hp in _resolve_local_includes(src_path, text, r):
                try:
                    inc_cache.append((hp, hp.read_text(encoding="utf-8", errors="replace")))
                except OSError:
                    continue
        def_path, body = find_symbol_in_includes(src_path, text, sym, root=r, _inc_cache=inc_cache)
        if def_path is None:
            continue
        def_rp = def_path.resolve()
        def_rel = str(def_rp.relative_to(r)).replace("\\", "/")
        sym_defs[sym] = (def_rel, body)
        if def_rp == src_rp:
            continue
        hub, n_inc = is_hub_header(def_path, root=r, limit=hub_limit, counts=counts)
        if hub or is_reserved_file(def_rel):
            if (sym, def_rel, n_inc) not in blocked_defs:
                blocked_defs.append((sym, def_rel, n_inc))
        elif def_rel not in extra_owned:
            extra_owned.append(def_rel)

    return extra_owned, blocked_defs, sym_defs


def owned_files(
    unit: str,
    *,
    root: Path | None = None,
    hub_limit: int = HUB_INCLUDER_LIMIT,
    counts: Mapping[str, int] | None = None,
    symbols: Sequence[str] | None = None,
) -> tuple[list[str], str | None, int]:
    """Return ``(owned_rel_paths, excluded_header_rel, hub_includer_count)``.

    Ownership is the TU source plus its own non-hub, non-reserved header
    (<=``hub_limit`` TUs), plus any non-hub, non-reserved local ``#include`` header
    that defines one of *symbols* (when *symbols* is provided). Hub headers and
    reserved files (``CScnEnvLgtCtrl*``, ``CCol3``/``CCol4``, ``CfObject*.hpp``,
    ``CView*``) are never owned by a wave task.
    """
    r = root or ROOT
    unit = unit.removeprefix("main/")
    src_path = _source_for(unit, root=r)
    if src_path is None:
        return [], None, 0
    src_rel = str(src_path.resolve().relative_to(r.resolve())).replace("\\", "/")
    if is_reserved_file(src_rel):
        return [], None, 0
    files = [src_rel]
    excl_hdr: str | None = None
    excl_inc = 0
    hdr = _header_for(src_path, r)
    if hdr and hdr.is_file():
        hdr_rel = str(hdr.resolve().relative_to(r.resolve())).replace("\\", "/")
        hub, n_inc = is_hub_header(hdr, root=r, limit=hub_limit, counts=counts)
        if hub or is_reserved_file(hdr_rel):
            excl_hdr, excl_inc = hdr_rel, n_inc
        else:
            files.append(hdr_rel)
    if symbols:
        extra_owned, blocked_defs, _ = resolve_symbol_def_headers(
            src_path, symbols, root=r, hub_limit=hub_limit, counts=counts,
        )
        for h in extra_owned:
            if h not in files:
                files.append(h)
        if excl_hdr is None and blocked_defs:
            excl_hdr, excl_inc = blocked_defs[0][1], blocked_defs[0][2]
    return files, excl_hdr, excl_inc


def _mangled_class(rest: str) -> str:
    """Innermost class name from a CodeWarrior qualifier: ``Q34nw4r3lyt8MaterialFv`` -> ``Material``."""
    m = re.match(r"Q(\d)", rest)
    count, i = (int(m.group(1)), 2) if m else (1, 0)
    name = ""
    for _ in range(count):
        d = re.match(r"\d+", rest[i:])
        if not d:
            return ""
        n = int(d.group(0))
        i += len(d.group(0))
        if i + n > len(rest):
            return ""  # not a length-prefixed name (e.g. ``__dt__8023E448``)
        name, i = rest[i:i + n], i + n
    return name if re.match(r"[A-Za-z_]\w*$", name) else ""


def _demangled_base(symbol: str) -> str:
    """Best-effort plain function name: ``foo__Q22cf3BarFv`` -> ``foo``;
    ctors/dtors -> ``Bar::Bar`` / ``Bar::~Bar``."""
    for tag, pre in (("__ct__", ""), ("__dt__", "~")):
        if symbol.startswith(tag):
            cls = _mangled_class(symbol[len(tag):])
            return f"{cls}::{pre}{cls}" if cls else ""
    return symbol.split("__", 1)[0] if not symbol.startswith("__") else symbol


def function_source(src: str, symbol: str) -> str:
    """The function definition for *symbol* in *src* ('' if not found)."""
    names = [n for n in (symbol, _demangled_base(symbol)) if n]
    for base in names:
        body = _find_def(src, base)
        if body:
            return body
    return ""


def _find_def(src: str, base: str) -> str:
    from tools.coop.lib.source_regions import matching_brace, signature_open_brace
    lead = r"(?<![\w~])" if not base.startswith("~") else ""
    for m in re.finditer(rf"(?m)^[^\n;{{}}]*{lead}{re.escape(base)}\s*\(", src):
        paren = m.end() - 1
        brace = signature_open_brace(src, paren)
        if brace is None:
            continue
        try:
            end = matching_brace(src, brace)
        except Exception:  # noqa: BLE001 - unbalanced: skip candidate
            continue
        start = src.rfind("\n", 0, m.start()) + 1
        # include the comment block directly above
        lines = src[:start].splitlines(keepends=True)
        k = len(lines)
        while k and lines[k - 1].lstrip().startswith("//"):
            k -= 1
        return "".join(lines[k:]) + src[start:end + 1]
    return ""


def header_class_decls(hdr_text: str, *, max_lines: int = 240) -> str:
    """Extract class/struct declarations from a TU header (or whole header if compact)."""
    if not hdr_text.strip():
        return ""
    lines = hdr_text.splitlines()
    if len(lines) <= max_lines:
        return hdr_text.strip()
    from tools.coop.lib.source_regions import matching_brace
    blocks: list[str] = []
    for m in re.finditer(r"(?m)^[ \t]*(?:class|struct)\s+[A-Za-z_]\w*[^{;]*\{", hdr_text):
        brace = m.end() - 1
        try:
            end = matching_brace(hdr_text, brace)
        except Exception:  # noqa: BLE001
            continue
        semi = hdr_text.find(";", end)
        tail = semi + 1 if semi != -1 and semi - end <= 3 else end + 1
        blocks.append(hdr_text[m.start():tail].strip())
    if not blocks:
        return "\n".join(lines[:max_lines]) + "\n// ... (truncated)"
    joined = "\n\n".join(blocks)
    jlines = joined.splitlines()
    if len(jlines) > max_lines:
        return "\n".join(jlines[:max_lines]) + "\n// ... (truncated)"
    return joined


def _premangled_note(symbol: str, body: str) -> str:
    premangled = bool(re.search(rf"\b{re.escape(symbol)}\s*\(", body)) and "__" in symbol.lstrip("_")
    if not premangled:
        return ""
    return (
        "\n**This function is currently defined under its pre-mangled retail name "
        "(banned).** Part of the task is to turn it into the real member/function "
        "it is (declared in the class header) so the compiler produces that name "
        "itself; update its callers in your files the same way.\n"
    )


def _files_section(
    files: list[str],
    hub_hdr: str | None,
    hub_includers: int,
    *,
    hub_limit: int = HUB_INCLUDER_LIMIT,
    blocked_defs: Sequence[tuple[str, str, int]] = (),
) -> str:
    if hub_hdr and hub_includers > hub_limit:
        hub_note = (
            f"\nNote: `{hub_hdr}` is a hub header (included by {hub_includers} TUs > {hub_limit}) "
            f"and is READ-ONLY — do not edit it."
        )
    elif hub_hdr and is_reserved_file(hub_hdr):
        hub_note = f"\nNote: `{hub_hdr}` is a reserved header and is READ-ONLY — do not edit it."
    elif hub_hdr:
        hub_note = f"\nNote: `{hub_hdr}` is READ-ONLY — do not edit it."
    else:
        hub_note = ""
    def_notes: list[str] = []
    for sym, hdr_rel, n_inc in blocked_defs:
        if n_inc > hub_limit:
            def_notes.append(
                f"\nWARNING: target `{sym}` is defined in hub header `{hdr_rel}` "
                f"(included by {n_inc} TUs > {hub_limit}) and is READ-ONLY — do not edit it."
            )
        elif is_reserved_file(hdr_rel):
            def_notes.append(
                f"\nWARNING: target `{sym}` is defined in reserved header `{hdr_rel}` "
                f"and is READ-ONLY — do not edit it."
            )
        else:
            def_notes.append(
                f"\nWARNING: target `{sym}` is defined in READ-ONLY header `{hdr_rel}` — do not edit it."
            )
    return (
        "## Files\n\n"
        + "\n".join("- " + f for f in files)
        + "\n\n(only these files — at most the TU source and its own non-hub header; "
        "if the fix needs a hub-header or callee change outside these files, stop and "
        "report `BLOCKED <class>: <what>` naming the exact header/member or callee and your evidence)"
        + hub_note
        + "".join(def_notes)
    )


def _format_evidence(items: object) -> list[str]:
    if not items:
        return []
    if isinstance(items, str):
        return [items.strip()] if items.strip() else []
    out: list[str] = []
    if isinstance(items, Sequence):
        for ev in items:
            if isinstance(ev, str):
                s = ev.strip()
                if s:
                    out.append(s)
            elif isinstance(ev, Mapping):
                out.append(json.dumps(dict(ev), ensure_ascii=False))
            elif ev is not None:
                out.append(str(ev))
    return out


def group_diagnosis(
    diagnosis: Sequence[Mapping[str, object]],
) -> list[tuple[str, str, list[dict[str, str]], list[str], str, list[str]]]:
    """Deduplicate identical diagnoses across functions in one TU while preserving order.

    Returns ``[(root_cause, summary, proposed_edits, evidence, collateral_note, symbols), ...]``.
    """
    groups: list[tuple[str, str, list[dict[str, str]], list[str], str, list[str]]] = []
    index: dict[tuple, int] = {}
    for entry in diagnosis:
        rc = str(entry.get("root_cause") or "unknown")
        summary = str(entry.get("summary") or "").strip()
        raw_edits = entry.get("proposed_edits") or []
        edits: list[dict[str, str]] = []
        if isinstance(raw_edits, Sequence) and not isinstance(raw_edits, str):
            for ed in raw_edits:
                if isinstance(ed, Mapping):
                    edits.append({"file": str(ed.get("file") or "?"), "action": str(ed.get("action") or "").strip()})
                elif ed:
                    edits.append({"file": "?", "action": str(ed)})
        evidence = _format_evidence(entry.get("evidence"))
        collateral = str(entry.get("collateral_note") or "").strip()
        sym = str(entry.get("symbol") or "").strip()
        key = (
            rc,
            summary,
            tuple((ed["file"], ed["action"]) for ed in edits),
            tuple(evidence),
            collateral,
        )
        if key in index:
            if sym and sym not in groups[index[key]][5]:
                groups[index[key]][5].append(sym)
        else:
            index[key] = len(groups)
            groups.append((rc, summary, edits, evidence, collateral, [sym] if sym else []))
    return groups


def _sub_task(text: str, task: str | None) -> str:
    return text.replace("<task>", task) if task else text


def _diagnosis_renames(diagnosis: Sequence[Mapping[str, object]] | None) -> list[str]:
    if not diagnosis:
        return []
    out: list[str] = []
    seen: set[str] = set()
    for entry in diagnosis:
        raw = entry.get("renames")
        if isinstance(raw, Sequence) and not isinstance(raw, str):
            for item in raw:
                s = str(item).strip()
                if s and "=" in s and s not in seen:
                    seen.add(s)
                    out.append(s)
    return out


def _all_check_cmd(unit: str, renames: Sequence[str] = ()) -> str:
    base = f".venv/bin/python3 tools/coop/hexdiff.py {unit} --all"
    if not renames:
        return base
    flags = " ".join(f"--pair-alias {shlex.quote(r)}" for r in renames)
    return f"{base} {flags}"


def _diagnosis_section(
    diagnosis: Sequence[Mapping[str, object]] | None,
    *,
    task: str | None = None,
) -> str:
    if not diagnosis:
        return ""
    title = next(
        (str(e["plan_title"]) for e in diagnosis if e.get("plan_title")),
        "Plan diagnosis (byte-identical residual)",
    )
    rule = _sub_task(
        next(
            (str(e["plan_rule"]) for e in diagnosis if e.get("plan_rule")),
            PLAN_RULE,
        ),
        task,
    )
    acceptance = _sub_task(
        next(
            (str(e["plan_acceptance"]) for e in diagnosis if e.get("plan_acceptance")),
            "every target function below must reach `✓` via `hexdiff` "
            "(and no existing `✓` in the unit may regress).",
        ),
        task,
    )
    renames_file = f"/tmp/xb/plans/{task or '<task>'}.renames"
    lines = [
        f"## {title}",
        "",
        f"- **Plan rule:** {rule}",
        f"- **Acceptance criterion:** {acceptance}",
        f"- Edit ONLY the files listed under \"Files\" above. Do NOT edit `config/` "
        f"(for planned symbol renames, write `old=new` one per line to `{renames_file}` "
        f"and verify locally with `hexdiff.py ... --all --pair-alias OLD=NEW ...`). "
        f"If a proposed edit requires changing another file outside \"Files\" "
        f"(such as `configure.py`, another TU, or a hub/reserved header) and "
        f"the function cannot reach `✓` without it, stop and report `BLOCKED <class>: <what>`.",
    ]
    for rc, summary, edits, evidence, collateral, syms in group_diagnosis(diagnosis):
        sym_hdr = ", ".join(f"`{s}`" for s in syms) if syms else "target"
        lines.append("")
        lines.append(f"### `{rc}` ({sym_hdr})")
        lines.append(f"- **Root cause:** `{rc}`")
        if summary:
            lines.append(f"- **Summary:** {_sub_task(summary, task)}")
        if edits:
            lines.append("- **Proposed edit(s):**")
            for ed in edits:
                lines.append(f"  - `{ed['file']}`: {_sub_task(ed['action'], task)}")
        if evidence:
            lines.append("- **Evidence:**")
            for ev in evidence:
                lines.append(f"  - {_sub_task(ev, task)}")
        else:
            lines.append("- **Evidence:** (none recorded; see summary)")
        if collateral:
            lines.append(f"- **Collateral note:** {_sub_task(collateral, task)}")
    return "\n".join(lines) + "\n\n"


def _diagnosis_hub_limit(
    diagnosis: Sequence[Mapping[str, object]] | None,
    hub_limit: int | None,
) -> int:
    if hub_limit is not None:
        return int(hub_limit)
    if diagnosis:
        for entry in diagnosis:
            val = entry.get("hub_includer_threshold")
            if val is not None:
                return int(val)
    return HUB_INCLUDER_LIMIT


def _unit_slug(unit: str) -> str:
    return re.sub(r"[^A-Za-z0-9._-]+", "_", unit.removeprefix("main/")).strip("_") or "unit"


def _is_cleanup_task(
    diagnosis: Sequence[Mapping[str, object]] | None,
    target_counters: Sequence[str] | None = None,
) -> bool:
    """Return True if this task belongs to a cleanup pool (must not change bytes)."""
    if target_counters and any(str(c).strip() for c in target_counters):
        return True
    if not diagnosis:
        return False
    for entry in diagnosis:
        tcs = entry.get("target_counters")
        if isinstance(tcs, Sequence) and not isinstance(tcs, str) and any(str(c).strip() for c in tcs):
            return True
        if str(entry.get("plan_kind") or "").strip() == "cleanup":
            return True
    return False


def _sp_disp(asm: str) -> str | None:
    m = _SP_DISP_RE.search(asm)
    if m:
        return m.group(1)
    m = _ADDI_SP_RE.match(asm)
    if m:
        return m.group(1)
    return None


def classify_oracle_residuals(
    diff_text: str,
    diagnosis: Sequence[Mapping[str, object]] | None = None,
) -> tuple[str, ...]:
    """Classify which compiler-oracle residual classes apply to one function diff.

    Returns an ordered tuple drawn from
    ``("regalloc", "stack_frame", "inlining", "scheduling")``.
    """
    classes: set[str] = set()

    structural: int | None = None
    reg_swap: int | None = None
    r_size: int | None = None
    d_size: int | None = None

    sm = _HEXDIFF_SUMMARY_RE.search(diff_text)
    if sm:
        structural = int(sm.group(1))
        reg_swap = int(sm.group(2))
        r_size = int(sm.group(3), 16)
        d_size = int(sm.group(4), 16)
    else:
        wm = _SIZE_MISMATCH_RE.search(diff_text)
        if wm:
            r_size = int(wm.group(1), 16)
            d_size = int(wm.group(2), 16)

    size_mismatch = r_size is not None and d_size is not None and r_size != d_size

    parsed_lines = 0
    r_bl = 0
    d_bl = 0
    r_frame_sizes: list[str] = []
    d_frame_sizes: list[str] = []
    mismatched_pairs: list[tuple[str, str]] = []
    mismatched_mnems: list[tuple[str, str]] = []
    sp_offset_diff = 0
    pure_sp_offset_diff = 0
    real_reg_diff = 0

    for raw_line in diff_text.splitlines():
        if "+0x" not in raw_line:
            continue
        mb = _DIFF_BOTH_RE.match(raw_line)
        if mb:
            parsed_lines += 1
            r_hex, r_asm, d_hex, d_asm = mb.group(2), mb.group(3).strip(), mb.group(4), mb.group(5).strip()
            r_mnem = r_asm.split()[0] if r_asm else ""
            d_mnem = d_asm.split()[0] if d_asm else ""
            if r_mnem == "bl":
                r_bl += 1
            if d_mnem == "bl":
                d_bl += 1
            ms = _STWU_SP_RE.match(r_asm)
            if ms:
                r_frame_sizes.append(ms.group(1))
            ms = _STWU_SP_RE.match(d_asm)
            if ms:
                d_frame_sizes.append(ms.group(1))
            if r_hex.upper() != d_hex.upper():
                mismatched_pairs.append((r_asm, d_asm))
                mismatched_mnems.append((r_mnem, d_mnem))
                if r_mnem and r_mnem == d_mnem:
                    r_sp = _sp_disp(r_asm)
                    d_sp = _sp_disp(d_asm)
                    r_regs = _REG_TOKEN_RE.findall(r_asm)
                    d_regs = _REG_TOKEN_RE.findall(d_asm)
                    if r_sp is not None and d_sp is not None and r_sp != d_sp:
                        sp_offset_diff += 1
                        if r_regs == d_regs:
                            pure_sp_offset_diff += 1
                    if r_regs != d_regs:
                        real_reg_diff += 1
            continue
        md = _DIFF_DECOMP_ONLY_RE.match(raw_line)
        if md:
            parsed_lines += 1
            d_asm = md.group(3).strip()
            d_mnem = d_asm.split()[0] if d_asm else ""
            if d_mnem == "bl":
                d_bl += 1
            ms = _STWU_SP_RE.match(d_asm)
            if ms:
                d_frame_sizes.append(ms.group(1))
            continue
        mr = _DIFF_RETAIL_ONLY_RE.match(raw_line)
        if mr:
            parsed_lines += 1
            r_asm = mr.group(3).strip()
            r_mnem = r_asm.split()[0] if r_asm else ""
            if r_mnem == "bl":
                r_bl += 1
            ms = _STWU_SP_RE.match(r_asm)
            if ms:
                r_frame_sizes.append(ms.group(1))

    if r_frame_sizes != d_frame_sizes or sp_offset_diff > 0:
        classes.add("stack_frame")

    if size_mismatch and r_bl != d_bl:
        classes.add("inlining")

    is_exact_order_only = False
    if not size_mismatch and mismatched_pairs:
        if Counter(r for r, _ in mismatched_pairs) == Counter(d for _, d in mismatched_pairs):
            is_exact_order_only = True
            classes.add("scheduling")
        elif (structural or 0) > 0 and (
            Counter(r for r, _ in mismatched_mnems) == Counter(d for _, d in mismatched_mnems)
        ):
            classes.add("scheduling")

    if not size_mismatch and not is_exact_order_only:
        st_count = structural if structural is not None else 0
        rs_count = reg_swap if reg_swap is not None else 0
        if parsed_lines > 0:
            if real_reg_diff > 0 and (st_count == 0 or real_reg_diff >= st_count):
                classes.add("regalloc")
            elif rs_count > 0 and st_count == 0 and pure_sp_offset_diff == 0 and sp_offset_diff == 0:
                classes.add("regalloc")
        elif rs_count > 0 and (st_count == 0 or rs_count >= st_count):
            classes.add("regalloc")

    for entry in diagnosis or ():
        rc = str(entry.get("root_cause") or "").strip().lower()
        title = str(entry.get("plan_title") or "").strip().lower()
        summary = str(entry.get("summary") or "").strip().lower()
        if rc.startswith(_REGALLOC_DIAG_PREFIXES) or "register-allocation" in title:
            classes.add("regalloc")
        if "stack_frame" in rc or "stack frame" in summary or "frame size" in summary:
            classes.add("stack_frame")
        if "inline" in rc:
            classes.add("inlining")
        if "schedule" in rc:
            classes.add("scheduling")

    order = ("regalloc", "stack_frame", "inlining", "scheduling")
    return tuple(c for c in order if c in classes)


def _oracle_section(
    unit: str,
    sym_diffs: Sequence[tuple[str, str]],
    *,
    diagnosis: Sequence[Mapping[str, object]] | None = None,
    target_counters: Sequence[str] | None = None,
) -> str:
    """Render a '## Compiler oracle' section when residuals warrant it.

    Returns ``''`` for cleanup-pool tasks (``target_counters`` set) or when no
    symbol matches regalloc / stack-frame / inlining / scheduling residuals.
    """
    if _is_cleanup_task(diagnosis, target_counters):
        return ""
    unit_clean = unit.removeprefix("main/")
    slug = _unit_slug(unit_clean)
    diag_by_sym: dict[str, list[Mapping[str, object]]] = {}
    for entry in diagnosis or ():
        s = str(entry.get("symbol") or "").strip()
        if s:
            diag_by_sym.setdefault(s, []).append(entry)

    per_sym: list[tuple[str, tuple[str, ...]]] = []
    for sym, diff_text in sym_diffs:
        sym_diag = diag_by_sym.get(sym) if diag_by_sym else diagnosis
        res = classify_oracle_residuals(diff_text, sym_diag)
        if res:
            per_sym.append((sym, res))
    if not per_sym:
        return ""

    u_q = shlex.quote(unit_clean)
    trace_path = f"/tmp/xb/traces/{slug}.trace"
    cmd_lines: list[str] = []
    need_explain_note = False
    for sym, res in per_sym:
        s_q = shlex.quote(sym)
        if "regalloc" in res:
            cmd_lines.append(f"    .venv/bin/python3 tools/coop/regalloc_capture.py {u_q} {s_q}")
            need_explain_note = True
        if any(k in res for k in ("stack_frame", "inlining", "scheduling")):
            sched_flag = " --schedule" if "scheduling" in res else ""
            cmd_lines.append(
                f"    .venv/bin/python3 {ORACLE_CAPTURE_SCRIPT} "
                f"--unit {u_q} --out-trace {shlex.quote(trace_path)} "
                f"--analyze --function {s_q}{sched_flag}"
            )
    if need_explain_note:
        cmd_lines.append(
            f"    # batch/TSV coloring explanation: "
            f".venv/bin/python3 tools/coop/regalloc_explain.py --unit-filter {u_q}"
        )

    if len(per_sym) == 1:
        sym, res = per_sym[0]
        detected = f"Detected residual(s) for `{sym}`: " + ", ".join(f"`{r}`" for r in res) + "."
    else:
        parts = [f"`{sym}` (" + ", ".join(f"`{r}`" for r in res) + ")" for sym, res in per_sym]
        detected = "Detected residual(s): " + "; ".join(parts) + "."

    all_res = {r for _, res in per_sym for r in res}
    fields: list[str] = []
    if "regalloc" in all_res:
        fields.append("`regalloc_capture.py` snapshot / `regalloc_explain.py` coloring graph")
    if "stack_frame" in all_res:
        fields.append("`frame` (r1 local offsets) & `layout` (band sizes)")
    if "inlining" in all_res:
        fields.append("`inlining` (cost/threshold/reason)")
    if "scheduling" in all_res:
        fields.append("`schedule` (per-block instruction order)")
    inspect_note = "Inspect MWCC's actual decisions (" + "; ".join(fields) + "):"

    return (
        "## Compiler oracle (diagnostic only)\n\n"
        f"{detected}\n"
        f"{inspect_note}\n\n"
        + "\n".join(cmd_lines)
        + "\n\n"
        "- **Diagnostic only:** always verify real byte matches with `tools/coop/hexdiff.py` "
        "(the Docker detour skips `sjiswrap.exe` on non-ASCII source).\n"
        "- Pass full unit paths to `--unit`. Never modify `build/compilers/`, never run "
        "`mwcceppc.exe` on the host, and never attach `lldb`/`gdb` to `wibo` on the host.\n\n"
    )


def build_unit(
    unit: str,
    symbols: list[str],
    task: str,
    *,
    counts: Mapping[str, int] | None = None,
    diagnosis: Sequence[Mapping[str, object]] | None = None,
    hub_limit: int | None = None,
    target_counters: Sequence[str] | None = None,
) -> str:
    """Build a single pack for a multi-function TU task (unit mode or plan pool).

    Emits the class/header declarations and includes once, then one source +
    hexdiff section per function.
    """
    unit = unit.removeprefix("main/")
    src_path = _source_for(unit)
    src = src_path.read_text(encoding="utf-8", errors="replace") if src_path else ""
    hdr = _header_for(src_path, ROOT)
    hdr_text = hdr.read_text(encoding="utf-8", errors="replace") if (hdr and hdr.is_file()) else ""
    eff_hub_limit = _diagnosis_hub_limit(diagnosis, hub_limit)
    files, hub_hdr, hub_includers = owned_files(unit, root=ROOT, hub_limit=eff_hub_limit, counts=counts)
    extra_owned: list[str] = []
    blocked_defs: list[tuple[str, str, int]] = []
    sym_defs: dict[str, tuple[str, str]] = {}
    if src_path is not None:
        extra_owned, blocked_defs, sym_defs = resolve_symbol_def_headers(
            src_path, symbols, root=ROOT, hub_limit=eff_hub_limit, counts=counts, src_text=src,
        )
        for h in extra_owned:
            if h not in files:
                files.append(h)
    incl = "\n".join(l for l in src.splitlines() if l.startswith("#include"))
    rel = files[0] if files else "?"
    hdr_rel = str(hdr.resolve().relative_to(ROOT.resolve())) if (hdr and hdr.is_file()) else None
    cls_decls = header_class_decls(hdr_text)

    fn_sections: list[str] = []
    sym_diffs: list[tuple[str, str]] = []
    for idx, sym in enumerate(symbols, 1):
        def_rel, raw_body = sym_defs.get(sym, (None, ""))
        if raw_body and def_rel and def_rel != rel:
            body = f"// Defined in {def_rel}\n{raw_body}"
        else:
            body = raw_body or "(not found by name; search the file)"
        note = _premangled_note(sym, body)
        diff_text = _hexdiff(unit, sym)
        sym_diffs.append((sym, diff_text))
        fn_sections.append(
            f"## Function {idx}/{len(symbols)}: `{sym}`\n\n"
            f"### Current decomp source\n{note}\n"
            f"```cpp\n{body}\n```\n\n"
            f"### Retail vs decomp (left = retail, right = decomp)\n\n"
            f"```\n{diff_text}\n```"
        )

    cls_block = (
        f"## Class / header declarations ({hdr_rel})\n\n```cpp\n{cls_decls}\n```\n\n"
        if cls_decls
        else ""
    )
    diag_block = _diagnosis_section(diagnosis, task=task)
    oracle_block = _oracle_section(
        unit, sym_diffs, diagnosis=diagnosis, target_counters=target_counters,
    )
    diag_renames = _diagnosis_renames(diagnosis)
    all_cmd = _all_check_cmd(unit, diag_renames)
    check_cmds = "\n".join(
        f"    .venv/bin/python3 tools/coop/hexdiff.py {unit} --symbol {sym}"
        for sym in symbols
    )
    if diagnosis:
        custom_acc = next((str(e["plan_acceptance"]) for e in diagnosis if e.get("plan_acceptance")), None)
        if custom_acc:
            custom_acc = _sub_task(custom_acc, task)
            check_hdr = "## Check yourself (acceptance criterion: see Plan rule above)"
            deliverable = (
                f"Apply the TU-wide edits described above. Acceptance criterion: {custom_acc} "
                f"Do NOT report `DONE` unless all criteria hold; report "
                f"`PARTIAL {task}: <summary>` or `BLOCKED {task}: <class>: <what>` if blocked "
                f"(where class is one of `regalloc`, `schedule`, `type-missing`, "
                f"`callee-signature`, `data-layout`, `inline-unknown`, `other: <one line>`). "
                f"Leave the edit in the working tree. Do NOT run `tools.coop.land` yourself (it judges "
                f"the whole tree); the orchestrator harvests your edit and lands it."
            )
        else:
            check_hdr = "## Check yourself (acceptance criterion: every target function must show ✓)"
            deliverable = (
                f"Work through the {len(symbols)} function(s) above in this TU. Acceptance criterion: "
                f"each target function must reach `✓` via `hexdiff` without regressing any existing `✓`. "
                f"Do NOT report `DONE` unless every target function is `✓` via `hexdiff`; report "
                f"`PARTIAL {task}: <summary>` if only a subset reached `✓` without regressions, or "
                f"`BLOCKED {task}: <class>: <what>` if a fix cannot be completed within your owned files "
                f"and rules (where class is one of `regalloc`, `schedule`, `type-missing`, "
                f"`callee-signature`, `data-layout`, `inline-unknown`, `other: <one line>`). "
                f"Leave the edit in the working tree. Do NOT run `tools.coop.land` yourself (it judges "
                f"the whole tree); the orchestrator harvests your edit and lands it."
            )
    else:
        check_hdr = "## Check yourself"
        deliverable = (
            f"Work through the {len(symbols)} function(s) above in this TU. Partial progress\n"
            f"(e.g. matching 1 or 2 functions without regressing any existing ✓) lands cleanly;\n"
            f"say which functions matched and what remains. Leave the edit in the working tree\n"
            f"and reply with: `DONE {task}: <summary>`, `PARTIAL {task}: <summary>`, or\n"
            f"`BLOCKED {task}: <class>: <what>` where class is one of `regalloc` (only\n"
            f"reg-swaps left), `schedule` (instruction order only), `type-missing` (needs a\n"
            f"hub-header or missing class/member), `callee-signature` (a callee's declaration\n"
            f"in another file is wrong), `data-layout` (literal/pool/rodata order),\n"
            f"`inline-unknown` (an inline helper is missing), `other: <one line>`.\n"
            f"Do NOT run `tools.coop.land` yourself (it judges the whole tree); the\n"
            f"orchestrator harvests your edit and lands it."
        )
    from tools.coop.land import shapes  # late: shapes imports ledger
    return f"""# Task {task}: finish unit `{unit}` ({len(symbols)} function(s))

{RULES}
{shapes.pack_section()}{_files_section(files, hub_hdr, hub_includers, hub_limit=eff_hub_limit, blocked_defs=blocked_defs)}

Includes of {rel}:
```
{incl}
```

{cls_block}{diag_block}{chr(10).join(s + chr(10) for s in fn_sections)}
{oracle_block}{check_hdr}

{check_cmds}
    {all_cmd}   # nothing else may regress

## Deliverable

{deliverable}
"""


def build(
    unit: str,
    symbol: str,
    task: str,
    *,
    counts: Mapping[str, int] | None = None,
    diagnosis: Sequence[Mapping[str, object]] | None = None,
    hub_limit: int | None = None,
    target_counters: Sequence[str] | None = None,
) -> str:
    symbols = [s.strip() for s in symbol.split(",") if s.strip()]
    if len(symbols) > 1:
        return build_unit(
            unit, symbols, task,
            counts=counts, diagnosis=diagnosis, hub_limit=hub_limit,
            target_counters=target_counters,
        )
    sym = symbols[0] if symbols else symbol
    unit = unit.removeprefix("main/")
    src_path = _source_for(unit)
    src = src_path.read_text(encoding="utf-8", errors="replace") if src_path else ""
    hdr = _header_for(src_path, ROOT)
    hdr_text = hdr.read_text(encoding="utf-8", errors="replace") if (hdr and hdr.is_file()) else ""
    hdr_rel = str(hdr.resolve().relative_to(ROOT.resolve())) if (hdr and hdr.is_file()) else None
    cls_decls = header_class_decls(hdr_text)
    cls_block = (
        f"## Class / header declarations ({hdr_rel})\n\n```cpp\n{cls_decls}\n```\n\n"
        if cls_decls
        else ""
    )
    diag_block = _diagnosis_section(diagnosis, task=task)
    diag_renames = _diagnosis_renames(diagnosis)
    all_cmd = _all_check_cmd(unit, diag_renames)
    eff_hub_limit = _diagnosis_hub_limit(diagnosis, hub_limit)
    files, hub_hdr, hub_includers = owned_files(unit, root=ROOT, hub_limit=eff_hub_limit, counts=counts)
    extra_owned: list[str] = []
    blocked_defs: list[tuple[str, str, int]] = []
    sym_defs: dict[str, tuple[str, str]] = {}
    if src_path is not None:
        extra_owned, blocked_defs, sym_defs = resolve_symbol_def_headers(
            src_path, [sym], root=ROOT, hub_limit=eff_hub_limit, counts=counts, src_text=src,
        )
        for h in extra_owned:
            if h not in files:
                files.append(h)
    rel = files[0] if files else "?"
    def_rel, raw_body = sym_defs.get(sym, (None, ""))
    if raw_body and def_rel and def_rel != rel:
        body = f"// Defined in {def_rel}\n{raw_body}"
    else:
        body = raw_body or "(not found by name; search the file)"
    note = _premangled_note(sym, body)
    incl = "\n".join(l for l in src.splitlines() if l.startswith("#include"))
    diff_text = _hexdiff(unit, sym)
    oracle_block = _oracle_section(
        unit, [(sym, diff_text)], diagnosis=diagnosis, target_counters=target_counters,
    )
    if diagnosis:
        custom_acc = next((str(e["plan_acceptance"]) for e in diagnosis if e.get("plan_acceptance")), None)
        if custom_acc:
            custom_acc = _sub_task(custom_acc, task)
            check_hdr = "## Check yourself (acceptance criterion: see Plan rule above)"
            deliverable = (
                f"Apply the TU-wide edits described above. Acceptance criterion: {custom_acc} "
                f"Do NOT report `DONE` unless all criteria hold; if blocked within your owned files "
                f"and rules, leave no hacky workaround and reply with "
                f"`BLOCKED {task}: <class>: <what>` (where class is one of `regalloc`, `schedule`, "
                f"`type-missing`, `callee-signature`, `data-layout`, `inline-unknown`, `other: <one line>`). "
                f"Leave the edit in the working tree and reply with `DONE {task}: <summary>`, "
                f"`PARTIAL {task}: <summary>`, or `BLOCKED {task}: <class>: <what>`. Do NOT run "
                f"`tools.coop.land` yourself (it judges the whole tree, including other agents' unfinished "
                f"work); the orchestrator harvests your edit and lands it."
            )
        else:
            check_hdr = "## Check yourself (acceptance criterion: target function must show ✓)"
            deliverable = (
                f"Acceptance criterion: `{sym}` must reach `✓` via `hexdiff` without regressing any "
                f"existing `✓`. Do NOT report `DONE` unless `{sym}` is `✓` via `hexdiff`; if it cannot "
                f"reach `✓` within your owned files and rules, leave no hacky workaround and reply with "
                f"`BLOCKED {task}: <class>: <what>` (where class is one of `regalloc`, `schedule`, "
                f"`type-missing`, `callee-signature`, `data-layout`, `inline-unknown`, `other: <one line>`). "
                f"Leave the edit in the working tree and reply with `DONE {task}: <summary>`, "
                f"`PARTIAL {task}: <summary>`, or `BLOCKED {task}: <class>: <what>`. Do NOT run "
                f"`tools.coop.land` yourself (it judges the whole tree, including other agents' unfinished "
                f"work); the orchestrator harvests your edit and lands it."
            )
    else:
        check_hdr = "## Check yourself"
        deliverable = (
            f"Leave the edit in the working tree and reply with: `DONE {task}: <summary>`,\n"
            f"`PARTIAL {task}: <summary>`, or `BLOCKED {task}: <class>: <what>` where class is\n"
            f"one of `regalloc` (only reg-swaps left), `schedule` (instruction order only),\n"
            f"`type-missing` (needs a hub-header or missing class/member), `callee-signature`\n"
            f"(a callee's declaration in another file is wrong), `data-layout`\n"
            f"(literal/pool/rodata order), `inline-unknown` (an inline helper is missing),\n"
            f"`other: <one line>`.  Partial progress that does not reach ✓ still lands if\n"
            f"nothing regressed; say what changed.  Do NOT run `tools.coop.land` yourself\n"
            f"(it judges the whole tree, including other agents' unfinished work); the\n"
            f"orchestrator harvests your edit and lands it."
        )
    from tools.coop.land import shapes  # late: shapes imports ledger
    return f"""# Task {task}: match `{sym}` in `{unit}`

{RULES}
{shapes.pack_section()}{_files_section(files, hub_hdr, hub_includers, hub_limit=eff_hub_limit, blocked_defs=blocked_defs)}

Includes of {rel}:
```
{incl}
```

{cls_block}{diag_block}## Current decomp source
{note}
```cpp
{body}
```

## Retail vs decomp (left = retail, right = decomp)

```
{diff_text}
```

{oracle_block}{check_hdr}

    .venv/bin/python3 tools/coop/hexdiff.py {unit} --symbol {sym}
    {all_cmd}   # nothing else may regress

## Deliverable

{deliverable}
"""


def main(argv: list[str]) -> int:
    import argparse
    ap = argparse.ArgumentParser(prog="python -m tools.coop.land pack")
    ap.add_argument("unit")
    ap.add_argument("symbol")
    ap.add_argument("--task", default=None)
    ap.add_argument("--out", default="/tmp/xb/packs")
    a = ap.parse_args(argv)
    task = a.task or re.sub(r"[^A-Za-z0-9]+", "-", a.symbol)[:40].strip("-").upper()
    out = Path(a.out)
    out.mkdir(parents=True, exist_ok=True)
    p = out / f"{task}.md"
    p.write_text(build(a.unit, a.symbol, task))
    print(p)
    return 0
