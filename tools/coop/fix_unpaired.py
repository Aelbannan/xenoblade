#!/usr/bin/env python3
"""Classify and faithfully fix objdiff-unpaired functions.

Reads unpaired functions from ``tools/coop/objdiff_unpaired.py`` (or a saved
``--unpaired-json`` dump), classifies each row into one of five classes:

  (a) c_linkage             Retail is unmangled; decomp is C++-mangled with the
                            same base name (subkinds: free_fn, member_or_ns).
  (b) name_drift            Plain name suffix/alias (e.g. ``start`` <->
                            ``start_8003A784``) or compiler-generated counter.
  (c) double_mangled        Pre-mangled stub compiled without extern "C".
  (d) sig_or_class_mismatch Both C++-mangled (or ctor/dtor/MI-thunk) with a
                            signature, class, template-arg, or thunk mismatch.
  (e) no_unique_decomp      No unique decomp symbol (None, or false pairing to
                            a decomp symbol owned by another retail symbol).
      already_paired        Stale report row: exact retail symbol already
                            exists in the current decomp object.

Fix direction is chosen from evidence, never by default:
  * Xenoblade Wii's retail DOL has no symbol table; game/engine names in
    ``config/*/symbols.txt`` (``kyoshin``, ``monolib``) are placeholders from
    dtk splitting and earlier passes unless anchored by C-library/VM-plugin
    tables or live external ``extern "C"`` callers.
  * Authoritative C names (known C libraries: CriWare/RVL_SDK/PowerPC_EABI,
    VM script plugins under ``kyoshin/plugin/``, or free functions with live
    external ``extern "C"`` callers) -> ``add_extern_c`` (or ``rename_source``
    for class (b) drift), subject to all ``fix_linkage.py`` guards.
  * Guessed/placeholder names for C++ members/namespaces or C++ free functions
    with no external ``extern "C"`` callers -> ``rename_symbols_txt`` via
    ``tools/coop/faithful/rename_syms.py`` (preserves clean C++ linkage without
    adding ``extern "C"`` debt).
  * Classes (c) and (d) -> routed to ``tools/coop/memberize_bulk.py`` /
    ``tools/coop/symbol_fn_rename.py`` or reported only; signatures are never
    invented.

Safety invariants enforced on ``--apply``:
  * Reuses ``fix_linkage.py`` guards (header-declared names, same-file
    declarations, ``extern "C"`` already present, revert on compile errors or
    removed retail symbols).
  * Verifies object ``.text`` bytes are strictly identical before and after
    with ``tools/coop/lib/objread.py`` (no codegen changes).
  * Builds and checks via ``tools/coop/hexdiff.py`` (repo-wide build lock) and
    reverts automatically if any previously ``✓`` function regresses.

Usage:
  .venv/bin/python3 tools/coop/fix_unpaired.py [--dry] [--out /tmp/xb/linkage/plan.json]
  .venv/bin/python3 tools/coop/fix_unpaired.py --apply --units u1,u2,...
"""

from __future__ import annotations

import argparse
import collections
import hashlib
import importlib.util
import json
import re
import subprocess
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Callable, Mapping, Sequence

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import fix_linkage  # noqa: E402
from tools.coop.lib import objread  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.project import Project  # noqa: E402
from tools.coop.lib.symbols_lock import symbols_edit_lock  # noqa: E402
from tools.coop.objdiff_unpaired import collect_unpaired  # noqa: E402
from tools.ppc_equivalence.elf_symbols import list_code_functions as list_text_functions  # noqa: E402

DEFAULT_REPORT_CANDIDATES = (
    Path("build/us/checkpoints/report_last.json"),
    Path("build/us/report.json"),
)
DEFAULT_PLAN_OUT = Path("/tmp/xb/linkage/plan.json")

# Known authoritative-C library unit prefixes (under main/ or bare).
C_LIB_PREFIXES = (
    "CriWare/",
    "RVL_SDK/",
    "PowerPC_EABI_Support/",
)
# Known authoritative-C++ middleware prefixes.
CPP_LIB_PREFIXES = (
    "nw4r/",
)

# Regexes for MWCC symbol shapes.
_MANGLED_TAIL_RE = re.compile(r"^(?:Q\d+\d+[A-Za-z_]|(?:\d+[A-Za-z_])|F)")
_DOUBLE_MANGLED_RE = re.compile(
    r"__(?:Q\d|\d+[A-Za-z_]|F).*__(?:Q\d|\d+[A-Za-z_]|F)"
)
_MI_THUNK_RE = re.compile(r"^@\d+@")
_ARRAY_DTOR_RE = re.compile(r"^__arraydtor\$\d+$")
_ADDR_SUFFIX_RE = re.compile(r"^(.+)_([0-9A-Fa-f]{4,8})$")
_SINIT_RE = re.compile(r"^sinit_[0-9A-Fa-f]{8}$")
_SYM_LINE_RE = re.compile(
    r"^(\S+)\s*=\s*(\.\w+|extab\w*):(0x[0-9A-Fa-f]+);(.*)$"
)

# C/C++ scanning regexes.
_BLOCK_COMMENT_RE = re.compile(r"/\*.*?\*/", re.S)
_LINE_COMMENT_RE = re.compile(r"//[^\n]*")
_CONTROL_KEYWORDS = frozenset({
    "if", "else", "for", "while", "switch", "return", "case", "goto",
    "sizeof", "typedef", "using", "throw", "new", "delete", "catch",
})
_TYPE_QUAL_OR_SPEC = (
    r"(?:extern\s+\"C\"\s+|extern\s+|static\s+|inline\s+|__inline\s+|"
    r"virtual\s+|const\s+|volatile\s+|unsigned\s+|signed\s+|"
    r"struct\s+|class\s+|enum\s+)*"
)
_RET_TYPE = r"(?:[A-Za-z_][\w:<>]*(?:\s*[\*&])*)"

SOURCE_SUFFIXES = (".cpp", ".c", ".cp", ".cc", ".cxx")
HEADER_SUFFIXES = (".h", ".hpp", ".hh", ".hxx")
SCAN_ROOTS = ("src", "include", "libs/monolib", "libs/nw4r", "libs/CriWare", "libs/RVL_SDK")


@dataclass
class SymbolInfo:
    """One parsed symbol entry from config/<region>/symbols.txt."""

    name: str
    section: str
    address: int
    attrs: str

    @property
    def is_local(self) -> bool:
        return "scope:local" in self.attrs

    @property
    def is_function(self) -> bool:
        return "type:function" in self.attrs


@dataclass
class SourceIndex:
    """Repository-wide declaration and reference index for guard/evidence checks."""

    # symbol -> set of repo-relative paths
    cpp_header_decls: dict[str, set[str]] = field(default_factory=lambda: collections.defaultdict(set))
    extc_header_decls: dict[str, set[str]] = field(default_factory=lambda: collections.defaultdict(set))
    extc_source_decls: dict[str, set[str]] = field(default_factory=lambda: collections.defaultdict(set))
    c_file_refs: dict[str, set[str]] = field(default_factory=lambda: collections.defaultdict(set))
    any_refs: dict[str, set[str]] = field(default_factory=lambda: collections.defaultdict(set))


@dataclass
class PlanRow:
    """Classification, evidence, and proposed fix for one unpaired function."""

    unit: str
    symbol: str
    decomp_symbol: str | None
    address: int | None
    phantom: bool
    complete: bool
    row_class: str
    subkind: str
    fix_type: str
    fix_direction: str
    reason: str
    evidence: dict[str, Any] = field(default_factory=dict)
    guard_blocked: str | None = None
    source_path: str | None = None
    header_path: str | None = None


# ---------------------------------------------------------------------------
# Pure helpers: symbol classification and C/C++ line inspection
# ---------------------------------------------------------------------------

def _strip_comments_preserve_lines(text: str) -> str:
    """Replace comments with spaces while preserving newline counts."""
    def _blank(m: re.Match[str]) -> str:
        return "".join("\n" if ch == "\n" else " " for ch in m.group(0))
    return _LINE_COMMENT_RE.sub(_blank, _BLOCK_COMMENT_RE.sub(_blank, text))


def is_mangled_mwcc(name: str) -> bool:
    """True if *name* carries MWCC C++ mangling, ctor/dtor, or MI-thunk syntax."""
    if _MI_THUNK_RE.match(name):
        return True
    if name.startswith("__ct__") or name.startswith("__dt__") or name.startswith("__op"):
        return True
    if "__" not in name:
        return False
    # Ignore leading __ (e.g. __fill_mem, __start) unless followed by another __
    idx = name.find("__", 1)
    if idx < 0:
        return False
    tail = name[idx + 2:]
    return bool(_MANGLED_TAIL_RE.match(tail))


def is_double_mangled(retail: str, decomp: str) -> bool:
    """True when *decomp* is a double-mangled pre-mangled stub."""
    if retail == decomp:
        return False
    if _DOUBLE_MANGLED_RE.search(decomp):
        return True
    if "__" in retail and decomp.startswith(retail + "__"):
        tail = decomp[len(retail) + 2:]
        if _MANGLED_TAIL_RE.match(tail):
            return True
    return False


def split_c_vs_cpp(retail: str, decomp: str) -> tuple[bool, str]:
    """Check if (retail, decomp) is an unmangled retail vs C++-mangled decomp pair.

    Returns ``(matched, subkind)`` where ``subkind`` is ``"free_fn"`` or
    ``"member_or_ns"`` when matched, else ``""``.
    """
    if is_mangled_mwcc(retail) or "__" in retail:
        return False, ""
    if not decomp.startswith(retail + "__"):
        return False, ""
    tail = decomp[len(retail) + 2:]
    if not tail:
        return False, ""
    if tail.startswith("F"):
        return True, "free_fn"
    if re.match(r"^(?:Q\d|\d+[A-Za-z_])", tail):
        return True, "member_or_ns"
    return False, ""


def classify_row(
    retail: str,
    decomp: str | None,
    *,
    address: int | None = None,
    retail_symbols_by_name: Mapping[str, Sequence[SymbolInfo]] | None = None,
) -> tuple[str, str]:
    """Classify one unpaired row into ``(row_class, subkind)``.

    Primary classes:
      - ``already_paired``
      - ``no_unique_decomp``      (e)
      - ``double_mangled``        (c)
      - ``c_linkage``             (a)
      - ``name_drift``            (b)
      - ``sig_or_class_mismatch`` (d)
    """
    if decomp is None:
        return "no_unique_decomp", "none_candidate"

    if retail == decomp:
        return "already_paired", "exact_symbol_present"

    # False pairing: decomp_symbol already belongs to a *different* retail
    # symbol in symbols.txt (at another address).
    if retail_symbols_by_name and decomp in retail_symbols_by_name:
        entries = retail_symbols_by_name[decomp]
        if address is None or all(e.address != address for e in entries):
            return "no_unique_decomp", "false_pair_other_retail_symbol"

    if is_double_mangled(retail, decomp):
        if retail.startswith("__ct__") or retail.startswith("__dt__"):
            return "double_mangled", "ct_dt_stub"
        return "double_mangled", "premangled_stub"

    is_c_cpp, subkind = split_c_vs_cpp(retail, decomp)
    if is_c_cpp:
        return "c_linkage", subkind

    if _ARRAY_DTOR_RE.match(retail) and _ARRAY_DTOR_RE.match(decomp):
        return "name_drift", "compiler_arraydtor"

    if not is_mangled_mwcc(retail) and not is_mangled_mwcc(decomp):
        m = _ADDR_SUFFIX_RE.match(decomp)
        if m and m.group(1) == retail:
            return "name_drift", "addr_suffix"
        if decomp.startswith(retail + "_") or retail.startswith(decomp + "_"):
            return "name_drift", "suffix_alias"
        return "name_drift", "alias"

    # Both mangled, or ctor/dtor/MI-thunk/class mismatch.
    if _MI_THUNK_RE.match(retail) or _MI_THUNK_RE.match(decomp):
        return "sig_or_class_mismatch", "mi_thunk_offset"
    if retail.startswith("__ct__") or retail.startswith("__dt__"):
        return "sig_or_class_mismatch", "ctor_dtor_mismatch"
    if "__" in retail and decomp.startswith(retail + "F"):
        return "sig_or_class_mismatch", "retail_missing_params"
    return "sig_or_class_mismatch", "signature_or_class"


def _decl_regex(name: str) -> re.Pattern[str]:
    """Regex matching a C/C++ function prototype declaration for *name* (single- or multi-line)."""
    return re.compile(
        r"(?:^|[;{}])[ \t]*"
        + _TYPE_QUAL_OR_SPEC
        + _RET_TYPE
        + r"\s+(?:[\*&]\s*)?(?<!::)"
        + re.escape(name)
        + r"\s*\([^;{}]*\)\s*(?:const\s*)?;"
    )


def _decl_start_regex(name: str) -> re.Pattern[str]:
    """Regex matching the start of a (possibly multi-line) prototype for *name*."""
    return re.compile(
        r"(?:^|[;{}])[ \t]*"
        + _TYPE_QUAL_OR_SPEC
        + _RET_TYPE
        + r"\s+(?:[\*&]\s*)?(?<!::)"
        + re.escape(name)
        + r"\s*\("
    )


def _is_decl_at_line(clean_lines: Sequence[str], idx: int, name: str, start_pat: re.Pattern[str]) -> bool:
    """True when line *idx* starts a function prototype (ending in `;`, not `{`) for *name*."""
    line = clean_lines[idx]
    m = start_pat.search(line)
    if not m:
        return False
    prefix_tok = m.group(0).lstrip(";{} \t").split()[0] if m.group(0).lstrip(";{} \t") else ""
    if prefix_tok in _CONTROL_KEYWORDS:
        return False
    # Scan from the `(` forward (up to 6 lines) for `;` before `{`.
    tail = line[m.end() - 1:]
    for step in range(6):
        chunk = tail if step == 0 else (clean_lines[idx + step] if idx + step < len(clean_lines) else "")
        if not chunk:
            continue
        semi = chunk.find(";")
        brace = chunk.find("{")
        if semi != -1 and (brace == -1 or semi < brace):
            return True
        if brace != -1:
            return False
    return False


def _def_header_regex(name: str) -> re.Pattern[str]:
    """Regex matching the header line of a free-function definition for *name*."""
    # Disallow `Class::name(` (member def) and call/control statements.
    return re.compile(
        r"^[ \t]*"
        + _TYPE_QUAL_OR_SPEC
        + _RET_TYPE
        + r"\s+(?:[\*&]\s*)?(?<!::)"
        + re.escape(name)
        + r"\s*\("
    )


def find_same_file_decls(lines: Sequence[str], name: str) -> list[int]:
    """Return 0-based line indices of function declarations for *name* in *lines*.

    Unlike ``fix_linkage.declares``, this requires a return type before *name*
    so call sites like ``foo(x);`` or ``obj->foo(x);`` are not false positives,
    and handles multi-line and multiple-per-line prototypes.
    """
    clean_lines = _strip_comments_preserve_lines("\n".join(lines)).split("\n")
    start_pat = _decl_start_regex(name)
    out: list[int] = []
    for i, line in enumerate(clean_lines):
        if name not in line:
            continue
        if _is_decl_at_line(clean_lines, i, name, start_pat):
            out.append(i)
    return out


def _extern_c_block_mask(clean_lines: Sequence[str]) -> list[bool]:
    """Per-line bool: True when the line is inside an ``extern "C" { ... }`` block."""
    in_block = False
    block_depth = 0
    depth = 0
    mask: list[bool] = []
    for line in clean_lines:
        if not in_block and re.search(r'\bextern\s+"C"\s*\{', line):
            in_block = True
            block_depth = depth
        opens = line.count("{")
        closes = line.count("}")
        mask.append(in_block)
        depth += opens - closes
        if in_block and depth <= block_depth:
            in_block = False
    return mask


def find_def_line(lines: Sequence[str], name: str) -> tuple[int | None, bool]:
    """Locate the 0-based definition line for free function *name*.

    Returns ``(line_index, has_extern_c)`` where ``line_index`` is ``None`` if
    not found or ambiguous (>1 free-function definitions with that name).
    """
    clean_lines = _strip_comments_preserve_lines("\n".join(lines)).split("\n")
    extc_mask = _extern_c_block_mask(clean_lines)
    pat = _def_header_regex(name)
    hits: list[tuple[int, bool]] = []
    for i, line in enumerate(clean_lines):
        if name not in line:
            continue
        if not pat.match(line):
            continue
        first_tok = line.strip().split()[0] if line.strip() else ""
        if first_tok in _CONTROL_KEYWORDS:
            continue
        # Confirm body `{` follows before `;` (within this line or next 6 lines).
        found_body = False
        # Inspect text starting at the `(` after name.
        m_name = re.search(r"\b" + re.escape(name) + r"\s*\(", line)
        if not m_name:
            continue
        tail = line[m_name.end() - 1:]
        if ";" in tail and ("{" not in tail or tail.index(";") < tail.index("{")):
            continue
        if "{" in tail:
            found_body = True
        else:
            for j in range(i + 1, min(i + 8, len(clean_lines))):
                s = clean_lines[j].strip()
                if not s:
                    continue
                if "{" in s:
                    if ";" in s and s.index(";") < s.index("{"):
                        break
                    found_body = True
                    break
                if ";" in s:
                    break
        if not found_body:
            continue
        has_extc = (
            extc_mask[i]
            or 'extern "C"' in line
            or (i > 0 and clean_lines[i - 1].strip() == 'extern "C"')
        )
        hits.append((i, has_extc))
    if len(hits) != 1:
        return None, False
    return hits[0]


# ---------------------------------------------------------------------------
# Repository metadata loaders
# ---------------------------------------------------------------------------

def load_symbols_map(path: Path) -> dict[str, list[SymbolInfo]]:
    """Parse ``config/<region>/symbols.txt`` into ``{name: [SymbolInfo, ...]}``."""
    out: dict[str, list[SymbolInfo]] = collections.defaultdict(list)
    if not path.is_file():
        return out
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        m = _SYM_LINE_RE.match(line)
        if not m:
            continue
        out[m.group(1)].append(
            SymbolInfo(
                name=m.group(1),
                section=m.group(2),
                address=int(m.group(3), 16),
                attrs=m.group(4).strip(),
            )
        )
    return out


def load_unit_rule_symbols(path: Path) -> set[str]:
    """Extract identifier tokens referenced in ``tools/postprocess_reloc_names.py``."""
    if not path.is_file():
        return set()
    text = path.read_text(encoding="utf-8", errors="replace")
    return set(re.findall(r'"([A-Za-z_@][A-Za-z0-9_@$<>]*)"', text))


_IDENT_TOKEN_RE = re.compile(r"[A-Za-z_]\w*")


def build_source_index(root: Path, target_names: set[str]) -> SourceIndex:
    """Scan headers and sources for declarations/references of *target_names*.

    Ignores generated ``*.ctx.c`` files.
    """
    idx = SourceIndex()
    if not target_names:
        return idx

    decl_cache: dict[str, re.Pattern[str]] = {}

    for scan_root in SCAN_ROOTS:
        base = root / scan_root
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or ".ctx." in p.name:
                continue
            suf = p.suffix.lower()
            if suf not in SOURCE_SUFFIXES and suf not in HEADER_SUFFIXES:
                continue
            try:
                raw = p.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            found_all = set(_IDENT_TOKEN_RE.findall(raw)) & target_names
            if not found_all:
                continue
            rel = str(p.relative_to(root))
            clean = _strip_comments_preserve_lines(raw)
            clean_lines = clean.split("\n")
            extc_mask = _extern_c_block_mask(clean_lines)
            is_header = suf in HEADER_SUFFIXES
            is_c_file = suf == ".c"

            for i, line in enumerate(clean_lines):
                hits = set(_IDENT_TOKEN_RE.findall(line)) & found_all
                if not hits:
                    continue
                in_extc = extc_mask[i] or ('extern "C"' in line)
                for name in hits:
                    idx.any_refs[name].add(rel)
                    if is_c_file:
                        idx.c_file_refs[name].add(rel)
                    pat = decl_cache.get(name)
                    if pat is None:
                        pat = _decl_start_regex(name)
                        decl_cache[name] = pat
                    if _is_decl_at_line(clean_lines, i, name, pat):
                        if is_header:
                            if in_extc:
                                idx.extc_header_decls[name].add(rel)
                            else:
                                idx.cpp_header_decls[name].add(rel)
                        else:
                            if in_extc:
                                idx.extc_source_decls[name].add(rel)
    return idx


def _norm_unit_prefix(unit: str) -> str:
    return unit[5:] if unit.startswith("main/") else unit


def _is_c_library_unit(unit: str) -> bool:
    u = _norm_unit_prefix(unit)
    return any(u.startswith(p) for p in C_LIB_PREFIXES)


def _is_cpp_library_unit(unit: str) -> bool:
    u = _norm_unit_prefix(unit)
    return any(u.startswith(p) for p in CPP_LIB_PREFIXES)


def _is_plugin_unit(unit: str) -> bool:
    u = _norm_unit_prefix(unit)
    return u.startswith("kyoshin/plugin/")


def _paired_header_for(source_path: Path | None, root: Path) -> Path | None:
    if source_path is None:
        return None
    for ext in (".hpp", ".h"):
        cand = source_path.with_suffix(ext)
        if cand.is_file():
            return cand
    # Also check include/<rel> and libs/<lib>/include/<rel>
    try:
        rel = source_path.relative_to(root)
    except ValueError:
        return None
    parts = rel.parts
    if parts and parts[0] == "src":
        for ext in (".hpp", ".h"):
            cand = root / "include" / Path(*parts[1:]).with_suffix(ext)
            if cand.is_file():
                return cand
    if len(parts) >= 3 and parts[0] == "libs" and parts[2] == "src":
        for ext in (".hpp", ".h"):
            cand = root / "libs" / parts[1] / "include" / Path(*parts[3:]).with_suffix(ext)
            if cand.is_file():
                return cand
    return None


# ---------------------------------------------------------------------------
# Evidence-based fix planner (pure given metadata + source contents)
# ---------------------------------------------------------------------------

def plan_row(
    unit: str,
    raw_row: Mapping[str, Any],
    *,
    source_path: Path | None,
    header_path: Path | None,
    source_lines: Sequence[str] | None,
    root: Path,
    us_symbols: Mapping[str, Sequence[SymbolInfo]],
    other_region_symbols: Mapping[str, Mapping[str, Sequence[SymbolInfo]]] | None = None,
    source_index: SourceIndex,
    unit_rule_symbols: set[str],
) -> PlanRow:
    """Classify one unpaired row and pick the evidence-backed faithful fix."""
    retail = str(raw_row["symbol"])
    decomp = raw_row.get("decomp_symbol")
    addr = raw_row.get("address")
    phantom = bool(raw_row.get("phantom", False))
    complete = bool(raw_row.get("complete", False))

    src_rel = str(source_path.relative_to(root)) if (source_path and source_path.is_relative_to(root)) else (str(source_path) if source_path else None)
    hdr_rel = str(header_path.relative_to(root)) if (header_path and header_path.is_relative_to(root)) else (str(header_path) if header_path else None)

    row_class, subkind = classify_row(
        retail, decomp, address=addr, retail_symbols_by_name=us_symbols
    )

    us_entries = list(us_symbols.get(retail, ()))
    is_unique_in_us = len(us_entries) == 1
    is_local = any(e.is_local for e in us_entries)
    decomp_exists_in_us = bool(decomp and decomp in us_symbols)
    in_unit_rules = retail in unit_rule_symbols

    extc_hdrs = sorted(source_index.extc_header_decls.get(retail, ()))
    cpp_hdrs = sorted(source_index.cpp_header_decls.get(retail, ()))
    extc_srcs = sorted(source_index.extc_source_decls.get(retail, ()))
    other_extc_files = sorted(
        (set(extc_hdrs) | set(extc_srcs)) - ({src_rel} if src_rel else set())
    )
    all_extc_files = sorted(set(extc_hdrs) | set(extc_srcs))
    c_refs = sorted(source_index.c_file_refs.get(retail, ()))

    def _can_rename_symbols_txt() -> tuple[bool, str]:
        if not decomp:
            return False, "no decomp symbol"
        if _SINIT_RE.match(retail):
            return False, "sinit_* static-initializer placeholder (should become compiler __sinit_)"
        if not is_unique_in_us:
            return False, f"retail name appears {len(us_entries)}x in config/us/symbols.txt (ambiguous)"
        if decomp_exists_in_us:
            return False, f"target name {decomp} already exists in config/us/symbols.txt"
        if in_unit_rules:
            return False, "retail name is referenced in tools/postprocess_reloc_names.py UNIT_RULES"
        if all_extc_files:
            return False, f"extern \"C\" declarations exist in {', '.join(all_extc_files[:3])}"
        if c_refs:
            return False, f"referenced from C source {', '.join(c_refs[:3])}"
        # Ensure we won't create duplicate names in EU/JP when rename_syms runs.
        if other_region_symbols:
            for reg, smap in other_region_symbols.items():
                if retail in smap and decomp in smap:
                    return False, f"both {retail} and {decomp} exist in config/{reg}/symbols.txt"
                if retail in smap and len(smap[retail]) > 1:
                    return False, f"retail name appears {len(smap[retail])}x in config/{reg}/symbols.txt"
        return True, "placeholder game/engine symbol with no C-linkage callers"

    def _check_extern_c_guards() -> tuple[str | None, dict[str, Any]]:
        ev: dict[str, Any] = {}
        if is_local and not is_unique_in_us:
            return "scope_local_collision", {"us_count": len(us_entries)}
        if cpp_hdrs:
            return "header_decl", {"cpp_headers": cpp_hdrs[:5]}
        if source_lines is None:
            return "no_source_file", {}
        same_decls = find_same_file_decls(source_lines, retail)
        # Filter out decls that already have extern "C"
        non_extc_decls = [
            ln for ln in same_decls
            if 'extern "C"' not in source_lines[ln]
        ]
        if non_extc_decls:
            return "same_file_decl", {"decl_lines": [ln + 1 for ln in non_extc_decls[:5]]}
        def_idx, already_extc = find_def_line(source_lines, retail)
        if def_idx is None:
            return "no_def_found", {}
        if already_extc:
            return "already_extern_c", {"def_line": def_idx + 1}
        ev["def_line"] = def_idx + 1
        return None, ev

    # --- Dispatch by class ---
    if row_class == "already_paired":
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="none", fix_direction="none",
            reason="decomp object on disk already defines the exact retail symbol (report_last.json stale or 0%-fuzzy)",
            source_path=src_rel, header_path=hdr_rel,
        )

    if row_class == "no_unique_decomp":
        reason = (
            "no candidate symbol in decomp object"
            if subkind == "none_candidate"
            else f"false pairing: decomp symbol {decomp} belongs to another retail symbol in symbols.txt"
        )
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="report_only", fix_direction="none", reason=reason,
            source_path=src_rel, header_path=hdr_rel,
        )

    if row_class == "double_mangled":
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="route_memberize", fix_direction="memberize",
            reason="pre-mangled stub compiled without extern \"C\"; route to memberize_bulk.py / symbol_fn_rename.py (never add extern \"C\" to pre-mangled names)",
            source_path=src_rel, header_path=hdr_rel,
        )

    if row_class == "sig_or_class_mismatch":
        if subkind in ("ctor_dtor_mismatch", "retail_missing_params"):
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="route_memberize", fix_direction="memberize",
                reason=f"{subkind}: route to symbol_fn_rename.py / class conversion (do not invent signatures)",
                source_path=src_rel, header_path=hdr_rel,
            )
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="report_only", fix_direction="none",
            reason=f"{subkind}: requires struct-layout / base-class / signature investigation",
            source_path=src_rel, header_path=hdr_rel,
        )

    if row_class == "name_drift":
        if subkind == "compiler_arraydtor":
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="report_only", fix_direction="none",
                reason="compiler-generated __arraydtor$NNN counter depends on TU declaration order",
                source_path=src_rel, header_path=hdr_rel,
            )
        if subkind == "addr_suffix" and is_local and _is_plugin_unit(unit):
            # e.g. ocThread: scope:local script callbacks suffixed with _8003A784.
            decomp_refs = sorted(source_index.any_refs.get(decomp or "", ()))
            allowed = {p for p in (src_rel, hdr_rel) if p}
            external_refs = [p for p in decomp_refs if p not in allowed]
            if external_refs:
                return PlanRow(
                    unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                    phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                    fix_type="report_guarded", fix_direction="source",
                    guard_blocked="external_refs_to_suffixed",
                    reason=f"suffixed symbol {decomp} referenced outside TU: {', '.join(external_refs[:3])}",
                    source_path=src_rel, header_path=hdr_rel,
                )
            if source_lines is None:
                return PlanRow(
                    unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                    phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                    fix_type="report_guarded", fix_direction="source",
                    guard_blocked="no_source_file",
                    reason="source file not found",
                    source_path=src_rel, header_path=hdr_rel,
                )
            def_idx, _ = find_def_line(source_lines, decomp or "")
            if def_idx is None:
                return PlanRow(
                    unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                    phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                    fix_type="report_guarded", fix_direction="source",
                    guard_blocked="no_def_found",
                    reason=f"definition line for {decomp} not found",
                    source_path=src_rel, header_path=hdr_rel,
                )
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="rename_source", fix_direction="source",
                reason="authoritative scope:local plugin selector name; rename suffixed def to static extern \"C\" in TU and drop non-static header decl",
                evidence={"def_line": def_idx + 1, "scope_local": True, "make_static": True},
                source_path=src_rel, header_path=hdr_rel,
            )
        if _is_c_library_unit(unit) and subkind in ("suffix_alias", "addr_suffix"):
            if source_lines is None:
                guard = "no_source_file"
                def_idx = None
            else:
                def_idx, _ = find_def_line(source_lines, decomp or "")
                guard = None if def_idx is not None else "no_def_found"
            if guard:
                return PlanRow(
                    unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                    phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                    fix_type="report_guarded", fix_direction="source",
                    guard_blocked=guard, reason=f"guarded ({guard})",
                    source_path=src_rel, header_path=hdr_rel,
                )
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="rename_source", fix_direction="source",
                reason="authoritative C-library retail name; rename suffixed definition in source (subject to .text identity check)",
                evidence={"def_line": def_idx + 1, "scope_local": is_local, "make_static": False},
                source_path=src_rel, header_path=hdr_rel,
            )
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="report_only", fix_direction="none",
            reason="name drift without clear authoritative direction; inspect manually",
            source_path=src_rel, header_path=hdr_rel,
        )

    # --- Class (a): c_linkage ---
    assert row_class == "c_linkage"
    if subkind == "member_or_ns":
        # Real C++ class method or namespace function: NEVER add extern "C".
        ok, sym_reason = _can_rename_symbols_txt()
        if ok:
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="rename_symbols_txt", fix_direction="symbols_txt",
                reason=f"decomp is already a C++ member/namespace function; retail name is a stale placeholder ({sym_reason})",
                evidence={"us_unique": is_unique_in_us, "extc_callers": []},
                source_path=src_rel, header_path=hdr_rel,
            )
        fix_type = "report_migrate_callers" if all_extc_files else "report_only"
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type=fix_type, fix_direction="symbols_txt_after_caller_migration" if all_extc_files else "none",
            reason=f"C++ member/namespace function blocked from symbols.txt rename: {sym_reason}",
            evidence={"extc_callers": all_extc_files[:5], "in_unit_rules": in_unit_rules},
            source_path=src_rel, header_path=hdr_rel,
        )

    # subkind == "free_fn": decide between authoritative C linkage (add_extern_c)
    # vs guessed placeholder (rename_symbols_txt).
    is_authoritative_c = (
        _is_c_library_unit(unit)
        or _is_plugin_unit(unit)
        or bool(other_extc_files)
        or bool(c_refs)
    )
    if is_authoritative_c:
        why_c = (
            "known C library" if _is_c_library_unit(unit)
            else "VM script plugin C-ABI callback (yvm2.h)" if _is_plugin_unit(unit)
            else f"live extern \"C\" callers in {', '.join(other_extc_files[:3])}" if other_extc_files
            else f"called from C file {', '.join(c_refs[:3])}"
        )
        guard, ev = _check_extern_c_guards()
        ev["c_authority"] = why_c
        if other_extc_files:
            ev["extc_callers"] = other_extc_files[:5]
        if guard is not None:
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="report_guarded", fix_direction="source",
                guard_blocked=guard,
                reason=f"authoritative C linkage ({why_c}), skipped by guard: {guard}",
                evidence=ev, source_path=src_rel, header_path=hdr_rel,
            )
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="add_extern_c", fix_direction="source",
            reason=f"authoritative C linkage ({why_c}); add extern \"C\" on definition",
            evidence=ev, source_path=src_rel, header_path=hdr_rel,
        )

    # Non-plugin, non-C-lib, no external extern "C" callers:
    # Retail name in config/us/symbols.txt is a guessed placeholder from earlier
    # passes (DOL has no symbols). Keep clean C++ linkage in source and rename
    # the placeholder in symbols.txt.
    if not _is_cpp_library_unit(unit):
        ok, sym_reason = _can_rename_symbols_txt()
        if ok:
            return PlanRow(
                unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
                phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
                fix_type="rename_symbols_txt", fix_direction="symbols_txt",
                reason=f"guessed retail placeholder in C++ TU with no external C callers; rename in symbols.txt instead of adding extern \"C\" debt",
                evidence={"us_unique": is_unique_in_us, "cpp_headers": cpp_hdrs[:3]},
                source_path=src_rel, header_path=hdr_rel,
            )
        return PlanRow(
            unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
            phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
            fix_type="report_only", fix_direction="none",
            reason=f"placeholder free function blocked from symbols.txt rename: {sym_reason}",
            evidence={"in_unit_rules": in_unit_rules, "extc_files": all_extc_files[:5]},
            source_path=src_rel, header_path=hdr_rel,
        )

    return PlanRow(
        unit=unit, symbol=retail, decomp_symbol=decomp, address=addr,
        phantom=phantom, complete=complete, row_class=row_class, subkind=subkind,
        fix_type="report_only", fix_direction="none",
        reason="authoritative C++ library (nw4r) with unmangled retail name; inspect manually",
        source_path=src_rel, header_path=hdr_rel,
    )


# ---------------------------------------------------------------------------
# Source patching primitives (pure, testable on strings)
# ---------------------------------------------------------------------------

def _find_body_end(clean_lines: Sequence[str], def_idx: int) -> int | None:
    """Return 0-based closing-brace line index for the function starting at *def_idx*."""
    brace_depth = 0
    seen_open = False
    for j in range(def_idx, len(clean_lines)):
        opens = clean_lines[j].count("{")
        closes = clean_lines[j].count("}")
        if opens:
            seen_open = True
        brace_depth += opens - closes
        if seen_open and brace_depth <= 0:
            return j
    return None


def _leading_comment_start(lines: Sequence[str], def_idx: int) -> int:
    """Walk back over contiguous single-line comments directly attached to *def_idx*."""
    idx = def_idx
    while idx > 0 and lines[idx - 1].lstrip().startswith("//"):
        idx -= 1
    return idx


def wrap_static_extern_c_groups(
    lines: list[str],
    spans: Sequence[tuple[int, int]],
    *,
    comment: str | None = None,
) -> list[str]:
    """Wrap *spans* ``[(def_idx, end_idx), ...]`` in minimal ``extern "C" { ... }`` blocks.

    Contiguous definitions (separated only by blank lines and/or comments) are
    grouped into a single ``extern "C" { ... }`` block rather than emitting one
    block per function.
    """
    if not spans:
        return list(lines)
    clean_lines = _strip_comments_preserve_lines("\n".join(lines)).split("\n")
    ordered = sorted(spans, key=lambda s: s[0])

    # Merge adjacent spans whose gap contains only whitespace/comments.
    groups: list[tuple[int, int]] = []
    for def_idx, end_idx in ordered:
        lead_idx = _leading_comment_start(lines, def_idx)
        if not groups:
            groups.append((lead_idx, end_idx))
            continue
        prev_lead, prev_end = groups[-1]
        if all(not clean_lines[k].strip() for k in range(prev_end + 1, def_idx)):
            groups[-1] = (prev_lead, max(prev_end, end_idx))
        else:
            groups.append((lead_idx, end_idx))

    out = list(lines)
    # Apply bottom-up so earlier indices stay valid.
    for lead_idx, end_idx in reversed(groups):
        out.insert(end_idx + 1, '} // extern "C"')
        open_lines = ['extern "C" {']
        if comment:
            open_lines.insert(0, comment)
        for offset, txt in enumerate(open_lines):
            out.insert(lead_idx + offset, txt)
    return out


def patch_add_extern_c(
    lines: list[str], name: str
) -> tuple[list[str], list[tuple[int, str]], str | None]:
    """Apply ``extern "C"`` to free-function definition *name* in *lines*.

    Returns ``(new_lines, [(line_idx, orig_line), ...], guard_error)``.
    Enforces the same-file declaration and already-extern-C guards.
    """
    same_decls = find_same_file_decls(lines, name)
    non_extc_decls = [ln for ln in same_decls if 'extern "C"' not in lines[ln]]
    if non_extc_decls:
        return list(lines), [], "same_file_decl"
    def_idx, already_extc = find_def_line(lines, name)
    if def_idx is None:
        return list(lines), [], "no_def_found"
    if already_extc:
        return list(lines), [], "already_extern_c"
    new_lines = list(lines)
    orig = new_lines[def_idx]
    if re.match(r"^\s*static\b", orig):
        clean_lines = _strip_comments_preserve_lines("\n".join(new_lines)).split("\n")
        end_idx = _find_body_end(clean_lines, def_idx)
        if end_idx is None:
            return list(lines), [], "unbalanced_braces"
        wrapped = wrap_static_extern_c_groups(new_lines, [(def_idx, end_idx)])
        return wrapped, [(def_idx, orig)], None
    new_lines[def_idx] = re.sub(r"^(\s*)", r'\1extern "C" ', orig, count=1)
    return new_lines, [(def_idx, orig)], None


def patch_add_extern_c_batch(
    lines: list[str],
    names: Sequence[str],
    *,
    static_comment: str | None = None,
) -> tuple[list[str], list[tuple[str, list[tuple[int, str]]]], list[tuple[str, str]]]:
    """Apply ``extern "C"`` to a batch of definitions in one TU.

    Non-static definitions receive an inline ``extern "C" `` prefix. Any
    ``static`` definitions are grouped into minimal contiguous
    ``extern "C" { ... }`` blocks via :func:`wrap_static_extern_c_groups`.

    Returns ``(new_lines, applied_entries, skipped_guards)``.
    """
    new_lines = list(lines)
    applied: list[tuple[str, list[tuple[int, str]]]] = []
    skipped: list[tuple[str, str]] = []
    static_spans: list[tuple[int, int]] = []
    clean_lines = _strip_comments_preserve_lines("\n".join(new_lines)).split("\n")

    for name in names:
        same_decls = find_same_file_decls(new_lines, name)
        non_extc_decls = [ln for ln in same_decls if 'extern "C"' not in new_lines[ln]]
        if non_extc_decls:
            skipped.append((name, "same_file_decl"))
            continue
        def_idx, already_extc = find_def_line(new_lines, name)
        if def_idx is None:
            skipped.append((name, "no_def_found"))
            continue
        if already_extc:
            skipped.append((name, "already_extern_c"))
            continue
        orig = new_lines[def_idx]
        if re.match(r"^\s*static\b", orig):
            end_idx = _find_body_end(clean_lines, def_idx)
            if end_idx is None:
                skipped.append((name, "unbalanced_braces"))
                continue
            static_spans.append((def_idx, end_idx))
            applied.append((name, [(def_idx, orig)]))
        else:
            new_lines[def_idx] = re.sub(r"^(\s*)", r'\1extern "C" ', orig, count=1)
            applied.append((name, [(def_idx, orig)]))

    if static_spans:
        new_lines = wrap_static_extern_c_groups(new_lines, static_spans, comment=static_comment)
    return new_lines, applied, skipped


def patch_rename_source_local_plugins(
    src_lines: list[str],
    hdr_lines: list[str] | None,
    pairs: Sequence[tuple[str, str]],
    *,
    comment: str = "// Script-plugin selectors use C linkage (as in ocUnit).",
) -> tuple[list[str], list[str] | None, list[tuple[str, str]], list[tuple[str, str]]]:
    """Rename suffixed local plugin callbacks ``(old_name, new_name)`` to static C.

    Rewrites every word-boundary reference in *src_lines*, prefixes each
    definition with ``static``, wraps contiguous definitions in a SINGLE
    ``extern "C" { ... }`` block (never one block per function), and removes
    the non-static prototypes from *hdr_lines* if present.

    Returns ``(new_src, new_hdr, applied_pairs, skipped_with_guard)``.
    """
    new_src = list(src_lines)
    new_hdr = list(hdr_lines) if hdr_lines is not None else None
    clean_src = _strip_comments_preserve_lines("\n".join(new_src)).split("\n")

    applied_pairs: list[tuple[str, str]] = []
    skipped: list[tuple[str, str]] = []
    spans: list[tuple[int, int]] = []

    for old_name, new_name in pairs:
        def_idx, _ = find_def_line(new_src, old_name)
        if def_idx is None:
            skipped.append((new_name, "no_def_found"))
            continue
        existing_idx, _ = find_def_line(new_src, new_name)
        if existing_idx is not None:
            skipped.append((new_name, "target_already_defined"))
            continue
        end_idx = _find_body_end(clean_src, def_idx)
        if end_idx is None:
            skipped.append((new_name, "unbalanced_braces"))
            continue

        word_re = re.compile(r"\b" + re.escape(old_name) + r"\b")
        for i, line in enumerate(new_src):
            if old_name in line:
                new_src[i] = word_re.sub(new_name, line)
        clean_src = _strip_comments_preserve_lines("\n".join(new_src)).split("\n")

        def_line_txt = new_src[def_idx]
        def_line_txt = re.sub(r'\bextern\s+"C"\s+', "", def_line_txt)
        if not re.match(r"^\s*static\b", def_line_txt):
            def_line_txt = re.sub(r"^(\s*)", r"\1static ", def_line_txt, count=1)
        new_src[def_idx] = def_line_txt

        if new_hdr is not None:
            decl_pat = _decl_regex(old_name)
            new_hdr = [l for l in new_hdr if not decl_pat.match(l)]

        spans.append((def_idx, end_idx))
        applied_pairs.append((old_name, new_name))

    if spans:
        new_src = wrap_static_extern_c_groups(new_src, spans, comment=comment)
    return new_src, new_hdr, applied_pairs, skipped


def patch_rename_source_local_plugin(
    src_lines: list[str],
    hdr_lines: list[str] | None,
    old_name: str,
    new_name: str,
) -> tuple[list[str], list[str] | None, str | None]:
    """Single-function wrapper around :func:`patch_rename_source_local_plugins`."""
    new_src, new_hdr, applied, skipped = patch_rename_source_local_plugins(
        src_lines, hdr_lines, [(old_name, new_name)]
    )
    if skipped:
        return list(src_lines), (list(hdr_lines) if hdr_lines is not None else None), skipped[0][1]
    assert applied
    return new_src, new_hdr, None


def patch_rename_source_plain(
    src_lines: list[str], old_name: str, new_name: str
) -> tuple[list[str], str | None]:
    """Rename plain C identifier *old_name* -> *new_name* in *src_lines*."""
    def_idx, _ = find_def_line(src_lines, old_name)
    if def_idx is None:
        return list(src_lines), "no_def_found"
    existing_idx, _ = find_def_line(src_lines, new_name)
    if existing_idx is not None:
        return list(src_lines), "target_already_defined"
    word_re = re.compile(r"\b" + re.escape(old_name) + r"\b")
    new_src = [word_re.sub(new_name, line) if old_name in line else line for line in src_lines]
    return new_src, None


# ---------------------------------------------------------------------------
# Build / verification harness (uses hexdiff.py + objread.py + rename_syms.py)
# ---------------------------------------------------------------------------

def _run_hexdiff_json(
    unit: str, *, root: Path, build: bool = True, timeout: int = 300
) -> tuple[int, dict[str, Any] | None, str]:
    """Invoke ``tools/coop/hexdiff.py <unit> --all --no-baseline --json``."""
    cmd = [sys.executable, str(root / "tools" / "coop" / "hexdiff.py"), unit, "--all", "--no-baseline", "--json"]
    if not build:
        cmd.append("--no-build")
    proc = subprocess.run(cmd, cwd=root, capture_output=True, text=True, timeout=timeout)
    data = None
    if proc.stdout.strip():
        try:
            data = json.loads(proc.stdout)
        except json.JSONDecodeError:
            data = None
    return proc.returncode, data, proc.stderr


def _hexdiff_summary(data: Mapping[str, Any] | None) -> dict[str, Any]:
    if not data:
        return {"total": 0, "paired": 0, "unpaired": 0, "check": 0, "check_syms": set()}
    fns = data.get("functions", [])
    check_syms = {f["symbol"] for f in fns if f.get("mark") == "✓"}
    unpaired = sum(1 for f in fns if f.get("unpaired") or f.get("mark") == "?")
    return {
        "total": len(fns),
        "paired": len(fns) - unpaired,
        "unpaired": unpaired,
        "check": len(check_syms),
        "check_syms": check_syms,
    }


def _load_rename_syms_module(root: Path):
    spec = importlib.util.spec_from_file_location(
        "rename_syms", root / "tools" / "coop" / "faithful" / "rename_syms.py"
    )
    mod = importlib.util.module_from_spec(spec)
    assert spec and spec.loader
    spec.loader.exec_module(mod)
    return mod


def _apply_symbol_renames(root: Path, pairs: list[tuple[str, str]]) -> dict[Path, bytes]:
    """Apply ``(old, new)`` renames via ``rename_syms.py`` under lock; return backups."""
    tracked = [
        root / "config" / "us" / "symbols.txt",
        root / "config" / "eu" / "symbols.txt",
        root / "config" / "jp" / "symbols.txt",
        root / "tools" / "coop" / "targets.json",
    ]
    backups: dict[Path, bytes] = {}
    for p in tracked:
        if p.is_file():
            backups[p] = p.read_bytes()
    cmd = [
        sys.executable,
        str(root / "tools" / "coop" / "faithful" / "rename_syms.py"),
        *[f"{old}={new}" for old, new in pairs],
    ]
    proc = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    if proc.returncode != 0:
        raise RuntimeError(f"rename_syms.py failed (rc={proc.returncode}): {proc.stderr or proc.stdout}")
    return backups


def _restore_backups(backups: Mapping[Path, bytes], root: Path) -> None:
    """Restore snapshotted files atomically (using symbols lock if config/targets touched)."""
    needs_sym_lock = any(
        p.name in ("symbols.txt", "targets.json") for p in backups
    )

    def _do_restore() -> None:
        for p, raw in backups.items():
            tmp = p.with_suffix(p.suffix + ".fix_unpaired_restore")
            tmp.write_bytes(raw)
            tmp.replace(p)

    if needs_sym_lock:
        with symbols_edit_lock(root):
            _do_restore()
    else:
        _do_restore()


def apply_unit_plan(
    unit: str,
    rows: Sequence[PlanRow],
    *,
    project: Project,
    us_symbols: Mapping[str, Sequence[SymbolInfo]],
    run_hexdiff: Callable[..., tuple[int, dict[str, Any] | None, str]] = _run_hexdiff_json,
) -> dict[str, Any]:
    """Apply all actionable plan rows for one unit with full guards and rollback."""
    root = project.root
    unit_obj = project.resolve_unit(unit)
    src_path = unit_obj.source_path
    decomp_obj = unit_obj.base_path
    if src_path is None or decomp_obj is None or not src_path.is_file():
        return {"unit": unit, "status": "skipped", "reason": "missing source or base_path"}

    actionable = [r for r in rows if r.fix_type in ("add_extern_c", "rename_symbols_txt", "rename_source")]
    if not actionable:
        return {"unit": unit, "status": "no_actionable_rows"}

    # Ensure decomp object exists before snapshotting .text.
    if not decomp_obj.is_file():
        rc0, _, err0 = run_hexdiff(unit, root=root, build=True)
        if rc0 == 2 or not decomp_obj.is_file():
            return {"unit": unit, "status": "aborted", "reason": f"baseline build failed: {err0[-300:]}"}

    objread.require_elf(decomp_obj)
    before_text = objread.text_bytes(decomp_obj)
    if before_text is None:
        return {"unit": unit, "status": "aborted", "reason": "could not read baseline .text bytes"}
    before_text_sha = hashlib.sha256(before_text).hexdigest()
    before_defined = fix_linkage.defined_syms(decomp_obj)

    _, before_hd, _ = run_hexdiff(unit, root=root, build=False)
    before_stats = _hexdiff_summary(before_hd)

    backups: dict[Path, bytes] = {src_path: src_path.read_bytes()}
    hdr_path = _paired_header_for(src_path, root)
    if hdr_path and hdr_path.is_file():
        backups[hdr_path] = hdr_path.read_bytes()

    applied_extc: list[tuple[PlanRow, list[tuple[int, str]]]] = []
    applied_src_renames: list[PlanRow] = []
    applied_sym_renames: list[tuple[str, str]] = []
    skipped_runtime: list[dict[str, str]] = []

    src_lines = src_path.read_bytes().decode("latin-1").split("\n")
    hdr_lines = hdr_path.read_bytes().decode("latin-1").split("\n") if (hdr_path and hdr_path.is_file()) else None
    src_modified = False
    hdr_modified = False

    # 1. Source edits: add_extern_c (grouped if static)
    extc_rows = [r for r in actionable if r.fix_type == "add_extern_c"]
    if extc_rows:
        row_by_sym = {r.symbol: r for r in extc_rows}
        new_lines, batch_applied, batch_skipped = patch_add_extern_c_batch(
            src_lines, [r.symbol for r in extc_rows]
        )
        for sym, guard in batch_skipped:
            skipped_runtime.append({"symbol": sym, "guard": guard})
        if batch_applied:
            src_lines = new_lines
            for sym, patches in batch_applied:
                applied_extc.append((row_by_sym[sym], patches))
            src_modified = True

    # 2. Source edits: rename_source (group contiguous static local plugins into one extern "C" block)
    static_plugin_rows = [
        r for r in actionable
        if r.fix_type == "rename_source" and r.evidence.get("make_static") and r.decomp_symbol
    ]
    if static_plugin_rows:
        row_by_pair = {(r.decomp_symbol, r.symbol): r for r in static_plugin_rows}
        new_src, new_hdr, applied_pairs, skipped_pairs = patch_rename_source_local_plugins(
            src_lines, hdr_lines, [(r.decomp_symbol, r.symbol) for r in static_plugin_rows]
        )
        for sym, guard in skipped_pairs:
            skipped_runtime.append({"symbol": sym, "guard": guard})
        if applied_pairs:
            src_lines = new_src
            src_modified = True
            if new_hdr is not None and new_hdr != hdr_lines:
                hdr_lines = new_hdr
                hdr_modified = True
            for pair in applied_pairs:
                applied_src_renames.append(row_by_pair[pair])

    for row in actionable:
        if row.fix_type != "rename_source" or row.evidence.get("make_static"):
            continue
        assert row.decomp_symbol is not None
        new_src, guard = patch_rename_source_plain(src_lines, row.decomp_symbol, row.symbol)
        if guard is not None:
            skipped_runtime.append({"symbol": row.symbol, "guard": guard})
            continue
        src_lines = new_src
        src_modified = True
        applied_src_renames.append(row)

    # 3. symbols.txt renames
    sym_pairs = [
        (row.symbol, row.decomp_symbol)
        for row in actionable
        if row.fix_type == "rename_symbols_txt" and row.decomp_symbol
    ]

    if not src_modified and not hdr_modified and not sym_pairs:
        return {
            "unit": unit,
            "status": "skipped",
            "reason": "all candidates blocked at apply time",
            "skipped_runtime": skipped_runtime,
        }

    # Write edits to disk
    if src_modified:
        src_path.write_bytes("\n".join(src_lines).encode("latin-1"))
    if hdr_modified and hdr_path is not None and hdr_lines is not None:
        hdr_path.write_bytes("\n".join(hdr_lines).encode("latin-1"))
    if sym_pairs:
        sym_backups = _apply_symbol_renames(root, sym_pairs)
        backups.update(sym_backups)
        applied_sym_renames = list(sym_pairs)

    # Build & verify via hexdiff (holds repo lock)
    rc, after_hd, stderr = run_hexdiff(unit, root=root, build=True)

    # Retry loop for compile errors in add_extern_c patches (matching fix_linkage.py)
    reverted_extc: list[str] = []
    if rc == 2 and applied_extc and not applied_src_renames and not applied_sym_renames:
        for _ in range(3):
            err_lines = {int(m.group(1)) for m in re.finditer(r"#\s+(\d+):", stderr)}
            if not err_lines:
                break
            removed_any = False
            for entry in list(applied_extc):
                row, patches = entry
                if any((idx + 1) in err_lines for idx, _ in patches):
                    for idx, orig in patches:
                        src_lines[idx] = orig
                    applied_extc.remove(entry)
                    reverted_extc.append(row.symbol)
                    removed_any = True
            if not removed_any:
                break
            src_path.write_bytes("\n".join(src_lines).encode("latin-1"))
            rc, after_hd, stderr = run_hexdiff(unit, root=root, build=True)
            if rc != 2:
                break

    if rc == 2 or after_hd is None:
        _restore_backups(backups, root)
        run_hexdiff(unit, root=root, build=True)
        return {
            "unit": unit,
            "status": "reverted",
            "reason": f"compile/build error: {stderr.strip()[-400:]}",
        }

    # Guard: check removed retail symbols (matching fix_linkage.py)
    after_defined = fix_linkage.defined_syms(decomp_obj)
    renamed_old_decomp = {r.decomp_symbol for r in applied_src_renames if r.decomp_symbol}
    renamed_old_retail = {old for old, _ in applied_sym_renames}
    lost_retail = {
        s for s in (before_defined - after_defined)
        if s in us_symbols and s not in renamed_old_decomp and s not in renamed_old_retail
    }
    if lost_retail and applied_extc and not applied_src_renames and not applied_sym_renames:
        for entry in list(applied_extc):
            row, patches = entry
            if any(fix_linkage.split_base(s) == row.symbol for s in lost_retail):
                for idx, orig in patches:
                    src_lines[idx] = orig
                applied_extc.remove(entry)
                reverted_extc.append(row.symbol)
        src_path.write_bytes("\n".join(src_lines).encode("latin-1"))
        rc, after_hd, stderr = run_hexdiff(unit, root=root, build=True)
        after_defined = fix_linkage.defined_syms(decomp_obj)
        lost_retail = {
            s for s in (before_defined - after_defined)
            if s in us_symbols and s not in renamed_old_decomp and s not in renamed_old_retail
        }

    if lost_retail:
        _restore_backups(backups, root)
        run_hexdiff(unit, root=root, build=True)
        return {
            "unit": unit,
            "status": "reverted",
            "reason": f"removed defined retail symbol(s): {sorted(lost_retail)}",
        }

    # Guard: .text byte identity check via tools/coop/lib/objread.py
    objread.require_elf(decomp_obj)
    after_text = objread.text_bytes(decomp_obj)
    after_text_sha = hashlib.sha256(after_text).hexdigest() if after_text is not None else None
    if after_text != before_text:
        _restore_backups(backups, root)
        run_hexdiff(unit, root=root, build=True)
        return {
            "unit": unit,
            "status": "reverted",
            "reason": (
                f".text bytes changed (len {len(before_text)} -> "
                f"{len(after_text) if after_text is not None else 'None'}, "
                f"sha {before_text_sha[:12]} -> {str(after_text_sha)[:12]})"
            ),
        }

    # Guard: no ✓ lost (accounting for symbols.txt renames)
    after_stats = _hexdiff_summary(after_hd)
    rename_map = dict(applied_sym_renames)
    expected_checks = {rename_map.get(s, s) for s in before_stats["check_syms"]}
    lost_checks = sorted(expected_checks - after_stats["check_syms"])
    if lost_checks:
        _restore_backups(backups, root)
        run_hexdiff(unit, root=root, build=True)
        return {
            "unit": unit,
            "status": "reverted",
            "reason": f"lost ✓ on symbol(s): {lost_checks}",
        }

    return {
        "unit": unit,
        "status": "applied",
        "applied_extern_c": [r.symbol for r, _ in applied_extc],
        "applied_source_renames": [f"{r.decomp_symbol}->{r.symbol}" for r in applied_src_renames],
        "applied_symbols_txt_renames": [f"{o}->{n}" for o, n in applied_sym_renames],
        "reverted_extern_c": reverted_extc,
        "skipped_runtime": skipped_runtime,
        "text_identical": True,
        "text_size": len(before_text),
        "text_sha256": before_text_sha[:16],
        "before": {k: v for k, v in before_stats.items() if k != "check_syms"},
        "after": {k: v for k, v in after_stats.items() if k != "check_syms"},
    }


# ---------------------------------------------------------------------------
# Plan generation and human-readable summary
# ---------------------------------------------------------------------------

def build_plan(
    unpaired_by_unit: Mapping[str, Sequence[Mapping[str, Any]]],
    *,
    root: Path,
    project: Project,
    region: str = "us",
) -> dict[str, Any]:
    """Classify and plan fixes for every unpaired row."""
    us_symbols = load_symbols_map(root / "config" / region / "symbols.txt")
    other_regions = {
        reg: load_symbols_map(root / "config" / reg / "symbols.txt")
        for reg in ("eu", "jp")
        if reg != region
    }
    unit_rule_syms = load_unit_rule_symbols(root / "tools" / "postprocess_reloc_names.py")

    target_names: set[str] = set()
    for rows in unpaired_by_unit.values():
        for r in rows:
            target_names.add(str(r["symbol"]))
            if r.get("decomp_symbol"):
                target_names.add(str(r["decomp_symbol"]))
    source_index = build_source_index(root, target_names)

    planned_units: dict[str, list[PlanRow]] = {}
    for unit_name, rows in sorted(unpaired_by_unit.items()):
        try:
            unit_obj = project.resolve_unit(unit_name)
            src_path = unit_obj.source_path
        except Exception:
            src_path = None
        hdr_path = _paired_header_for(src_path, root)
        src_lines = (
            src_path.read_bytes().decode("latin-1").split("\n")
            if (src_path and src_path.is_file())
            else None
        )
        planned: list[PlanRow] = []
        for raw_row in rows:
            planned.append(
                plan_row(
                    unit_name,
                    raw_row,
                    source_path=src_path,
                    header_path=hdr_path,
                    source_lines=src_lines,
                    root=root,
                    us_symbols=us_symbols,
                    other_region_symbols=other_regions,
                    source_index=source_index,
                    unit_rule_symbols=unit_rule_syms,
                )
            )
        planned_units[unit_name] = planned

    all_rows = [r for rs in planned_units.values() for r in rs]
    class_counts = dict(collections.Counter(r.row_class for r in all_rows))
    fix_counts = dict(collections.Counter(r.fix_type for r in all_rows))
    guard_counts = dict(collections.Counter(r.guard_blocked for r in all_rows if r.guard_blocked))

    return {
        "region": region,
        "unit_count": len(planned_units),
        "total_rows": len(all_rows),
        "counts_by_class": class_counts,
        "counts_by_fix_type": fix_counts,
        "counts_by_guard": guard_counts,
        "units": {u: [asdict(r) for r in rs] for u, rs in planned_units.items()},
    }


def format_summary(plan: Mapping[str, Any], *, max_examples: int = 3) -> str:
    """Render a human-readable summary with counts and examples per class and fix type."""
    lines: list[str] = []
    lines.append(
        f"Unpaired plan: {plan['total_rows']} rows across {plan['unit_count']} units"
    )
    all_rows = [r for rs in plan["units"].values() for r in rs]

    lines.append("\nCounts by class:")
    by_class: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for r in all_rows:
        by_class[r["row_class"]].append(r)
    for cls, count in sorted(plan["counts_by_class"].items(), key=lambda kv: (-kv[1], kv[0])):
        lines.append(f"  {cls}: {count}")
        for ex in by_class[cls][:max_examples]:
            lines.append(
                f"    - {ex['unit']}: {ex['symbol']} <-> {ex['decomp_symbol'] or '?'} "
                f"[{ex['subkind']} -> {ex['fix_type']}]"
            )

    lines.append("\nCounts by fix type:")
    by_fix: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for r in all_rows:
        by_fix[r["fix_type"]].append(r)
    for ft, count in sorted(plan["counts_by_fix_type"].items(), key=lambda kv: (-kv[1], kv[0])):
        lines.append(f"  {ft}: {count}")
        for ex in by_fix[ft][:max_examples]:
            lines.append(
                f"    - {ex['unit']}: {ex['symbol']} <-> {ex['decomp_symbol'] or '?'} "
                f"({ex['reason']})"
            )

    if plan.get("counts_by_guard"):
        lines.append("\nGuard blocks:")
        for g, count in sorted(plan["counts_by_guard"].items(), key=lambda kv: (-kv[1], kv[0])):
            lines.append(f"  {g}: {count}")

    return "\n".join(lines)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def _resolve_report_path(arg_report: str | None, root: Path, region: str) -> Path:
    if arg_report:
        return Path(arg_report)
    for rel in DEFAULT_REPORT_CANDIDATES:
        cand = root / str(rel).replace("/us/", f"/{region}/")
        if cand.is_file():
            return cand
    return root / "build" / region / "report.json"


def _match_requested_units(
    requested: Sequence[str], available_units: Sequence[str], project: Project
) -> list[str]:
    avail_set = set(available_units)
    resolved: list[str] = []
    for raw in requested:
        tok = raw.strip()
        if not tok:
            continue
        if tok in avail_set:
            resolved.append(tok)
            continue
        if ("main/" + tok) in avail_set:
            resolved.append("main/" + tok)
            continue
        try:
            u = project.resolve_unit(tok)
            if u.name in avail_set:
                resolved.append(u.name)
                continue
        except Exception:
            pass
        raise SystemExit(f"ERROR: unit not found in unpaired plan: {tok}")
    return resolved


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--report", help="objdiff report.json (default: build/<region>/checkpoints/report_last.json)")
    ap.add_argument("--unpaired-json", help="pre-generated JSON from tools/coop/objdiff_unpaired.py --json")
    ap.add_argument("--region", default="us", help="region (default: us)")
    ap.add_argument("--dry", action="store_true", help="dry-run only (default when --apply is omitted)")
    ap.add_argument("--apply", action="store_true", help="apply fixes to units named by --units")
    ap.add_argument("--units", help="comma-separated list of units for --apply (or to filter --dry)")
    ap.add_argument("--out", default=str(DEFAULT_PLAN_OUT), help=f"plan JSON output path (default: {DEFAULT_PLAN_OUT})")
    args = ap.parse_args(argv)

    if args.apply and args.dry:
        ap.error("cannot combine --dry and --apply")
    if args.apply and not args.units:
        ap.error("--apply requires --units a,b,c")

    config = load_config(None, ROOT)
    config.region = args.region
    project = Project(config)

    if args.unpaired_json:
        unpaired_data = json.loads(Path(args.unpaired_json).read_text(encoding="utf-8"))
        unpaired_by_unit = unpaired_data.get("units", {})
    else:
        report_path = _resolve_report_path(args.report, ROOT, args.region)
        if not report_path.is_file():
            print(f"ERROR: objdiff report not found: {report_path}", file=sys.stderr)
            return 2
        report = json.loads(report_path.read_text(encoding="utf-8"))
        unpaired_by_unit = collect_unpaired(
            report, resolve_unit=project.resolve_unit, list_functions=list_text_functions
        )

    plan = build_plan(unpaired_by_unit, root=ROOT, project=project, region=args.region)

    out_path = Path(args.out)
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")

    if not args.apply:
        if args.units:
            selected = _match_requested_units(args.units.split(","), list(plan["units"]), project)
            filtered = dict(plan)
            filtered["units"] = {u: plan["units"][u] for u in selected}
            rows = [r for rs in filtered["units"].values() for r in rs]
            filtered["unit_count"] = len(selected)
            filtered["total_rows"] = len(rows)
            filtered["counts_by_class"] = dict(collections.Counter(r["row_class"] for r in rows))
            filtered["counts_by_fix_type"] = dict(collections.Counter(r["fix_type"] for r in rows))
            filtered["counts_by_guard"] = dict(collections.Counter(r["guard_blocked"] for r in rows if r["guard_blocked"]))
            print(format_summary(filtered))
        else:
            print(format_summary(plan))
        print(f"\nWrote plan JSON: {out_path}")
        return 0

    selected = _match_requested_units(args.units.split(","), list(plan["units"]), project)
    us_symbols = load_symbols_map(ROOT / "config" / args.region / "symbols.txt")
    results: list[dict[str, Any]] = []
    for unit in selected:
        unit_rows = [PlanRow(**r) for r in plan["units"][unit]]
        res = apply_unit_plan(unit, unit_rows, project=project, us_symbols=us_symbols)
        results.append(res)
        print(json.dumps(res, indent=2))

    res_path = out_path.with_name("apply_results.json")
    res_path.write_text(json.dumps(results, indent=2) + "\n", encoding="utf-8")
    print(f"\nWrote apply results: {res_path}")
    return 0 if all(r.get("status") != "aborted" for r in results) else 1


if __name__ == "__main__":
    raise SystemExit(main())
