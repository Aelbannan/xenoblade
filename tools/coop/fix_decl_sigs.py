#!/usr/bin/env python3
"""Census, plan, and safely fix C/C++ declaration signature disagreements.

Unblocks three downstream cleanup tools whose guards trip when header or local
re-declarations disagree with the real retail / matched function signatures:

  * ``tools/coop/unpremangle.py``: ``return_type_mismatch``, ``signature_mismatch``,
    ``no_header_decl``, ``decl_only_file``.
  * ``tools/coop/unextern_c.py``: ``decl_sig_mismatch``.
  * ``tools/coop/census_fixes.py sigs``: cross-TU arity drift.

Ground-truth precedence per function:
  1. Matched definition in its own TU (100% match in ``report.json`` / ``targets.json``)
  2. Non-matching definition in its own TU
  3. Mangled retail/our symbol name in ``config/<region>/symbols.txt`` (demangled via
     ``tools/coop/lib/mwcc_demangle.py``; note synthetic placeholder ``Fv`` suffixes
     are detected and overridden when a matched definition takes arguments)
  4. Majority of declarations (preferring public headers)

Return types are not encoded in MWCC mangling (except conversion operators):
  * Derived from the definition when present.
  * Otherwise corroborated from retail PowerPC assembly in ``build/<region>/asm/``
    (caller reads of ``r3``/``f1`` after ``bl <sym>`` and callee writes before ``blr``)
    paired with canonical header / declaration majority.

Strict invariants:
  * **Never adds casts at call sites** to paper over mismatches; if callers pass
    incompatible argument counts or types (or rely on a conflicting return type),
    the edit is flagged ``needs_review`` instead.
  * **Safe ``--apply`` verification** (mirroring ``unpremangle.py`` / ``unextern_c.py``):
    rebuilds every touched TU and every transitive includer of any edited header
    through ``tools/coop/hexdiff.py`` (repo build lock), verifies byte-identical
    ``.text`` SHA-256 via ``tools/coop/lib/objread.py``, rolls back atomically per
    unit on any drift or ``✓`` loss, and runs full build + ``link-gate`` + whole-tree
    ``✓`` parity at the end.

Usage:
  .venv/bin/python3 tools/coop/fix_decl_sigs.py --dry-run
  .venv/bin/python3 tools/coop/fix_decl_sigs.py --dry-run --out /tmp/xb/declsig/plan.json \\
      --summary-out /tmp/xb/declsig/summary.md
  .venv/bin/python3 tools/coop/fix_decl_sigs.py --apply --units main/kyoshin/CCollepedia
"""

from __future__ import annotations

import argparse
import collections
import hashlib
import json
import re
import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Callable, Mapping, Sequence

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import fix_unpaired as FU  # noqa: E402
from tools.coop import unextern_c as UEC  # noqa: E402
from tools.coop import unpremangle as UP  # noqa: E402
from tools.coop.lib import objread  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.mwcc_demangle import (  # noqa: E402
    DemangledSymbol,
    demangle,
    is_special_non_function,
)
from tools.coop.lib.project import Project  # noqa: E402

DEFAULT_PLAN_OUT = Path("/tmp/xb/declsig/plan.json")
DEFAULT_SUMMARY_OUT = Path("/tmp/xb/declsig/summary.md")

# Roots scanned for editable game declarations/definitions.
EDITABLE_ROOTS = ("src/kyoshin", "include/kyoshin", "libs/monolib")
# Roots scanned for full census visibility (including middleware/SDK headers as reference).
SCAN_DEF_ROOTS = ("src", "libs/monolib/src", "libs/nw4r/src")
SCAN_DECL_ROOTS = ("src", "include", "libs/monolib", "libs/nw4r")
THIRD_PARTY_PREFIXES = (
    "libs/nw4r/",
    "libs/RVL_SDK/",
    "libs/CriWare/",
    "libs/PowerPC_EABI_Support/",
)

DISAGREEMENT_KINDS = (
    "param_count",
    "param_types",
    "const_ref_ptr",
    "return_type",
    "missing_header_decl",
    "static_vs_member",
)

_BUILTIN_TYPE_TOKENS = frozenset({
    "void", "bool", "char", "short", "int", "long", "float", "double",
    "signed", "unsigned", "const", "volatile", "wchar_t",
    "s8", "u8", "s16", "u16", "s32", "u32", "s64", "u64",
    "f32", "f64", "BOOL", "UNKWORD", "UNKTYPE", "uint", "size_t", "ptrdiff_t",
})

_NON_DECL_HEAD_WORDS = frozenset({
    "if", "else", "for", "while", "switch", "return", "case", "goto",
    "sizeof", "typedef", "using", "throw", "new", "delete", "catch", "do",
    "break", "continue", "default", "public", "protected", "private",
    "friend", "namespace", "template", "typename", "struct", "class",
    "enum", "union", "true", "false", "NULL", "asm", "__asm", "__asm__",
})

_C_INT_32_SIGNED = frozenset({"int", "long"})
_C_INT_32_UNSIGNED = frozenset({"unsigned int", "unsigned long"})
_C_INTEGRAL_TYPES = frozenset({
    "bool", "char", "signed char", "unsigned char",
    "short", "unsigned short", "int", "unsigned int",
    "long", "unsigned long", "long long", "unsigned long long",
})
_C_FLOAT_TYPES = frozenset({"float", "double", "long double"})

_INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.M)
_IDENT_RE = re.compile(r"\b[A-Za-z_]\w*\b")
_TYPE_IDENT_RE = re.compile(r"\b(?:[A-Za-z_]\w*::)*[A-Za-z_]\w*\b")
_PREMANGLED_RE = UP._PREMANGLED_RE
_ASM_FN_RE = re.compile(r"^\.fn\s+(\S+?),")
_ASM_ENDFN_RE = re.compile(r"^\.endfn\b")
_ASM_BL_RE = re.compile(r"\bbl\s+([A-Za-z_@.][\w@$.<>]*)\b")
_ASM_INST_RE = re.compile(r"\*/\s*([a-z][a-z0-9._+-]*)\s*(.*)$")


# ---------------------------------------------------------------------------
# Data models
# ---------------------------------------------------------------------------

@dataclass
class DeclEntry:
    """One declaration of a function (header member, header free, or local re-decl)."""

    path: str
    start_line: int  # 1-based
    end_line: int  # 1-based inclusive
    is_header: bool
    is_public_header: bool
    decl_kind: str  # "header_member" | "header_namespace" | "header_free" | "header_extern_c" | "local_extern_c" | "local_extern" | "local_proto" | "premangled_decl"
    style: str  # "class_member" | "namespace_fn" | "inline" | "standalone" | "block" | "plain_extern" | "plain"
    symbol: str  # identifier as written
    scope: tuple[str, ...]
    owner_kind: str  # "class" | "struct" | "namespace" | "global"
    is_static: bool
    is_virtual: bool
    is_const: bool
    is_volatile: bool
    is_inline: bool
    is_extern_c: bool
    is_premangled: bool
    return_raw: str
    return_canon: str | None
    params_raw: str
    params_canon: tuple[str, ...] | None
    is_variadic: bool
    multi_stmt_line: bool = False
    block_open_line: int | None = None
    block_close_line: int | None = None
    has_pp_in_block: bool = False
    in_function_body: bool = False
    access: str = "public"
    raw_snippet: str = ""


@dataclass
class DefEntry:
    """One function definition found in a source file."""

    unit: str
    path: str
    start_line: int  # 1-based
    header_end_line: int
    end_line: int
    symbol: str
    mangled_symbol: str | None
    scope: tuple[str, ...]
    is_member_def: bool
    is_static: bool
    is_const: bool
    is_volatile: bool
    is_extern_c: bool
    is_asm: bool
    is_matching: bool
    match_percent: float | None
    return_raw: str
    return_canon: str | None
    params_raw: str
    params_canon: tuple[str, ...] | None
    is_variadic: bool


@dataclass
class AsmReturnEvidence:
    """Return-register evidence from retail PowerPC assembly."""

    symbol: str
    callers_total: int = 0
    r3_used: int = 0
    f1_used: int = 0
    bool_or_u8_hint: int = 0
    pointer_hint: int = 0
    ignored_callers: int = 0
    callee_found: bool = False
    callee_sets_r3: bool = False
    callee_sets_f1: bool = False
    inferred_kind: str = "unknown"  # "void" | "float" | "bool_or_u8" | "pointer" | "int_or_ptr" | "unknown"


@dataclass
class CanonicalSig:
    """Selected canonical signature for a function family, with provenance."""

    return_raw: str
    return_canon: str | None
    params_raw: str
    params_canon: tuple[str, ...] | None
    is_const: bool
    is_volatile: bool
    is_static: bool | None
    is_variadic: bool
    param_source: str
    return_source: str
    evidence: dict[str, Any] = field(default_factory=dict)


@dataclass
class ProposedEdit:
    """One concrete source/header edit proposed by the planner."""

    action: str  # "fix_header_decl" | "add_header_decl" | "delete_redundant_decl" | "adjust_local_decl"
    file_path: str
    unit: str | None
    start_line: int  # 1-based (insertion line for add_header_decl)
    end_line: int  # 1-based inclusive (start_line - 1 for pure insertion)
    before: str
    after: str
    includes_to_add: list[str] = field(default_factory=list)
    safety: str = "safe"  # "safe" | "needs_review"
    review_reasons: list[str] = field(default_factory=list)
    disagreement_kinds: list[str] = field(default_factory=list)
    symbol: str = ""
    details: dict[str, Any] = field(default_factory=dict)


@dataclass
class FunctionPlan:
    """Census + plan record for one function family with signature disagreement(s)."""

    key: str
    name: str
    scope: list[str]
    mangled_symbol: str | None
    is_premangled_family: bool
    disagreement_kinds: list[str]
    status: str  # "safe" | "partial" | "needs_review"
    canonical: dict[str, Any]
    definition: dict[str, Any] | None
    declarations: list[dict[str, Any]]
    edits: list[dict[str, Any]]
    review_reasons: list[str] = field(default_factory=list)
    unblocks: list[str] = field(default_factory=list)


# ---------------------------------------------------------------------------
# Low-level type & C++ parsing helpers
# ---------------------------------------------------------------------------

def _is_editable_path(rel_path: str) -> bool:
    norm = rel_path.replace("\\", "/")
    if any(norm.startswith(p) for p in THIRD_PARTY_PREFIXES):
        return False
    return any(norm.startswith(r + "/") or norm == r for r in EDITABLE_ROOTS)


def _strip_type_quals_and_indirection(canon_ty: str) -> str:
    """Return the underlying base type after stripping const/volatile/* /&/array dims."""
    s = re.sub(r"\b(?:const|volatile)\b", " ", canon_ty)
    s = re.sub(r"[*&]", " ", s)
    s = re.sub(r"\[\d*\]", " ", s)
    s = re.sub(r"\s+", " ", s).strip()
    return s


def _split_const_ptr(canon_ty: str) -> tuple[bool, str, int, bool]:
    """Parse ``canon_ty`` into ``(is_const_pointee, base_type, ptr_depth, is_ref)``."""
    s = canon_ty.strip()
    is_ref = s.endswith("&")
    if is_ref:
        s = s[:-1].strip()
    ptr_depth = 0
    while s.endswith("*") or s.endswith(" const") or s.endswith(" volatile"):
        if s.endswith("*"):
            ptr_depth += 1
            s = s[:-1].strip()
        elif s.endswith(" const"):
            s = s[:-6].strip()
        elif s.endswith(" volatile"):
            s = s[:-9].strip()
    is_const = False
    if s.startswith("const "):
        is_const = True
        s = s[6:].strip()
    if s.startswith("volatile "):
        s = s[9:].strip()
    return is_const, s, ptr_depth, is_ref


def _looks_like_single_param(part: str) -> bool:
    """Heuristic filter distinguishing a real C++ parameter declaration from a call argument."""
    s = part.strip()
    if not s:
        return False
    if s == "...":
        return True
    # Strip default argument `= ...`
    if "=" in s:
        s = s.split("=", 1)[0].strip()
        if not s:
            return False
    # Reject numeric/char/string literals, unary/binary operators, member access, calls
    if s[0].isdigit() or s[0] in ('"', "'", "-", "+", "!", "~", "&"):
        return False
    if any(tok in s for tok in ("->", "==", "!=", "<=", ">=", "&&", "||", "+", "/", "%", "?")):
        return False
    # Allow function pointer `ret (*name)(args)` or array-ptr `T (*name)[N]`
    if re.match(r"^.+?\(\s*[*&]\s*(?:[A-Za-z_]\w*)?\s*\)\s*(?:\(.*\)|(?:\[\s*\d*\s*\])+)\s*$", s):
        return True
    if "(" in s or ")" in s:
        return False
    if "." in s:
        return False
    # Tokenize words (ignoring `*`, `&`, `[N]`)
    s_no_arr = re.sub(r"\[\s*\d*\s*\]", "", s)
    s_tok = re.sub(r"[*&]", " ", s_no_arr)
    toks = [t for t in s_tok.split() if t]
    if not toks:
        return False
    first = toks[0].lstrip(":")
    if first in ("true", "false", "NULL", "this", "nullptr"):
        return False
    if first in _NON_DECL_HEAD_WORDS and first not in ("struct", "class", "enum", "union"):
        return False
    # Single bare token: must be a builtin/type keyword, qualified name, or pointer/ref/array
    if len(toks) == 1 and "*" not in s and "&" not in s and "[" not in s:
        if first in _BUILTIN_TYPE_TOKENS or "::" in first:
            return True
        # Upper-case CamelCase / T_ / _Tag type names (e.g. `BOOL`, `CVec3`, `GXColor`, `UNKWORD`)
        if first[0].isupper() or first.startswith("_"):
            return True
        return False
    return True


def _looks_like_param_list(params_raw: str) -> bool:
    s = params_raw.strip()
    if s in ("", "void"):
        return True
    parts = UEC._split_top_level_args(s)
    if not parts:
        return False
    return all(_looks_like_single_param(p) for p in parts)


def _extract_param_names(params_raw: str) -> list[str | None]:
    """Extract parameter identifier names (or None) from a raw parameter list."""
    s = params_raw.strip()
    if s in ("", "void"):
        return []
    names: list[str | None] = []
    for part in UEC._split_top_level_args(s):
        p = part.strip()
        if p == "...":
            names.append(None)
            continue
        if "=" in p:
            p = p.split("=", 1)[0].strip()
        # Function pointer `ret (*name)(args)`
        m_fp = re.match(r"^.+?\(\s*\*\s*([A-Za-z_]\w*)\s*\)\s*\(.*\)\s*$", p)
        if m_fp:
            names.append(m_fp.group(1))
            continue
        p = re.sub(r"\s*(?:\[\s*\d*\s*\])+\s*$", "", p).strip()
        p = re.sub(r"\s*([*&])\s*", r" \1 ", p)
        toks = [t for t in p.split() if t]
        if len(toks) >= 2:
            last = toks[-1]
            prev = toks[-2]
            if (
                re.fullmatch(r"[A-Za-z_]\w*", last)
                and last not in _BUILTIN_TYPE_TOKENS
                and prev not in ("struct", "class", "enum", "union")
                and not (prev in ("const", "volatile") and len(toks) == 2)
            ):
                names.append(last)
                continue
        names.append(None)
    return names


def _extract_user_types_from_canon(canon_ty: str | None) -> set[str]:
    """Return non-builtin user type identifiers referenced by canonical type string."""
    if not canon_ty:
        return set()
    # Strip template numeric args and operators
    cleaned = re.sub(r"\b\d+\b", " ", canon_ty)
    out: set[str] = set()
    for m in _TYPE_IDENT_RE.finditer(cleaned):
        tok = m.group(0).lstrip(":")
        if tok in _BUILTIN_TYPE_TOKENS or tok in _NON_DECL_HEAD_WORDS:
            continue
        out.add(tok)
    return out


def _canon_type_to_cpp(canon_ty: str, *, use_wii_typedefs: bool = False) -> str:
    """Render a canonical type string as clean C++ source."""
    if not use_wii_typedefs:
        return canon_ty
    # Preserve pointers/refs/const cleanly when mapping exact builtins
    mapping = {
        "unsigned long": "u32",
        "long": "s32",
        "unsigned short": "u16",
        "short": "s16",
        "unsigned char": "u8",
        "signed char": "s8",
        "unsigned long long": "u64",
        "long long": "s64",
        "float": "f32",
        "double": "f64",
    }
    is_c, base, pdepth, is_ref = _split_const_ptr(canon_ty)
    if base in mapping:
        rendered = ("const " if is_c else "") + mapping[base] + ("*" * pdepth) + ("&" if is_ref else "")
        return rendered
    return canon_ty


def _qualify_raw_type(
    raw_ty: str,
    *,
    def_scope: tuple[str, ...],
    target_scope: tuple[str, ...],
    index: UP.HeaderIndex,
    strip_param_name: bool = False,
) -> str:
    """Qualify any namespace-scoped type names from *def_scope* for use in *target_scope*."""
    s = re.sub(r"\s+", " ", raw_ty.strip())
    if not s or s == "...":
        return s
    # Only rewrite unqualified identifiers that resolve to a qualified class/typedef
    def _repl(m: re.Match[str]) -> str:
        tok = m.group(0)
        if "::" in tok or tok in _BUILTIN_TYPE_TOKENS or tok in _NON_DECL_HEAD_WORDS:
            return tok
        resolved = index.resolve_type_name(tok, def_scope)
        if "::" not in resolved and tok not in index.classes and tok not in index.typedefs:
            matches = index.short_to_qual_types.get(tok)
            if matches and len(matches) == 1:
                resolved = next(iter(matches))
        if "::" in resolved:
            # Strip shared prefix with target_scope if inside the same namespace
            res_parts = tuple(resolved.split("::"))
            if target_scope and len(res_parts) > len(target_scope) and res_parts[: len(target_scope)] == target_scope:
                return "::".join(res_parts[len(target_scope) :])
            return resolved
        return tok

    # Preserve parameter name at the end if strip_param_name is False
    if strip_param_name:
        return _TYPE_IDENT_RE.sub(_repl, s)
    return _TYPE_IDENT_RE.sub(_repl, s)


# ---------------------------------------------------------------------------
# Matching status & retail ASM return-type evidence
# ---------------------------------------------------------------------------

def load_matching_symbols(root: Path, region: str = "us") -> dict[str, float]:
    """Load ``{symbol_name: match_percent}`` from report.json (fallback report_last.json / targets.json)."""
    out: dict[str, float] = {}
    for rel in (
        f"build/{region}/report.json",
        f"build/{region}/checkpoints/report_last.json",
    ):
        rp = root / rel
        if rp.is_file():
            try:
                data = json.loads(rp.read_text(encoding="utf-8"))
                for u in data.get("units", []):
                    for fn in u.get("functions", []):
                        nm = fn.get("name")
                        pct = fn.get("fuzzy_match_percent")
                        if nm and pct is not None:
                            prev = out.get(nm)
                            if prev is None or float(pct) > prev:
                                out[nm] = float(pct)
                if out:
                    return out
            except Exception:
                pass
    tp = root / "tools" / "coop" / "targets.json"
    if tp.is_file():
        try:
            data = json.loads(tp.read_text(encoding="utf-8"))
            for row in data.get("targets", []):
                sym = row.get("symbol")
                if not sym:
                    continue
                if row.get("status") in ("FULL_MATCH", "EQUIVALENT_MATCH"):
                    out[sym] = 100.0
                elif row.get("instruction_match") is not None:
                    out.setdefault(sym, float(row["instruction_match"]))
        except Exception:
            pass
    return out


def _ppc_insn_reads_writes(mnemonic: str, operands: str) -> tuple[set[str], set[str]]:
    """Lightweight PPC register read/write extractor for return-register (r3/f1) liveness."""
    mn = mnemonic.rstrip(".")
    ops = [o.strip() for o in operands.split(",") if o.strip()]
    reads: set[str] = set()
    writes: set[str] = set()
    if not ops:
        return reads, writes

    # Branches / calls
    if mn in ("b", "bl", "bctr", "bctrl", "blr", "blrl") or mn.startswith(("beq", "bne", "blt", "ble", "bgt", "bge", "bdnz", "bdz")):
        return reads, writes

    # Stores: `stw rS, off(rA)` -> reads rS and rA (writes none unless update `stwu`)
    if mn.startswith(("stb", "sth", "stw", "stfs", "stfd", "stmw", "psq_st")):
        for o in ops:
            for reg in re.findall(r"\b[rf]\d+\b", o):
                reads.add(reg)
        if mn.endswith("u") or mn.endswith("ux"):
            m_base = re.search(r"\((r\d+)\)", operands)
            if m_base:
                writes.add(m_base.group(1))
        return reads, writes

    # Compares: `cmpwi [crN,] rA, imm` or `fcmpo cr0, fA, fB` -> reads all regs
    if mn.startswith(("cmp", "cmpl", "fcmp")):
        for o in ops:
            for reg in re.findall(r"\b[rf]\d+\b", o):
                reads.add(reg)
        return reads, writes

    # Move / arithmetic / load / rotate: first operand is destination, rest are sources
    # (For `mr rD, rS`, `lwz rD, off(rA)`, `clrlwi rA, rS, n`, `li rD, imm`, `fmr fD, fS`)
    dst_regs = re.findall(r"\b[rf]\d+\b", ops[0])
    if dst_regs:
        writes.add(dst_regs[0])
    for o in ops[1:]:
        for reg in re.findall(r"\b[rf]\d+\b", o):
            reads.add(reg)
    # `lmw rD, off(rA)` writes rD..r31
    if mn == "lmw" and dst_regs and dst_regs[0].startswith("r"):
        r0 = int(dst_regs[0][1:])
        for k in range(r0, 32):
            writes.add(f"r{k}")
    return reads, writes


def collect_asm_return_evidence(
    root: Path,
    region: str,
    target_symbols: set[str],
) -> dict[str, AsmReturnEvidence]:
    """Scan ``build/<region>/asm/**/*.s`` to infer return-register usage for *target_symbols*."""
    if not target_symbols:
        return {}
    asm_dir = root / "build" / region / "asm"
    if not asm_dir.is_dir():
        return {}

    ev_map: dict[str, AsmReturnEvidence] = {s: AsmReturnEvidence(symbol=s) for s in target_symbols}

    for sp in asm_dir.rglob("*.s"):
        try:
            raw = sp.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        # Fast O(N) check via single regex scan of .fn / bl lines
        lines = raw.splitlines()
        n = len(lines)
        i = 0
        while i < n:
            ln = lines[i]
            # 1. Callee `.fn <sym>, ...`
            if ln.startswith(".fn "):
                m_fn = _ASM_FN_RE.match(ln)
                if m_fn and m_fn.group(1) in ev_map:
                    sym = m_fn.group(1)
                    ev = ev_map[sym]
                    ev.callee_found = True
                    # Walk to `.endfn` looking at instructions right before `blr`
                    j = i + 1
                    recent_insns: list[tuple[str, str]] = []
                    while j < n and not _ASM_ENDFN_RE.match(lines[j]):
                        mi = _ASM_INST_RE.search(lines[j])
                        if mi:
                            mn, ops = mi.group(1), mi.group(2).strip()
                            if mn == "blr":
                                # Check last ~8 instructions before blr for writes to r3/f1
                                for p_mn, p_ops in recent_insns[-8:]:
                                    _rd, wr = _ppc_insn_reads_writes(p_mn, p_ops)
                                    if "f1" in wr:
                                        ev.callee_sets_f1 = True
                                    if "r3" in wr:
                                        ev.callee_sets_r3 = True
                            recent_insns.append((mn, ops))
                        j += 1
                    i = j
                    continue

            # 2. Caller `bl <sym>`
            if "\tbl " in ln:
                m_bl = _ASM_BL_RE.search(ln)
                if m_bl and m_bl.group(1) in ev_map:
                    sym = m_bl.group(1)
                    ev = ev_map[sym]
                    ev.callers_total += 1
                    r3_live = True
                    f1_live = True
                    used_r3 = False
                    used_f1 = False
                    for k in range(i + 1, min(i + 10, n)):
                        nxt = lines[k]
                        if nxt.startswith((".endfn", ".fn", ".L_")):
                            break
                        mi = _ASM_INST_RE.search(nxt)
                        if not mi:
                            continue
                        mn, ops = mi.group(1), mi.group(2).strip()
                        if mn in ("bl", "bctrl", "b", "blr"):
                            break
                        rd, wr = _ppc_insn_reads_writes(mn, ops)
                        if f1_live and "f1" in rd:
                            used_f1 = True
                            break
                        if r3_live and "r3" in rd:
                            used_r3 = True
                            if mn.startswith(("clrlwi", "rlwinm", "extsb", "stb")) and "24" in ops or mn == "stb":
                                ev.bool_or_u8_hint += 1
                            elif re.search(r"\(r3\)", ops):
                                ev.pointer_hint += 1
                            break
                        if "r3" in wr:
                            r3_live = False
                        if "f1" in wr:
                            f1_live = False
                        if not r3_live and not f1_live:
                            break
                    if used_f1:
                        ev.f1_used += 1
                    elif used_r3:
                        ev.r3_used += 1
                    else:
                        ev.ignored_callers += 1
            i += 1

    # Summarize inferred return kind
    for ev in ev_map.values():
        if ev.f1_used > 0 or (ev.callee_sets_f1 and ev.r3_used == 0):
            ev.inferred_kind = "float"
        elif ev.r3_used > 0:
            if ev.pointer_hint > 0 and ev.pointer_hint >= ev.bool_or_u8_hint:
                ev.inferred_kind = "pointer"
            elif ev.bool_or_u8_hint > 0:
                ev.inferred_kind = "bool_or_u8"
            else:
                ev.inferred_kind = "int_or_ptr"
        elif ev.callee_found and not ev.callee_sets_r3 and not ev.callee_sets_f1 and ev.callers_total > 0 and ev.ignored_callers == ev.callers_total:
            ev.inferred_kind = "void"
        elif ev.callee_found and ev.callee_sets_r3:
            ev.inferred_kind = "int_or_ptr"
        elif ev.callers_total >= 2 and ev.ignored_callers == ev.callers_total:
            ev.inferred_kind = "void"
    return ev_map


# ---------------------------------------------------------------------------
# Source/Header scanning: definitions, declarations, and call sites
# ---------------------------------------------------------------------------

def _parse_def_head(
    head_text: str,
    *,
    enclosing_ns: tuple[str, ...],
    index: UP.HeaderIndex,
    in_extern_c: bool,
) -> dict[str, Any] | None:
    """Parse a function definition signature head (before opening ``{``)."""
    s = re.sub(r"\s+", " ", head_text).strip()
    if not s or "(" not in s:
        return None
    if s.startswith(("#", "typedef ", "using ", "template ", "return ", "else ", "if ", "for ", "while ", "switch ", "catch ")):
        return None
    if re.match(r"^(?:class|struct|enum|union|namespace)\b", s):
        return None

    # Find parameter parens (handling `operator()`)
    op_paren = re.search(r"\boperator\s*\(\s*\)\s*\(", s)
    if op_paren:
        open_p = op_paren.end() - 1
    else:
        scan_s = re.sub(r"__declspec\s*\([^)]*\)", lambda m: " " * len(m.group(0)), s)
        scan_s = re.sub(r"__attribute__\s*\(\([^)]*\)\)", lambda m: " " * len(m.group(0)), scan_s)
        open_p = scan_s.find("(")
        if open_p == -1:
            return None

    depth = 0
    close_p = -1
    for idx in range(open_p, len(s)):
        if s[idx] == "(":
            depth += 1
        elif s[idx] == ")":
            depth -= 1
            if depth == 0:
                close_p = idx
                break
    if close_p == -1:
        return None

    head = s[:open_p].strip()
    params_raw = s[open_p + 1 : close_p].strip()
    tail = s[close_p + 1 :].strip()

    # Reject constructor initializer lists `: mField(...)` and destructors `~Foo`
    if "~" in head or tail.startswith(":"):
        return None
    if not _looks_like_param_list(params_raw):
        return None

    tail_toks = set(re.findall(r"\b[A-Za-z_]\w*\b", tail))
    is_const = "const" in tail_toks
    is_volatile = "volatile" in tail_toks

    # Extract qualified or unqualified function name (supporting leading global `::`)
    m_op = re.search(
        r"((?:::)?(?:[A-Za-z_]\w*(?:<[^<>]*>)?::)*)"
        r"(operator\s*(?:\[\s*\]|\(\s*\)|[+\-*/%^&|~!=<>]+|new\s*\[\s*\]|delete\s*\[\s*\]|new|delete))\s*$",
        head,
    )
    if m_op:
        qual_pref = m_op.group(1)
        fn_name = re.sub(r"\s+", "", m_op.group(2))
        if fn_name in ("operatornew", "operatordelete", "operatornew[]", "operatordelete[]"):
            fn_name = fn_name.replace("operator", "operator ")
        prefix = head[: m_op.start()].strip()
    else:
        m_nm = re.search(r"((?:::)?(?:[A-Za-z_]\w*(?:<[^<>]*>)?::)*)([A-Za-z_]\w*)\s*$", head)
        if not m_nm:
            return None
        qual_pref = m_nm.group(1)
        fn_name = m_nm.group(2)
        if fn_name in _NON_DECL_HEAD_WORDS:
            return None
        prefix = head[: m_nm.start()].strip()

    if not prefix:
        return None  # ctor without return type

    is_static = bool(re.search(r"\bstatic\b", prefix))
    is_asm = bool(re.search(r"\b(?:asm|__asm|__asm__)\b", prefix))
    has_inline_extc = bool(UEC._EXTC_INLINE_RE.search(prefix))
    is_extc = in_extern_c or has_inline_extc

    ret_raw = re.sub(r'\bextern\s+"C"(?!\w)', " ", prefix)
    ret_raw = re.sub(
        r"\b(?:static|virtual|inline|__inline|explicit|extern|friend|asm|__asm|__asm__|DECOMP_[A-Z0-9_]+)\b",
        " ",
        ret_raw,
    )
    ret_raw = re.sub(r"__declspec\s*\([^)]*\)", " ", ret_raw)
    ret_raw = re.sub(r"__attribute__\s*\(\([^)]*\)\)", " ", ret_raw)
    ret_raw = re.sub(r"\s*::\s*$", "", ret_raw)
    ret_raw = re.sub(r"\s+", " ", ret_raw).strip()
    if not ret_raw:
        return None
    if ret_raw.split()[0] in _NON_DECL_HEAD_WORDS:
        return None

    qual_parts = tuple(p for p in qual_pref.strip(":").split("::") if p)
    is_member_def = bool(qual_parts)
    if qual_parts:
        # Check if qual_parts already starts with enclosing_ns
        if enclosing_ns and qual_parts[: len(enclosing_ns)] == enclosing_ns:
            scope = qual_parts
        else:
            scope = enclosing_ns + qual_parts
    else:
        scope = enclosing_ns

    ret_canon = UP.normalize_return_type_with_index(ret_raw, scope=scope, index=index)
    params_canon = UP.normalize_param_list_with_index(params_raw, scope=scope, index=index)
    return {
        "name": fn_name,
        "scope": scope,
        "is_member_def": is_member_def,
        "is_static": is_static,
        "is_asm": is_asm,
        "is_const": is_const,
        "is_volatile": is_volatile,
        "is_extern_c": is_extc,
        "return_raw": ret_raw,
        "return_canon": ret_canon,
        "params_raw": params_raw,
        "params_canon": params_canon,
        "is_variadic": "..." in params_raw,
    }


def scan_file_definitions(
    raw_text: str,
    *,
    unit: str,
    rel_path: str,
    index: UP.HeaderIndex,
    matching_syms: Mapping[str, float],
) -> list[DefEntry]:
    """Scan one C++ source file for all function definitions (extern C, free C++, and member defs)."""
    clean = UEC.strip_comments_keep_strings(raw_text)
    clean_lines = clean.split("\n")
    n = len(clean)
    defs: list[DefEntry] = []

    # Track namespace / extern "C" / class / function scopes by brace depth
    # frame: (kind, name, body_depth)
    scope_stack: list[tuple[str, str, int]] = []
    brace_depth = 0
    stmt_buf: list[str] = []
    stmt_start_line = 1
    cur_line = 1
    i = 0

    def _ns_scope() -> tuple[str, ...]:
        return tuple(f[1] for f in scope_stack if f[0] == "namespace" and f[1])

    def _in_extern_c() -> bool:
        return any(f[0] == "extern_c" for f in scope_stack)

    def _in_class() -> bool:
        return any(f[0] in ("class", "struct") for f in scope_stack)

    def _at_top_or_ns_or_extc() -> bool:
        if not scope_stack:
            return brace_depth == 0
        top = scope_stack[-1]
        return top[0] in ("namespace", "extern_c") and brace_depth == top[2]

    while i < n:
        ch = clean[i]
        if ch == "\n":
            cur_line += 1
            stmt_buf.append(ch)
            i += 1
            continue

        # Skip preprocessor lines
        if ch == "#" and (i == 0 or clean[i - 1] == "\n"):
            nl = clean.find("\n", i)
            if nl == -1:
                break
            while nl > 0 and clean[nl - 1] == "\\" and nl + 1 < n:
                cur_line += 1
                nl2 = clean.find("\n", nl + 1)
                if nl2 == -1:
                    nl = n
                    break
                nl = nl2
            i = nl
            continue

        if ch == "{":
            if _at_top_or_ns_or_extc():
                raw_head = "".join(stmt_buf).strip()
                # Strip leading preprocessor lines
                head_lines = [ln for ln in raw_head.splitlines() if not ln.lstrip().startswith("#")]
                raw_head = "\n".join(head_lines).strip()
                stmt_buf.clear()

                # Check `extern "C" {`
                if re.search(r'\bextern\s+"C"\s*$', raw_head):
                    brace_depth += 1
                    scope_stack.append(("extern_c", "", brace_depth))
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check `namespace X {`
                m_ns = re.search(r"\bnamespace\s+([A-Za-z_]\w*)\s*$", raw_head)
                if m_ns or re.search(r"\bnamespace\s*$", raw_head):
                    brace_depth += 1
                    scope_stack.append(("namespace", m_ns.group(1) if m_ns else "", brace_depth))
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check `class/struct/enum/union`
                if re.search(r"\b(?:class|struct|enum|union)\b", raw_head) and "(" not in raw_head:
                    brace_depth += 1
                    scope_stack.append(("class", "", brace_depth))
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check function definition!
                if "(" in raw_head and not _in_class() and "=" not in raw_head.split("(", 1)[0]:
                    # Compute accurate start line (skip leading blank lines in stmt_buf)
                    # Check if standalone `extern "C"` preceded this line
                    head_start = stmt_start_line
                    standalone_extc = False
                    if head_start >= 2 and clean_lines[head_start - 2].strip() == 'extern "C"':
                        standalone_extc = True
                    parsed = _parse_def_head(
                        raw_head,
                        enclosing_ns=_ns_scope(),
                        index=index,
                        in_extern_c=_in_extern_c() or standalone_extc,
                    )
                    # Find matching closing brace for body
                    body_depth = 1
                    j = i + 1
                    end_ln = cur_line
                    while j < n and body_depth > 0:
                        if clean[j] == "\n":
                            end_ln += 1
                        elif clean[j] == "{":
                            body_depth += 1
                        elif clean[j] == "}":
                            body_depth -= 1
                        j += 1

                    if parsed is not None:
                        nm = parsed["name"]
                        pct = matching_syms.get(nm)
                        is_match = pct is not None and pct >= 100.0
                        defs.append(
                            DefEntry(
                                unit=unit,
                                path=rel_path,
                                start_line=head_start,
                                header_end_line=cur_line,
                                end_line=end_ln,
                                symbol=nm,
                                mangled_symbol=nm if (parsed["is_extern_c"] or _PREMANGLED_RE.fullmatch(nm)) else None,
                                scope=parsed["scope"],
                                is_member_def=parsed["is_member_def"],
                                is_static=parsed["is_static"],
                                is_const=parsed["is_const"],
                                is_volatile=parsed["is_volatile"],
                                is_extern_c=parsed["is_extern_c"],
                                is_asm=parsed["is_asm"],
                                is_matching=is_match,
                                match_percent=pct,
                                return_raw=parsed["return_raw"],
                                return_canon=parsed["return_canon"],
                                params_raw=parsed["params_raw"],
                                params_canon=parsed["params_canon"],
                                is_variadic=parsed["is_variadic"],
                            )
                        )
                    cur_line = end_ln
                    stmt_start_line = cur_line
                    i = j
                    continue

            brace_depth += 1
            stmt_buf.clear()
            i += 1
            continue

        if ch == "}":
            if scope_stack and brace_depth == scope_stack[-1][2]:
                scope_stack.pop()
            brace_depth = max(0, brace_depth - 1)
            stmt_buf.clear()
            stmt_start_line = cur_line
            i += 1
            continue

        if ch == ";":
            if _at_top_or_ns_or_extc():
                stmt_buf.clear()
                stmt_start_line = cur_line
            i += 1
            continue

        if _at_top_or_ns_or_extc():
            if not stmt_buf:
                if ch.isspace():
                    i += 1
                    continue
                stmt_start_line = cur_line
            stmt_buf.append(ch)
        i += 1

    return defs


def _parse_free_decl_statement(
    stmt: str,
    *,
    scope: tuple[str, ...],
    index: UP.HeaderIndex,
    in_extern_c: bool,
    standalone_extc: bool,
) -> dict[str, Any] | None:
    """Parse one free / extern / local function declaration (without trailing ``;``)."""
    s = re.sub(r"\s+", " ", stmt).strip()
    if not s or "(" not in s:
        return None
    if s.startswith(("#", "typedef ", "using ", "friend ", "template ", "return ", "delete ", "new ", "throw ")):
        return None
    if re.match(r"^(?:class|struct|enum|union|namespace)\b", s):
        return None
    # Reject assignments/initializers before `(`
    before_p = s.split("(", 1)[0]
    if "=" in before_p or "::" in before_p.split()[-1] if before_p.split() else False:
        return None

    scan_s = re.sub(r"__declspec\s*\([^)]*\)", lambda m: " " * len(m.group(0)), s)
    scan_s = re.sub(r"__attribute__\s*\(\([^)]*\)\)", lambda m: " " * len(m.group(0)), scan_s)
    open_p = scan_s.find("(")
    if open_p == -1:
        return None
    depth = 0
    close_p = -1
    for idx in range(open_p, len(s)):
        if s[idx] == "(":
            depth += 1
        elif s[idx] == ")":
            depth -= 1
            if depth == 0:
                close_p = idx
                break
    if close_p == -1:
        return None

    head = s[:open_p].strip()
    params_raw = s[open_p + 1 : close_p].strip()
    tail = s[close_p + 1 :].strip()
    # Function declarations end right after `)` (or `const` / `__attribute__`)
    if tail and not re.fullmatch(r"(?:const|volatile|__attribute__\s*\(\([^)]*\)\)|\s)+", tail):
        return None
    if re.search(r"\(\s*\*\s*[A-Za-z_]\w*\s*$", head):
        return None
    if "~" in head or "operator" in head:
        return None
    if not _looks_like_param_list(params_raw):
        return None

    m_nm = re.search(r"(?<!::)([A-Za-z_]\w*)\s*$", head)
    if not m_nm:
        return None
    fn_name = m_nm.group(1)
    if fn_name in _NON_DECL_HEAD_WORDS or fn_name in _BUILTIN_TYPE_TOKENS:
        return None
    prefix = head[: m_nm.start()].strip()
    if not prefix:
        return None

    has_inline_extc = bool(UEC._EXTC_INLINE_RE.search(prefix))
    has_extern = bool(re.search(r"\bextern\b", prefix))
    is_static = bool(re.search(r"\bstatic\b", prefix))
    is_inline = bool(re.search(r"\b(?:inline|__inline)\b", prefix))
    is_extc = in_extern_c or has_inline_extc or standalone_extc

    ret_raw = re.sub(r'\bextern\s+"C"(?!\w)', " ", prefix)
    ret_raw = re.sub(
        r"\b(?:static|virtual|inline|__inline|explicit|extern|friend|DECOMP_[A-Z0-9_]+)\b",
        " ",
        ret_raw,
    )
    ret_raw = re.sub(r"__declspec\s*\([^)]*\)", " ", ret_raw)
    ret_raw = re.sub(r"__attribute__\s*\(\([^)]*\)\)", " ", ret_raw)
    ret_raw = re.sub(r"\s+", " ", ret_raw).strip()
    if not ret_raw:
        return None
    first_ret = ret_raw.split()[0].lstrip(":")
    if first_ret in _NON_DECL_HEAD_WORDS:
        return None
    # Reject call-like expressions masquerading as decls (e.g. `foo bar(x)` where `foo` is lowercase var)
    if not has_extern and not is_extc and not is_static:
        if first_ret not in _BUILTIN_TYPE_TOKENS and not first_ret[0].isupper() and not first_ret.startswith("_") and "::" not in first_ret:
            return None

    if in_extern_c:
        style = "block"
    elif has_inline_extc:
        style = "inline"
    elif standalone_extc:
        style = "standalone"
    elif has_extern:
        style = "plain_extern"
    else:
        style = "plain"

    ret_canon = UP.normalize_return_type_with_index(ret_raw, scope=scope, index=index)
    params_canon = UP.normalize_param_list_with_index(params_raw, scope=scope, index=index)
    return {
        "name": fn_name,
        "style": style,
        "is_static": is_static,
        "is_inline": is_inline,
        "is_extern_c": is_extc,
        "return_raw": ret_raw,
        "return_canon": ret_canon,
        "params_raw": params_raw,
        "params_canon": params_canon,
        "is_variadic": "..." in params_raw,
    }


def scan_file_free_declarations(
    raw_text: str,
    *,
    rel_path: str,
    is_header: bool,
    is_public_header: bool,
    index: UP.HeaderIndex,
) -> list[DeclEntry]:
    """Scan one source or header file for free, ``extern "C"``, and function-body ``extern`` decls."""
    clean = UEC.strip_comments_keep_strings(raw_text)
    raw_lines = raw_text.split("\n")
    clean_lines = clean.split("\n")
    blocks = UEC.find_extern_c_blocks(clean_lines)
    decls: list[DeclEntry] = []

    def _blk_for(ln0: int) -> UEC.ExternCBlock | None:
        for b in blocks:
            if b.open_line < ln0 < b.close_line:
                return b
        return None

    # Pass 1: brace-aware scanner at global / extern "C" / namespace scope
    scope_stack: list[tuple[str, str, int]] = []
    brace_depth = 0
    stmt_buf: list[str] = []
    stmt_start_line = 1
    cur_line = 1
    n = len(clean)
    i = 0

    def _ns_scope() -> tuple[str, ...]:
        return tuple(f[1] for f in scope_stack if f[0] == "namespace" and f[1])

    def _in_extern_c() -> bool:
        return any(f[0] == "extern_c" for f in scope_stack)

    def _at_free_level() -> bool:
        if not scope_stack:
            return brace_depth == 0
        top = scope_stack[-1]
        return top[0] in ("namespace", "extern_c") and brace_depth == top[2]

    while i < n:
        ch = clean[i]
        if ch == "\n":
            cur_line += 1
            stmt_buf.append(ch)
            i += 1
            continue

        if ch == "#" and (i == 0 or clean[i - 1] == "\n"):
            nl = clean.find("\n", i)
            if nl == -1:
                break
            while nl > 0 and clean[nl - 1] == "\\" and nl + 1 < n:
                cur_line += 1
                nl2 = clean.find("\n", nl + 1)
                if nl2 == -1:
                    nl = n
                    break
                nl = nl2
            i = nl
            continue

        if ch == "{":
            if _at_free_level():
                raw_head = "".join(stmt_buf).strip()
                raw_head = "\n".join(
                    ln for ln in raw_head.splitlines() if not ln.lstrip().startswith("#")
                ).strip()
                stmt_buf.clear()
                if re.search(r'\bextern\s+"C"\s*$', raw_head):
                    brace_depth += 1
                    scope_stack.append(("extern_c", "", brace_depth))
                    stmt_start_line = cur_line
                    i += 1
                    continue
                m_ns = re.search(r"\bnamespace\s+([A-Za-z_]\w*)\s*$", raw_head)
                if m_ns or re.search(r"\bnamespace\s*$", raw_head):
                    brace_depth += 1
                    scope_stack.append(("namespace", m_ns.group(1) if m_ns else "", brace_depth))
                    stmt_start_line = cur_line
                    i += 1
                    continue
            brace_depth += 1
            stmt_buf.clear()
            i += 1
            continue

        if ch == "}":
            if scope_stack and brace_depth == scope_stack[-1][2]:
                scope_stack.pop()
            brace_depth = max(0, brace_depth - 1)
            stmt_buf.clear()
            stmt_start_line = cur_line
            i += 1
            continue

        if ch == ";":
            if _at_free_level():
                raw_stmt = "".join(stmt_buf).strip()
                stmt_buf.clear()
                lines_s = [ln for ln in raw_stmt.splitlines() if not ln.lstrip().startswith("#")]
                raw_stmt = "\n".join(lines_s).strip()
                if raw_stmt and "(" in raw_stmt:
                    # Find actual first non-empty line (never a previous `;`/`{`/`}` line)
                    s_ln = stmt_start_line
                    while s_ln < cur_line and not clean_lines[s_ln - 1].strip():
                        s_ln += 1
                    standalone_extc = s_ln >= 2 and clean_lines[s_ln - 2].strip() == 'extern "C"'
                    blk = _blk_for(s_ln - 1)
                    ns = _ns_scope()
                    parsed = _parse_free_decl_statement(
                        raw_stmt,
                        scope=ns,
                        index=index,
                        in_extern_c=_in_extern_c() or blk is not None,
                        standalone_extc=standalone_extc,
                    )
                    if parsed is not None:
                        sym = parsed["name"]
                        # Refine s_ln so it never includes an unrelated preceding line
                        sym_pat = re.compile(rf"\b{re.escape(sym)}\b")
                        sym_ln = None
                        for cand_ln in range(s_ln, cur_line + 1):
                            if sym_pat.search(clean_lines[cand_ln - 1]):
                                sym_ln = cand_ln
                                break
                        if sym_ln is not None:
                            # Allow 1 preceding continuation line (return type / `extern "C"` on previous line)
                            # ONLY if that line has no `;`, `{`, `}` and isn't a standalone `extern "C"`
                            actual_s = sym_ln
                            while actual_s > s_ln:
                                prev_cl = clean_lines[actual_s - 2].strip()
                                if not prev_cl or prev_cl.startswith("#") or any(c in prev_cl for c in (";", "{", "}")):
                                    break
                                if prev_cl == 'extern "C"':
                                    break
                                actual_s -= 1
                            s_ln = actual_s
                        standalone_extc = s_ln >= 2 and clean_lines[s_ln - 2].strip() == 'extern "C"'
                        blk = _blk_for(s_ln - 1)
                        is_prem = bool(_PREMANGLED_RE.fullmatch(sym))
                        # Skip non-extern "C" namespace functions in headers — HeaderIndex already covers them
                        if not (is_header and ns and not parsed["is_extern_c"] and not is_prem):
                            if is_prem:
                                dk = "premangled_decl"
                            elif is_header:
                                dk = "header_extern_c" if parsed["is_extern_c"] else "header_free"
                            else:
                                dk = (
                                    "local_extern_c"
                                    if parsed["is_extern_c"]
                                    else ("local_extern" if parsed["style"] == "plain_extern" else "local_proto")
                                )
                            multi_stmt = clean_lines[cur_line - 1].count(";") > 1
                            snippet = "\n".join(raw_lines[s_ln - 1 : cur_line]).strip()
                            decls.append(
                                DeclEntry(
                                    path=rel_path,
                                    start_line=s_ln,
                                    end_line=cur_line,
                                    is_header=is_header,
                                    is_public_header=is_public_header,
                                    decl_kind=dk,
                                    style=parsed["style"],
                                    symbol=sym,
                                    scope=() if parsed["is_extern_c"] else ns,
                                    owner_kind="namespace" if (ns and not parsed["is_extern_c"]) else "global",
                                    is_static=parsed["is_static"],
                                    is_virtual=False,
                                    is_const=False,
                                    is_volatile=False,
                                    is_inline=parsed["is_inline"],
                                    is_extern_c=parsed["is_extern_c"],
                                    is_premangled=is_prem,
                                    return_raw=parsed["return_raw"],
                                    return_canon=parsed["return_canon"],
                                    params_raw=parsed["params_raw"],
                                    params_canon=parsed["params_canon"],
                                    is_variadic=parsed["is_variadic"],
                                    multi_stmt_line=multi_stmt,
                                    block_open_line=blk.open_line if blk is not None else None,
                                    block_close_line=blk.close_line if blk is not None else None,
                                    has_pp_in_block=blk.has_preprocessor if blk is not None else False,
                                    in_function_body=False,
                                    raw_snippet=snippet,
                                )
                            )
                stmt_start_line = cur_line
            i += 1
            continue

        if _at_free_level():
            if not stmt_buf:
                if ch.isspace():
                    i += 1
                    continue
                stmt_start_line = cur_line
            stmt_buf.append(ch)
        i += 1

    # Pass 2: function-body `extern [\"C\"] Ret name(params);` declarations (e.g. CCollepedia.cpp:365)
    if not is_header:
        seen_spans = [(d.start_line, d.end_line, d.symbol) for d in decls]
        for idx0, ln in enumerate(clean_lines):
            stripped = ln.strip()
            if not stripped.startswith("extern ") or "(" not in stripped or ";" not in stripped:
                continue
            stmt_no_semi = stripped.split(";", 1)[0].strip()
            parsed = _parse_free_decl_statement(
                stmt_no_semi,
                scope=(),
                index=index,
                in_extern_c=False,
                standalone_extc=False,
            )
            if parsed is None:
                continue
            ln1 = idx0 + 1
            if any(a <= ln1 <= b and s == parsed["name"] for a, b, s in seen_spans):
                continue
            sym = parsed["name"]
            is_prem = bool(_PREMANGLED_RE.fullmatch(sym))
            dk = "premangled_decl" if is_prem else ("local_extern_c" if parsed["is_extern_c"] else "local_extern")
            decls.append(
                DeclEntry(
                    path=rel_path,
                    start_line=ln1,
                    end_line=ln1,
                    is_header=False,
                    is_public_header=False,
                    decl_kind=dk,
                    style=parsed["style"],
                    symbol=sym,
                    scope=(),
                    owner_kind="global",
                    is_static=False,
                    is_virtual=False,
                    is_const=False,
                    is_volatile=False,
                    is_inline=parsed["is_inline"],
                    is_extern_c=parsed["is_extern_c"],
                    is_premangled=is_prem,
                    return_raw=parsed["return_raw"],
                    return_canon=parsed["return_canon"],
                    params_raw=parsed["params_raw"],
                    params_canon=parsed["params_canon"],
                    is_variadic=parsed["is_variadic"],
                    multi_stmt_line=ln.count(";") > 1,
                    in_function_body=True,
                    raw_snippet=raw_lines[idx0].strip(),
                )
            )
    return decls


def _header_member_to_decl_entry(
    m: UP.HeaderMember,
    raw_lines: list[str],
) -> DeclEntry:
    """Convert an indexed ``unpremangle.HeaderMember`` into a ``DeclEntry`` with exact line bounds."""
    # Note: UP._scan_header_file sets `m.line` when stmt_buf begins right after the previous `;`,
    # which may be 1+ lines above the actual declaration. Locate the exact line containing `m.name`!
    s_ln = max(1, m.line)
    if raw_lines:
        sym_pat = (
            re.compile(r"\boperator\b")
            if m.name.startswith("operator")
            else re.compile(rf"\b{re.escape(m.name)}\b")
        )
        found_ln: int | None = None
        for j in range(max(0, m.line - 1), min(len(raw_lines), m.line + 12)):
            cl = UEC.strip_comments_keep_strings(raw_lines[j])
            if sym_pat.search(cl) and "(" in cl:
                found_ln = j + 1
                break
        if found_ln is None:
            for j in range(max(0, m.line - 1), min(len(raw_lines), m.line + 12)):
                cl = UEC.strip_comments_keep_strings(raw_lines[j])
                if sym_pat.search(cl):
                    found_ln = j + 1
                    break
        if found_ln is not None:
            s_ln = found_ln
            # Walk back 1 line ONLY if the preceding line is a return-type continuation (no `;`, `{`, `}`, `:`, `#`)
            while s_ln > max(1, m.line):
                prev_cl = UEC.strip_comments_keep_strings(raw_lines[s_ln - 2]).strip()
                if not prev_cl or prev_cl.startswith("#") or any(c in prev_cl for c in (";", "{", "}", ":")):
                    break
                s_ln -= 1

    e_ln = s_ln
    # Find closing `;` (or `{` for inline) up to 8 lines down
    for j in range(s_ln - 1, min(s_ln + 8, len(raw_lines))):
        cl = UEC.strip_comments_keep_strings(raw_lines[j])
        if ";" in cl or "{" in cl:
            e_ln = j + 1
            break
    snippet = "\n".join(raw_lines[s_ln - 1 : e_ln]).strip() if 0 <= s_ln - 1 < len(raw_lines) else ""
    multi_stmt = False
    if 0 <= e_ln - 1 < len(raw_lines):
        multi_stmt = UEC.strip_comments_keep_strings(raw_lines[e_ln - 1]).count(";") > 1
    return DeclEntry(
        path=m.header_path,
        start_line=s_ln,
        end_line=e_ln,
        is_header=True,
        is_public_header=m.is_public_header,
        decl_kind="header_namespace" if m.owner_kind == "namespace" else "header_member",
        style="namespace_fn" if m.owner_kind == "namespace" else "class_member",
        symbol=m.name,
        scope=m.scope,
        owner_kind=m.owner_kind,
        is_static=m.is_static,
        is_virtual=m.is_virtual,
        is_const=m.is_const,
        is_volatile=m.is_volatile,
        is_inline=m.is_inline,
        is_extern_c=False,
        is_premangled=False,
        return_raw=m.return_raw,
        return_canon=m.return_canon,
        params_raw=m.params_raw,
        params_canon=m.params_canon,
        is_variadic=m.is_variadic,
        multi_stmt_line=multi_stmt,
        access=m.access,
        raw_snippet=snippet,
    )


# ---------------------------------------------------------------------------
# Call-site analysis (NEVER adds casts; detects incompatible callers)
# ---------------------------------------------------------------------------

@dataclass
class CallSiteInfo:
    """One call or address-of occurrence of a function in a file."""

    file_path: str
    line: int
    kind: str  # "call" | "addr_of_void" | "addr_of_typed"
    args_raw: list[str] = field(default_factory=list)
    arg_types: list[str | None] = field(default_factory=list)
    ret_usage: str = "discarded"  # "discarded" | "bool_test" | "static_cast" | "used"
    snippet: str = ""


def _infer_arg_type(
    expr: str,
    *,
    env: Mapping[str, str],
    scope: tuple[str, ...],
    enclosing_class: str | None,
    enclosing_const: bool,
    index: UP.HeaderIndex,
) -> str | None:
    """Best-effort static type inference for one call argument expression."""
    s = UP._strip_outer_parens(expr)
    if not s:
        return None
    if s in ("NULL", "0", "0L", "0U", "0UL"):
        return "__NULL_OR_ZERO__"
    if s in ("true", "false"):
        return "bool"
    if s.startswith('"') and s.endswith('"'):
        return "const char*"
    if s.startswith("'") and s.endswith("'"):
        return "char"
    if re.fullmatch(r"-?\d+\.\d*[fF]?", s):
        return "float" if s[-1] in "fF" else "double"
    if re.fullmatch(r"-?(?:0x[0-9a-fA-F]+|\d+)[uUlL]*", s):
        return "__INT_LIT__"
    # C++ cast
    m_cc = re.match(r"^(?:static_cast|reinterpret_cast|const_cast|dynamic_cast)\s*<\s*([^>]+?)\s*>\s*\(", s)
    if m_cc:
        return UP._canonicalize_base_and_suffix(
            m_cc.group(1), scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
    # C-style cast `(Type)expr`
    m_c = re.match(r"^\(\s*((?:const\s+|volatile\s+|struct\s+|class\s+|unsigned\s+|signed\s+)*[A-Za-z_:][\w:<>]*(?:\s*(?:const\s+)?[*&])*)\s*\)\s*\S", s)
    if m_c:
        cand = m_c.group(1).strip()
        if cand.split()[0] not in _NON_DECL_HEAD_WORDS:
            cty = UP._canonicalize_base_and_suffix(
                cand, scope=scope, index=index, strip_param_name=False, top_level_param=False
            )
            if cty:
                return cty
    # Build dummy Occurrence to reuse UP._infer_value_type
    dummy_occ = UP.Occurrence(
        symbol="",
        kind="call",
        start=0,
        end=0,
        line=1,
        enclosing_class=enclosing_class,
        enclosing_namespace=scope,
        enclosing_const=enclosing_const,
    )
    if s.startswith("&") and not s.startswith("&&"):
        inner = UP._infer_value_type(s[1:].strip(), occ=dummy_occ, env=env, scope=scope, index=index)
        if inner:
            return inner + "*"
        return None
    return UP._infer_value_type(s, occ=dummy_occ, env=env, scope=scope, index=index)


def _classify_return_usage(masked: str, start: int, close_p: int) -> str:
    """Classify how a call expression ``masked[start:close_p+1]`` uses its return value."""
    # Look backwards to statement boundary
    prev_semi = max(masked.rfind(";", 0, start), masked.rfind("{", 0, start), masked.rfind("}", 0, start))
    before = masked[prev_semi + 1 : start].strip()
    # Look forwards after `)`
    j = close_p + 1
    while j < len(masked) and masked[j].isspace():
        j += 1
    after_ch = masked[j] if j < len(masked) else ""

    # Pure discarded statement: `sym(...);` or `(void)sym(...);`
    if after_ch == ";" and (not before or re.fullmatch(r"\(\s*void\s*\)", before)):
        return "discarded"
    if before.endswith("static_cast") or re.search(r"\bstatic_cast\s*<[^>]+>\s*\($", before):
        return "static_cast"
    if re.search(r"\b(?:if|while)\s*\(\s*!?\s*$", before) and after_ch == ")":
        return "bool_test"
    return "used"


def find_call_sites_in_file(
    raw_text: str,
    rel_path: str,
    symbol: str,
    decl_line_ranges: Sequence[tuple[int, int]],
    def_line_ranges: Sequence[tuple[int, int]],
    index: UP.HeaderIndex,
    file_env: Mapping[str, str],
    *,
    precomputed: tuple[str, list[str], list[Any]] | None = None,
) -> list[CallSiteInfo]:
    """Find every call and address-of site for *symbol* in *raw_text*."""
    if symbol not in raw_text:
        return []
    if precomputed is not None:
        masked, raw_lines, enclosing_fns = precomputed
    else:
        masked = UEC.mask_comments_and_strings(raw_text)
        clean = UEC.strip_comments_keep_strings(raw_text)
        raw_lines = raw_text.splitlines()
        enclosing_fns = UP._find_enclosing_functions(clean)
    pat = re.compile(rf"\b{re.escape(symbol)}\b")
    out: list[CallSiteInfo] = []

    def _enclosing(pos: int) -> tuple[str | None, tuple[str, ...], bool, int, str]:
        for bopen, bclose, ecls, ens, econst, head in enclosing_fns:
            if bopen <= pos <= bclose:
                return ecls, ens, econst, bopen, head
        return None, (), False, 0, ""

    for m in pat.finditer(masked):
        start, end = m.start(), m.end()
        line = UP._line_of_offset(masked, start)
        if any(a <= line <= b for a, b in decl_line_ranges):
            continue
        if any(a <= line <= b for a, b in def_line_ranges):
            continue
        # Skip preprocessor directives
        ls = masked.rfind("\n", 0, start) + 1
        if masked[ls:start].lstrip().startswith("#"):
            continue
        # Check preceding token
        j = start - 1
        while j >= 0 and masked[j].isspace():
            j -= 1
        prev_ch = masked[j] if j >= 0 else ""
        prev2 = masked[max(0, j - 1) : j + 1] if j >= 0 else ""
        if prev_ch == "." or prev2 == "->":
            continue
        # Check following token
        k = end
        while k < len(masked) and masked[k].isspace():
            k += 1
        next_ch = masked[k] if k < len(masked) else ""
        snippet = raw_lines[line - 1].strip() if 0 <= line - 1 < len(raw_lines) else ""

        if next_ch == "(":
            parsed = UP._find_balanced_call_args(masked, k)
            if parsed is None:
                continue
            close_p, arg_spans = parsed
            # Skip uncaptured top-level definitions/declarations ONLY when truly outside a function body
            after_p = close_p + 1
            while after_p < len(masked) and masked[after_p].isspace():
                after_p += 1
            ecls, ens, econst, ef_start, ef_head = _enclosing(start)
            before_on_line = masked[ls:start].strip()
            if after_p < len(masked) and masked[after_p] == "{" and ef_start == 0:
                continue
            if (
                ef_start == 0
                and after_p < len(masked)
                and masked[after_p] == ";"
                and before_on_line
                and not before_on_line.endswith(("=", "(", ",", "return", "?", ":", "&&", "||", "!"))
                and "(" not in before_on_line
                and re.match(r'^(?:extern\b|static\b|virtual\b|inline\b|__inline\b)', before_on_line)
            ):
                continue
            args_raw = [raw_text[a0:a1].strip() for a0, a1 in arg_spans]
            local_env: dict[str, str] = dict(file_env)
            scope = tuple(ecls.split("::")) if ecls else ens
            if ef_head:
                p0, p1 = ef_head.find("("), ef_head.rfind(")")
                if p0 != -1 and p1 > p0:
                    local_env.update(UP._extract_var_decls_from_text(ef_head[p0 : p1 + 1], index, scope))
            if ef_start > 0 and start > ef_start:
                local_env.update(UP._extract_var_decls_from_text(masked[ef_start:start], index, scope))
            arg_types = [
                _infer_arg_type(
                    a,
                    env=local_env,
                    scope=scope,
                    enclosing_class=ecls,
                    enclosing_const=econst,
                    index=index,
                )
                for a in args_raw
            ]
            ret_usage = _classify_return_usage(masked, start, close_p)
            out.append(
                CallSiteInfo(
                    file_path=rel_path,
                    line=line,
                    kind="call",
                    args_raw=args_raw,
                    arg_types=arg_types,
                    ret_usage=ret_usage,
                    snippet=snippet,
                )
            )
        else:
            # Address-of or vtable slot entry (`(void*)&sym`, `(u32)&sym`, `reinterpret_cast<...>(&sym)`, table entry)
            before_line = masked[ls:start].strip()
            is_untyped_cast = bool(
                re.search(
                    r"(?:\(\s*(?:const\s+)?(?:void\s*\*+|u32|s32|int|unsigned\s+long|long|uintptr_t)\s*\)|"
                    r"reinterpret_cast\s*<[^>]+>\s*\()\s*&?\s*$",
                    before_line,
                )
            )
            is_table_entry = bool(re.search(r"(?:^|[,{])\s*&?\s*$", before_line))
            out.append(
                CallSiteInfo(
                    file_path=rel_path,
                    line=line,
                    kind="addr_of_void" if (is_untyped_cast or is_table_entry) else "addr_of_typed",
                    snippet=snippet,
                )
            )
    return out


# ---------------------------------------------------------------------------
# Disagreement classification & canonical signature selection
# ---------------------------------------------------------------------------

def _classify_param_diff(old_p: str, new_p: str) -> str:
    """Return ``'const_ref_ptr'`` if base type matches, else ``'param_types'``."""
    if _strip_type_quals_and_indirection(old_p) == _strip_type_quals_and_indirection(new_p):
        return "const_ref_ptr"
    return "param_types"


def classify_decl_vs_canonical(
    decl: DeclEntry,
    canon: CanonicalSig,
    *,
    is_class_member_family: bool,
    owner_scope: tuple[str, ...],
) -> list[str]:
    """Compare one *decl* against *canon* and return sorted disagreement kinds."""
    kinds: set[str] = set()

    # 1. Return type
    if (
        canon.return_canon is not None
        and decl.return_canon is not None
        and decl.return_canon != canon.return_canon
    ):
        kinds.add("return_type")

    # 2. Static vs member check
    if is_class_member_family and decl.decl_kind == "header_member" and canon.is_static is not None:
        if decl.is_static != canon.is_static:
            kinds.add("static_vs_member")

    # 3. Method const/volatile check (for non-static class member declarations)
    if is_class_member_family and decl.decl_kind == "header_member" and not decl.is_static:
        if decl.is_const != canon.is_const or decl.is_volatile != canon.is_volatile:
            kinds.add("const_ref_ptr")

    # 4. Parameter comparison (accounting for implicit `this` on premangled extern "C" decls)
    if canon.params_canon is not None and decl.params_canon is not None:
        expected = canon.params_canon
        actual = decl.params_canon
        is_nonstatic_premangled = (
            is_class_member_family
            and decl.is_premangled
            and canon.is_static is False
        )
        if is_nonstatic_premangled:
            # Expect `this` pointer as param 0 followed by `expected`
            if len(actual) == len(expected) + 1:
                # Param 0 is `this` pointer; check remaining params against expected
                for ap, ep in zip(actual[1:], expected):
                    if ap != ep:
                        kinds.add(_classify_param_diff(ap, ep))
                # Also check if param 0 is a non-pointer (clearly wrong!)
                p0_c, _p0_b, p0_d, _p0_r = _split_const_ptr(actual[0])
                if p0_d == 0:
                    kinds.add("param_types")
                elif canon.is_const and not p0_c and actual[0] != "void*":
                    kinds.add("const_ref_ptr")
            elif len(actual) == len(expected) and decl.params_raw.strip() != "":
                # Premangled decl omitted `this` or header static-ness disagrees!
                kinds.add("param_count")
            else:
                kinds.add("param_count")
        else:
            # Direct parameter comparison (free functions, static/namespace members, or class member decls)
            if len(actual) != len(expected):
                # Check if a premangled decl passed an extra `this` pointer for a static member
                if (
                    is_class_member_family
                    and decl.is_premangled
                    and canon.is_static is True
                    and len(actual) == len(expected) + 1
                    and actual[1:] == expected
                    and actual[0].endswith("*")
                ):
                    kinds.add("static_vs_member")
                else:
                    kinds.add("param_count")
            else:
                for ap, ep in zip(actual, expected):
                    if ap != ep:
                        kinds.add(_classify_param_diff(ap, ep))

    return [k for k in DISAGREEMENT_KINDS if k in kinds]


def _pick_canonical_signature(
    *,
    defs: Sequence[DefEntry],
    decls: Sequence[DeclEntry],
    dem: DemangledSymbol | None,
    asm_ev: AsmReturnEvidence | None,
    is_class_member_family: bool,
    index: UP.HeaderIndex,
) -> tuple[CanonicalSig, DefEntry | None]:
    """Select the canonical signature with strict precedence: definition > mangled name > majority."""
    # Sort definitions: matching first, then non-asm, then earliest path
    sorted_defs = sorted(
        defs,
        key=lambda d: (0 if d.is_matching else 1, 0 if not d.is_asm else 1, d.path, d.start_line),
    )
    primary_def = sorted_defs[0] if sorted_defs else None

    header_decls = [d for d in decls if d.decl_kind in ("header_member", "header_namespace", "header_free", "header_extern_c")]
    pub_header_decls = [d for d in header_decls if d.is_public_header]
    member_header_decls = [d for d in decls if d.decl_kind in ("header_member", "header_namespace")]

    evidence: dict[str, Any] = {}

    primary_def_is_premangled = primary_def is not None and (
        primary_def.is_extern_c or bool(_PREMANGLED_RE.fullmatch(primary_def.symbol))
    )

    # Determine `is_static` for class member families
    is_static: bool | None = None
    if is_class_member_family:
        if dem is not None and dem.scope and "::".join(dem.scope) not in index.classes:
            # Namespace scope
            is_static = True
        elif member_header_decls:
            # Check if header says static vs non-static, corroborated by definition!
            hdr_static_votes = collections.Counter(d.is_static for d in member_header_decls)
            is_static = hdr_static_votes.most_common(1)[0][0]
            if primary_def is not None and primary_def_is_premangled and primary_def.params_canon is not None and dem is not None:
                if len(primary_def.params_canon) == len(dem.param_canonical_sig) + 1:
                    p0 = primary_def.params_canon[0]
                    if p0.endswith("*") and (
                        dem.owner_name and dem.owner_name in p0 or p0 in ("void*", "unsigned char*")
                    ):
                        is_static = False
                elif len(primary_def.params_canon) == len(dem.param_canonical_sig) and len(dem.param_canonical_sig) == 0:
                    # 0-arg extern "C" def cannot take `this` -> static!
                    is_static = True
        elif primary_def is not None:
            if primary_def.is_member_def:
                is_static = primary_def.is_static
            elif primary_def_is_premangled and primary_def.params_canon is not None and dem is not None:
                if len(primary_def.params_canon) == len(dem.param_canonical_sig) + 1 and primary_def.params_canon[0].endswith("*"):
                    is_static = False
                else:
                    is_static = True

    # Detect placeholder `Fv` mangling: premangled `...Fv` definition taking real args
    mangled_is_placeholder = False
    if (
        dem is not None
        and primary_def is not None
        and primary_def_is_premangled
        and primary_def.params_canon is not None
        and dem.param_canonical_sig == ()
    ):
        expected_with_this = 1 if (is_class_member_family and is_static is False) else 0
        if len(primary_def.params_canon) > expected_with_this:
            mangled_is_placeholder = True
            evidence["mangled_is_placeholder"] = True
            evidence["placeholder_detail"] = {
                "mangled_params": list(dem.param_canonical_sig),
                "def_params": list(primary_def.params_canon),
            }

    # --- 1. Canonical PARAMETERS (definition > mangled name > header/decl majority) ---
    params_raw = ""
    params_canon: tuple[str, ...] | None = None
    is_const = False
    is_volatile = False
    is_variadic = False
    param_source = "decl_majority"

    if primary_def is not None and primary_def.params_canon is not None:
        # If this is a non-static premangled definition, strip leading `this` for C++ member canonical sig
        if (
            is_class_member_family
            and primary_def_is_premangled
            and is_static is False
            and len(primary_def.params_canon) >= 1
            and primary_def.params_canon[0].endswith("*")
            and (dem is None or len(primary_def.params_canon) == len(dem.param_canonical_sig) + 1 or mangled_is_placeholder)
        ):
            def_p_parts = UEC._split_top_level_args(primary_def.params_raw)
            params_raw = ", ".join(def_p_parts[1:]) if len(def_p_parts) > 1 else ""
            params_canon = primary_def.params_canon[1:]
            p0_c, _, _, _ = _split_const_ptr(primary_def.params_canon[0])
            is_const = dem.is_const if dem is not None else p0_c
            is_volatile = dem.is_volatile if dem is not None else False
        else:
            params_raw = primary_def.params_raw
            params_canon = primary_def.params_canon
            is_const = primary_def.is_const if primary_def.is_member_def else (dem.is_const if dem is not None else False)
            is_volatile = primary_def.is_volatile if primary_def.is_member_def else (dem.is_volatile if dem is not None else False)
        is_variadic = primary_def.is_variadic
        param_source = "definition_matching" if primary_def.is_matching else "definition_nonmatching"
        evidence["param_def"] = {
            "path": primary_def.path,
            "line": primary_def.start_line,
            "unit": primary_def.unit,
            "is_matching": primary_def.is_matching,
            "match_percent": primary_def.match_percent,
        }
        # If mangled name is REAL (not placeholder) and definition is extern "C" with sloppy `void*`,
        # prefer mangled name for C++ member parameter types when arity agrees!
        if (
            dem is not None
            and not mangled_is_placeholder
            and primary_def.is_extern_c
            and params_canon != dem.param_canonical_sig
            and len(params_canon) == len(dem.param_canonical_sig)
        ):
            # Keep mangled name as ground truth for C++ member types (e.g. `void*` in extern "C" vs `CEventFile*` in mangled symbol)
            evidence["def_vs_mangled_params"] = {
                "def_params": list(params_canon),
                "mangled_params": list(dem.param_canonical_sig),
            }
            params_canon = dem.param_canonical_sig
            params_raw = ", ".join(dem.param_canonical_sig)
            is_const = dem.is_const
            is_volatile = dem.is_volatile
            is_variadic = dem.is_variadic
            param_source = "mangled_name"
            evidence["mangled_symbol"] = dem.mangled
    elif dem is not None and not mangled_is_placeholder:
        params_canon = dem.param_canonical_sig
        params_raw = ", ".join(dem.param_canonical_sig)
        is_const = dem.is_const
        is_volatile = dem.is_volatile
        is_variadic = dem.is_variadic
        param_source = "mangled_name"
        evidence["mangled_symbol"] = dem.mangled
    else:
        # Majority of declarations (public headers preferred)
        pool = pub_header_decls or header_decls or list(decls)
        valid = [d for d in pool if d.params_canon is not None]
        if valid:
            votes = collections.Counter(d.params_canon for d in valid)
            best_sig, best_cnt = votes.most_common(1)[0]
            rep = next(d for d in valid if d.params_canon == best_sig)
            params_canon = best_sig
            params_raw = rep.params_raw
            is_const = rep.is_const
            is_volatile = rep.is_volatile
            is_variadic = rep.is_variadic
            param_source = "header_decl" if rep.is_header else "decl_majority"
            evidence["param_votes"] = {
                "winner": list(best_sig),
                "count": best_cnt,
                "total": len(valid),
                "rep_file": f"{rep.path}:{rep.start_line}",
            }

    # --- 2. Canonical RETURN TYPE (definition > asm r3/f1 + header > header > decl majority) ---
    return_raw = "void"
    return_canon: str | None = "void"
    return_source = "unknown"

    if primary_def is not None and primary_def.return_canon is not None:
        return_raw = primary_def.return_raw
        return_canon = primary_def.return_canon
        return_source = "definition_matching" if primary_def.is_matching else "definition_nonmatching"
        evidence["return_def"] = {
            "path": primary_def.path,
            "line": primary_def.start_line,
            "is_matching": primary_def.is_matching,
            "return_raw": primary_def.return_raw,
        }
    elif dem is not None and dem.return_type is not None:
        # Conversion operator encodes return type
        return_canon = dem.return_type.canonical
        return_raw = return_canon
        return_source = "mangled_name"
    else:
        if asm_ev is not None and (asm_ev.callers_total > 0 or asm_ev.callee_found):
            evidence["asm_return_evidence"] = asdict(asm_ev)

        # Candidate return types from headers first, then all decls
        hdr_valid = [d for d in (pub_header_decls or header_decls) if d.return_canon is not None]
        all_valid = [d for d in decls if d.return_canon is not None]

        # If ASM evidence proves void vs non-void or float, filter candidates that agree with ASM!
        def _matches_asm(ret_c: str, kind: str) -> bool:
            if kind == "unknown":
                return True
            if kind == "void":
                return ret_c == "void"
            if kind == "float":
                return ret_c in _C_FLOAT_TYPES
            if kind == "pointer":
                return ret_c.endswith("*") or ret_c.endswith("&")
            if kind == "bool_or_u8":
                return ret_c in ("bool", "unsigned char", "signed char", "char", "int", "unsigned long", "long")
            if kind == "int_or_ptr":
                return ret_c != "void" and ret_c not in _C_FLOAT_TYPES
            return True

        asm_kind = asm_ev.inferred_kind if asm_ev is not None else "unknown"
        if hdr_valid:
            asm_hdr = [d for d in hdr_valid if _matches_asm(d.return_canon or "", asm_kind)]
            chosen_pool = asm_hdr if asm_hdr else hdr_valid
            votes = collections.Counter(d.return_canon for d in chosen_pool)
            best_ret, best_cnt = votes.most_common(1)[0]
            rep = next(d for d in chosen_pool if d.return_canon == best_ret)
            return_canon = best_ret
            return_raw = rep.return_raw
            return_source = "asm_r3_f1+header" if (asm_kind != "unknown" and asm_hdr) else "header_decl"
            evidence["return_header"] = f"{rep.path}:{rep.start_line} ({rep.return_raw})"
        elif all_valid:
            asm_all = [d for d in all_valid if _matches_asm(d.return_canon or "", asm_kind)]
            chosen_pool = asm_all if asm_all else all_valid
            votes = collections.Counter(d.return_canon for d in chosen_pool)
            best_ret, best_cnt = votes.most_common(1)[0]
            rep = next(d for d in chosen_pool if d.return_canon == best_ret)
            return_canon = best_ret
            return_raw = rep.return_raw
            return_source = "asm_r3_f1+decl" if (asm_kind != "unknown" and asm_all) else "decl_majority"
            evidence["return_votes"] = {"winner": best_ret, "count": best_cnt, "total": len(chosen_pool)}

    return (
        CanonicalSig(
            return_raw=return_raw,
            return_canon=return_canon,
            params_raw=params_raw,
            params_canon=params_canon,
            is_const=is_const,
            is_volatile=is_volatile,
            is_static=is_static,
            is_variadic=is_variadic,
            param_source=param_source,
            return_source=return_source,
            evidence=evidence,
        ),
        primary_def,
    )


# ---------------------------------------------------------------------------
# Caller compatibility & type visibility checks (NEVER inserts casts!)
# ---------------------------------------------------------------------------

def _is_return_change_compatible(
    old_ret: str | None,
    new_ret: str | None,
    call_sites: Sequence[CallSiteInfo],
    index: UP.HeaderIndex,
) -> tuple[bool, list[str]]:
    """True if changing return type ``old_ret -> new_ret`` is safe for all *call_sites* without casts."""
    if old_ret == new_ret or new_ret is None:
        return True, []
    calls = [c for c in call_sites if c.kind == "call"]
    typed_addrs = [c for c in call_sites if c.kind == "addr_of_typed"]
    reasons: list[str] = []
    if typed_addrs:
        reasons.append("typed_func_ptr_addr_of")
        return False, reasons
    if not calls:
        # Only void* vtable entries or unused decl -> always safe!
        return True, []

    all_discarded = all(c.ret_usage == "discarded" for c in calls)
    if new_ret == "void":
        if all_discarded:
            return True, []
        return False, ["caller_uses_return_of_void"]

    if old_ret == "void":
        if all_discarded:
            return True, []
        return False, ["caller_return_usage_mismatch"]

    if all_discarded:
        return True, []

    # Same 32-bit integral width & signedness (`int` <-> `long`, `unsigned int` <-> `unsigned long`)
    if (old_ret in _C_INT_32_SIGNED and new_ret in _C_INT_32_SIGNED) or (
        old_ret in _C_INT_32_UNSIGNED and new_ret in _C_INT_32_UNSIGNED
    ):
        return True, []

    # `void*` -> `T*` (C++ implicitly converts `T*` to `void*`; reject only `static_cast`)
    if old_ret == "void*" and new_ret.endswith("*") and not new_ret.startswith("const "):
        if any(c.ret_usage == "static_cast" for c in calls):
            return False, ["caller_static_cast_on_return"]
        return True, []

    # `const void*` -> `const T*` or `T*`
    if old_ret == "const void*" and new_ret.endswith("*"):
        if any(c.ret_usage == "static_cast" for c in calls):
            return False, ["caller_static_cast_on_return"]
        return True, []

    # `Derived*` -> `Base*`? No, callers expecting `Derived*` cannot implicitly take `Base*`;
    # `Base*` -> `Derived*` IS an implicit upcast!
    if old_ret and old_ret.endswith("*") and new_ret.endswith("*"):
        oc, ob, od, _ = _split_const_ptr(old_ret)
        nc, nb, nd, _ = _split_const_ptr(new_ret)
        if od == 1 and nd == 1 and (oc or not nc):
            if nb == ob or index.is_derived_or_same(nb, ob):
                return True, []
        return False, ["incompatible_pointer_return"]

    # `int`/`u32` <-> `bool` when only tested in `if (fn())` can still change PPC mask (`clrlwi`) -> flag review
    if (old_ret in _C_INTEGRAL_TYPES and new_ret in _C_INTEGRAL_TYPES) and (
        "bool" in (old_ret, new_ret)
        or "unsigned char" in (old_ret, new_ret)
        or "signed char" in (old_ret, new_ret)
        or "short" in (old_ret, new_ret)
        or "unsigned short" in (old_ret, new_ret)
    ):
        return False, ["scalar_return_width_or_bool_change"]

    if old_ret in _C_FLOAT_TYPES or new_ret in _C_FLOAT_TYPES:
        return False, ["float_return_change"]

    return False, ["incompatible_return_type"]


def _is_arg_type_compatible_with_param(
    arg_ty: str | None,
    target_ty: str,
    index: UP.HeaderIndex,
) -> bool:
    """True if an expression of static type *arg_ty* implicitly converts to *target_ty* cleanly."""
    if arg_ty is None:
        return False
    if arg_ty == target_ty:
        return True
    if arg_ty == "__NULL_OR_ZERO__":
        return target_ty.endswith("*") or target_ty in _C_INTEGRAL_TYPES or target_ty in _C_FLOAT_TYPES
    if arg_ty == "__INT_LIT__":
        return target_ty in _C_INTEGRAL_TYPES
    # Pointer compatibility
    if target_ty.endswith("*"):
        if not arg_ty.endswith("*"):
            return False
        tc, tb, td, _ = _split_const_ptr(target_ty)
        ac, ab, ad, _ = _split_const_ptr(arg_ty)
        if ac and not tc:
            return False
        if td == 1 and ad == 1:
            if tb == "void":
                return True
            if ab == tb or index.is_derived_or_same(ab, tb):
                return True
        return False
    # Reference compatibility
    if target_ty.endswith("&"):
        tc, tb, td, _ = _split_const_ptr(target_ty)
        ac, ab, ad, _ = _split_const_ptr(arg_ty)
        if td == ad == 0 and (tc or not ac):
            return ab == tb or index.is_derived_or_same(ab, tb)
        return False
    # 32-bit integral equivalence
    if (arg_ty in _C_INT_32_SIGNED and target_ty in _C_INT_32_SIGNED) or (
        arg_ty in _C_INT_32_UNSIGNED and target_ty in _C_INT_32_UNSIGNED
    ):
        return True
    return False


def _is_params_change_compatible(
    old_params: tuple[str, ...] | None,
    new_params: tuple[str, ...] | None,
    call_sites: Sequence[CallSiteInfo],
    index: UP.HeaderIndex,
    *,
    is_variadic: bool = False,
) -> tuple[bool, list[str]]:
    """True if changing params ``old_params -> new_params`` is safe for all *call_sites* without casts."""
    if old_params == new_params or new_params is None:
        return True, []
    calls = [c for c in call_sites if c.kind == "call"]
    typed_addrs = [c for c in call_sites if c.kind == "addr_of_typed"]
    if typed_addrs:
        return False, ["typed_func_ptr_addr_of"]
    if not calls:
        return True, []

    fixed_n = len(new_params) - (1 if is_variadic else 0)
    reasons: list[str] = []

    # 1. Arity check on every call site
    for cs in calls:
        if is_variadic:
            if len(cs.args_raw) < fixed_n:
                reasons.append("caller_arg_count_mismatch")
                return False, reasons
        else:
            if len(cs.args_raw) != fixed_n:
                reasons.append("caller_arg_count_mismatch")
                return False, reasons

    # 2. Per-parameter type compatibility
    for idx in range(fixed_n):
        new_ty = new_params[idx]
        old_ty = old_params[idx] if (old_params is not None and idx < len(old_params)) else None
        if old_ty == new_ty:
            continue

        # Widening conversions that are unconditionally safe in C++ with zero codegen change:
        if old_ty is not None:
            # T* -> void* or const void*
            if old_ty.endswith("*") and not old_ty.startswith("const ") and new_ty in ("void*", "const void*"):
                continue
            if old_ty.endswith("*") and new_ty == "const void*":
                continue
            # T* -> const T* or T& -> const T&
            oc, ob, od, oref = _split_const_ptr(old_ty)
            nc, nb, nd, nref = _split_const_ptr(new_ty)
            if od == nd and oref == nref and (od > 0 or oref) and not oc and nc and ob == nb:
                continue
            # Derived* -> Base*
            if od == 1 and nd == 1 and (nc or not oc) and index.is_derived_or_same(ob, nb):
                continue
            # int <-> long (s32) or unsigned int <-> unsigned long (u32) (identical 32-bit PPC ABI)
            if (old_ty in _C_INT_32_SIGNED and new_ty in _C_INT_32_SIGNED) or (
                old_ty in _C_INT_32_UNSIGNED and new_ty in _C_INT_32_UNSIGNED
            ):
                continue
            # Pointer <-> reference syntax incompatibility
            if (od > 0 and nref) or (oref and nd > 0):
                reasons.append("ptr_vs_ref_caller_syntax")
                continue
            # float <-> double ABI risk (`frsp`)
            if (old_ty in _C_FLOAT_TYPES and new_ty in _C_FLOAT_TYPES) and old_ty != new_ty:
                # Safe only if every caller already passes the exact target type
                if all(
                    idx < len(cs.arg_types) and cs.arg_types[idx] == new_ty
                    for cs in calls
                ):
                    continue
                reasons.append("float_double_abi_risk")
                continue

        # Otherwise (e.g. `void* -> T*`, `A* -> B*`, `int -> u16`, or old decl had `()`):
        # Verify EVERY call site already passes a compatible expression type! Never insert casts!
        all_ok = True
        for cs in calls:
            aty = cs.arg_types[idx] if idx < len(cs.arg_types) else None
            if not _is_arg_type_compatible_with_param(aty, new_ty, index):
                all_ok = False
                break
        if not all_ok:
            if old_ty is not None and old_ty in _C_INTEGRAL_TYPES and new_ty in _C_INTEGRAL_TYPES:
                reasons.append("caller_scalar_width_mismatch")
            else:
                reasons.append("caller_arg_type_mismatch")

    return (len(reasons) == 0), sorted(set(reasons))


def _is_virtual_or_overrides_base(
    owner_scope: tuple[str, ...],
    method_name: str,
    is_directly_virtual: bool,
    index: UP.HeaderIndex,
) -> bool:
    """True if the method is declared ``virtual`` or overrides a ``virtual`` method in any base class."""
    if is_directly_virtual:
        return True
    if not owner_scope:
        return False
    owner_qual = "::".join(owner_scope)
    visited: set[str] = {owner_qual}
    queue: collections.deque[str] = collections.deque([owner_qual])
    while queue:
        cur = queue.popleft()
        ci = index.classes.get(cur)
        if ci is None:
            continue
        for _acc, bname in ci.bases:
            if bname in visited:
                continue
            visited.add(bname)
            queue.append(bname)
            bscope = tuple(bname.split("::"))
            for bm in index.members.get((bscope, method_name), ()):
                if bm.is_virtual:
                    return True
    return False


def _check_types_visibility(
    canon_types: set[str],
    *,
    file_rel: str,
    file_raw: str,
    file_closure: frozenset[str],
    file_types: set[str],
    file_globals: Mapping[str, str],
    index: UP.HeaderIndex,
    c_headers: set[str],
    header_qual_classes: Mapping[str, set[str]] | None = None,
) -> tuple[bool, list[str], list[str]]:
    """Verify every user type in *canon_types* is visible in *file_rel* or safely includable.

    Qualified types (e.g. ``cf::CBattleManager``) must be declared in their exact namespace —
    a bare global forward declaration ``class CBattleManager;`` does NOT satisfy ``cf::CBattleManager``.
    Returns ``(ok, includes_to_add, reasons)``.
    """
    includes_to_add: list[str] = []
    reasons: list[str] = []

    visible_types: set[str] = set(file_types)
    if header_qual_classes is None:
        hqc: dict[str, set[str]] = collections.defaultdict(set)
        for qname, ci_h in index.classes.items():
            hqc[ci_h.header_path].add(qname)
        header_qual_classes = hqc
    for h in file_closure:
        visible_types.update(index.header_defined_types.get(h, ()))
        visible_types.update(index.header_typedefs.get(h, {}).keys())
        visible_types.update(header_qual_classes.get(h, ()))
    # Scan forward declarations in file_raw, tracking enclosing `namespace` scope cleanly!
    clean_file = UEC.strip_comments_keep_strings(file_raw)
    ns_stack: list[tuple[str, int]] = []
    depth = 0
    for ln in clean_file.splitlines():
        m_ns = re.search(r"\bnamespace\s+([A-Za-z_]\w*)\s*\{", ln)
        if m_ns:
            depth += ln.count("{")
            ns_stack.append((m_ns.group(1), depth))
            depth -= ln.count("}")
            while ns_stack and depth < ns_stack[-1][1]:
                ns_stack.pop()
            continue
        cur_ns = "::".join(x[0] for x in ns_stack)
        for m_fwd in re.finditer(r"\b(?:class|struct|enum|union)\s+([A-Za-z_]\w*)\b", ln):
            nm = m_fwd.group(1)
            visible_types.add(f"{cur_ns}::{nm}" if cur_ns else nm)
        for m_td in re.finditer(r"\btypedef\b[^;{}]*\b([A-Za-z_]\w*)\s*;", ln):
            nm = m_td.group(1)
            visible_types.add(f"{cur_ns}::{nm}" if cur_ns else nm)
        depth += ln.count("{") - ln.count("}")
        while ns_stack and depth < ns_stack[-1][1]:
            ns_stack.pop()

    for ty in sorted(canon_types):
        if ty in visible_types:
            continue
        # Only allow unqualified match when `ty` itself has no `::` qualifier
        if "::" not in ty and ty in visible_types:
            continue
        # Look up defining header in HeaderIndex
        ci = index.classes.get(ty)
        if ci is None and "::" not in ty:
            matches = index.short_to_qual_types.get(ty)
            if matches and len(matches) == 1:
                ci = index.classes.get(next(iter(matches)))
        if ci is None:
            reasons.append(f"type_not_visible:{ty}")
            continue
        hdr = ci.header_path
        if hdr == file_rel or hdr in file_closure:
            continue
        if hdr in c_headers and Path(file_rel).suffix.lower() == ".c":
            continue
        if not UP.is_header_includable_from(hdr, file_rel):
            reasons.append(f"type_header_not_includable:{ty}")
            continue
        hub_issues = UP._check_hub_conflicts(file_rel, file_closure, hdr, file_types, file_globals, index)
        if hub_issues:
            reasons.append(f"type_header_hub_conflict:{ty}")
            continue
        sp, _is_pub = index.header_include_spelling.get(hdr, (None, False))
        if sp:
            includes_to_add.append(sp)
        else:
            reasons.append(f"type_not_visible:{ty}")

    return (len(reasons) == 0), sorted(set(includes_to_add)), sorted(set(reasons))


# ---------------------------------------------------------------------------
# Formatting rewritten declarations cleanly
# ---------------------------------------------------------------------------

def _render_params_with_names(
    canon_params_canon: tuple[str, ...],
    canon_params_raw: str,
    existing_params_raw: str,
    *,
    prepend_this: str | None = None,
    def_scope: tuple[str, ...],
    target_scope: tuple[str, ...],
    index: UP.HeaderIndex,
) -> str:
    """Format canonical parameters, preserving readable parameter names where counts match."""
    existing_names = _extract_param_names(existing_params_raw)
    canon_raw_parts = UEC._split_top_level_args(canon_params_raw) if canon_params_raw.strip() not in ("", "void") else []

    out_parts: list[str] = []
    if prepend_this is not None:
        this_nm = existing_names[0] if existing_names else "self"
        out_parts.append(f"{prepend_this} {this_nm}" if this_nm else prepend_this)
        name_offset = 1
    else:
        name_offset = 0

    for idx, cty in enumerate(canon_params_canon):
        if cty == "...":
            out_parts.append("...")
            continue
        # Prefer qualified raw spelling from canonical source if lengths match, else canonical C++ type
        if len(canon_raw_parts) == len(canon_params_canon):
            raw_p = canon_raw_parts[idx].strip()
            # Keep default value? Better omit default value on local decls; keep clean type + name
            if "=" in raw_p:
                raw_p = raw_p.split("=", 1)[0].strip()
            q_p = _qualify_raw_type(raw_p, def_scope=def_scope, target_scope=target_scope, index=index)
            out_parts.append(q_p)
        else:
            rendered = _canon_type_to_cpp(cty)
            # Attach existing param name if available and not a function/array pointer
            ex_i = idx + name_offset
            pname = existing_names[ex_i] if ex_i < len(existing_names) else None
            if pname and "(*)" not in rendered and "(&)" not in rendered:
                out_parts.append(f"{rendered} {pname}")
            else:
                out_parts.append(rendered)

    return ", ".join(out_parts)


def _format_updated_decl(
    decl: DeclEntry,
    canon: CanonicalSig,
    *,
    owner_scope: tuple[str, ...],
    def_scope: tuple[str, ...],
    index: UP.HeaderIndex,
    original_lines: list[str],
) -> str:
    """Build the replacement declaration string for *decl*, preserving indentation & trailing comments."""
    first_line = original_lines[decl.start_line - 1]
    indent = first_line[: len(first_line) - len(first_line.lstrip())]
    last_line = original_lines[decl.end_line - 1]
    # Preserve trailing `// ...` comment on last line if present
    trail_comment = ""
    semi_pos = last_line.find(";")
    if semi_pos != -1:
        after_semi = last_line[semi_pos + 1 :]
        if "//" in after_semi:
            trail_comment = after_semi

    target_scope = decl.scope if decl.decl_kind in ("header_member", "header_namespace") else ()
    ret_str = _qualify_raw_type(
        canon.return_raw,
        def_scope=def_scope,
        target_scope=target_scope,
        index=index,
    ) if canon.return_raw else (canon.return_canon or "void")

    # Determine whether to prepend `this` (premangled extern "C" decl of non-static class member)
    prepend_this: str | None = None
    if decl.is_premangled and owner_scope and canon.is_static is False:
        cls_qual = "::".join(owner_scope)
        prepend_this = f"const {cls_qual}*" if canon.is_const else f"{cls_qual}*"

    params_str = _render_params_with_names(
        canon.params_canon or (),
        canon.params_raw,
        decl.params_raw,
        prepend_this=prepend_this,
        def_scope=def_scope,
        target_scope=target_scope,
        index=index,
    )

    spec_parts: list[str] = []
    if decl.style == "inline":
        spec_parts.append('extern "C"')
    elif decl.style == "plain_extern":
        spec_parts.append("extern")
    if decl.decl_kind == "header_member":
        if canon.is_static:
            spec_parts.append("static")
        if decl.is_virtual:
            spec_parts.append("virtual")
    elif decl.is_static:
        spec_parts.append("static")

    cv_tail = ""
    if decl.decl_kind == "header_member" and not canon.is_static:
        if canon.is_const:
            cv_tail += " const"
        if canon.is_volatile:
            cv_tail += " volatile"

    # Preserve pure virtual `= 0`
    pure_tail = " = 0" if re.search(r"=\s*0\s*;", decl.raw_snippet) else ""
    spec_prefix = (" ".join(spec_parts) + " ") if spec_parts else ""
    return f"{indent}{spec_prefix}{ret_str} {decl.symbol}({params_str}){cv_tail}{pure_tail};{trail_comment}"


def _find_class_insert_line(raw_lines: list[str], class_short_name: str) -> tuple[int, str] | None:
    """Find a safe line inside ``class/struct <class_short_name>`` (under ``public:``) to insert a member decl.

    Returns ``(insert_line_1based, indent)`` or ``None``.
    """
    clean = UEC.strip_comments_keep_strings("\n".join(raw_lines))
    m_cls = re.search(
        rf"\b(class|struct)\s+(?:__declspec\s*\([^)]*\)\s+)?{re.escape(class_short_name)}\b(?:\s*:[^{{;]+)?\s*\{{",
        clean,
    )
    if not m_cls:
        return None
    kind = m_cls.group(1)
    open_pos = m_cls.end() - 1
    # Walk to matching `}`
    depth = 0
    close_pos = -1
    for i in range(open_pos, len(clean)):
        if clean[i] == "{":
            depth += 1
        elif clean[i] == "}":
            depth -= 1
            if depth == 0:
                close_pos = i
                break
    if close_pos == -1:
        return None

    open_ln = clean.count("\n", 0, open_pos) + 1
    close_ln = clean.count("\n", 0, close_pos) + 1
    if close_ln <= open_ln:
        return None

    # Track access sections at depth 1 inside the class
    cur_access = "public" if kind == "struct" else "private"
    last_public_decl_ln: int | None = None
    public_indent = "    "
    first_public_label_ln: int | None = None

    rel_depth = 0
    for ln_idx in range(open_ln - 1, close_ln - 1):
        cl = UEC.strip_comments_keep_strings(raw_lines[ln_idx])
        if ln_idx == open_ln - 1:
            after_brace = cl[cl.find("{") + 1 :]
            rel_depth = 1 + after_brace.count("{") - after_brace.count("}")
            continue
        if rel_depth == 1:
            am = re.match(r"^(\s*)(public|protected|private)\s*:", cl)
            if am:
                cur_access = am.group(2)
                if cur_access == "public":
                    first_public_label_ln = ln_idx + 1
                    public_indent = am.group(1) + "    "
            elif cur_access == "public" and cl.strip() and not cl.lstrip().startswith("#"):
                last_public_decl_ln = ln_idx + 1
                public_indent = raw_lines[ln_idx][: len(raw_lines[ln_idx]) - len(raw_lines[ln_idx].lstrip())]
        rel_depth += cl.count("{") - cl.count("}")

    if last_public_decl_ln is not None:
        return last_public_decl_ln + 1, public_indent
    if first_public_label_ln is not None:
        return first_public_label_ln + 1, public_indent
    if kind == "struct":
        base_ind = raw_lines[open_ln - 1][: len(raw_lines[open_ln - 1]) - len(raw_lines[open_ln - 1].lstrip())]
        return close_ln, base_ind + "    "
    return None


# ---------------------------------------------------------------------------
# Main Census + Planner (read-only)
# ---------------------------------------------------------------------------

def build_plan(
    root: Path,
    *,
    project: Project | None = None,
    region: str = "us",
    units_filter: set[str] | None = None,
    limit: int | None = None,
    use_asm: bool = True,
) -> dict[str, Any]:
    """Run the full declaration-signature census and build the dry-run edit plan."""
    index = UP.build_header_index(root)
    header_qual_classes: dict[str, set[str]] = collections.defaultdict(set)
    for qname, ci_h in index.classes.items():
        header_qual_classes[ci_h.header_path].add(qname)
    all_headers = set(index.header_include_spelling.keys())
    us_syms = FU.load_symbols_map(root / "config" / region / "symbols.txt")
    matching_syms = load_matching_symbols(root, region)
    _c_tokens, c_headers = UEC.collect_c_asm_refs_and_headers(root)

    # Map source_path -> objdiff unit name
    src_to_unit: dict[str, str] = {}
    if project is not None:
        try:
            for u in project.load_objdiff_units():
                if u.source_path is not None:
                    try:
                        rel = str(u.source_path.relative_to(root)).replace("\\", "/")
                    except ValueError:
                        rel = str(u.source_path).replace("\\", "/")
                    src_to_unit[rel] = u.name
        except Exception:
            pass

    # 1. Read and cache files across scan roots, collect definitions and declarations
    file_raw: dict[str, str] = {}
    file_lines: dict[str, list[str]] = {}
    file_closures: dict[str, frozenset[str]] = {}
    file_types_globals: dict[str, tuple[set[str], dict[str, str]]] = {}
    file_var_envs: dict[str, dict[str, str]] = {}

    all_defs: list[DefEntry] = []
    all_decls: list[DeclEntry] = []

    # 1a. Header members from HeaderIndex
    for (_scope, _name), mlist in index.members.items():
        for m in mlist:
            rel = m.header_path
            if rel not in file_raw:
                fp = root / rel
                if fp.is_file():
                    raw = fp.read_text(encoding="utf-8", errors="replace")
                    file_raw[rel] = raw
                    file_lines[rel] = raw.split("\n")
                else:
                    file_raw[rel] = ""
                    file_lines[rel] = []
            all_decls.append(_header_member_to_decl_entry(m, file_lines[rel]))

    # 1b. Scan definitions in source roots
    scanned_paths: set[str] = set()
    for def_root in SCAN_DEF_ROOTS:
        base = root / def_root
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name:
                continue
            suf = p.suffix.lower()
            if suf not in UEC.SOURCE_CPP_SUFFIXES:
                continue
            rel = str(p.relative_to(root)).replace("\\", "/")
            scanned_paths.add(rel)
            raw = file_raw.get(rel)
            if raw is None:
                try:
                    raw = p.read_text(encoding="utf-8", errors="replace")
                except OSError:
                    continue
                file_raw[rel] = raw
                file_lines[rel] = raw.split("\n")
            unit = src_to_unit.get(rel, rel)
            all_defs.extend(
                scan_file_definitions(
                    raw,
                    unit=unit,
                    rel_path=rel,
                    index=index,
                    matching_syms=matching_syms,
                )
            )

    # 1c. Scan free / extern "C" / premangled / local declarations across source & header roots
    for decl_root in SCAN_DECL_ROOTS:
        base = root / decl_root
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name:
                continue
            suf = p.suffix.lower()
            if suf not in UEC.SOURCE_CPP_SUFFIXES and suf not in UEC.HEADER_SUFFIXES:
                continue
            rel = str(p.relative_to(root)).replace("\\", "/")
            is_hdr = suf in UEC.HEADER_SUFFIXES
            is_pub = index.header_include_spelling.get(rel, ("", False))[1] if is_hdr else False
            raw = file_raw.get(rel)
            if raw is None:
                try:
                    raw = p.read_text(encoding="utf-8", errors="replace")
                except OSError:
                    continue
                file_raw[rel] = raw
                file_lines[rel] = raw.split("\n")
            all_decls.extend(
                scan_file_free_declarations(
                    raw,
                    rel_path=rel,
                    is_header=is_hdr,
                    is_public_header=is_pub,
                    index=index,
                )
            )

    # Build helper caches on demand
    def _get_closure(rel: str) -> frozenset[str]:
        cl = file_closures.get(rel)
        if cl is None:
            cl = UP._compute_file_include_closure(rel, file_raw.get(rel, ""), index, all_headers)
            file_closures[rel] = cl
        return cl

    def _get_types_globals(rel: str) -> tuple[set[str], dict[str, str]]:
        tg = file_types_globals.get(rel)
        if tg is None:
            tg = UP._extract_file_local_types_and_globals(file_raw.get(rel, ""))
            file_types_globals[rel] = tg
        return tg

    def _get_var_env(rel: str) -> dict[str, str]:
        env = file_var_envs.get(rel)
        if env is None:
            masked = UEC.mask_comments_and_strings(file_raw.get(rel, ""))
            env = UP._extract_var_decls_from_text(masked, index)
            file_var_envs[rel] = env
        return env

    # Reverse include graph (header -> files directly or transitively including it)
    reverse_includers: dict[str, set[str]] = collections.defaultdict(set)
    for rel in file_raw:
        if Path(rel).suffix.lower() in UEC.SOURCE_CPP_SUFFIXES:
            for h in _get_closure(rel):
                reverse_includers[h].add(rel)

    # Track all premangled symbol users across all files (for dead `decl_only_file` detection)
    premangled_user_files: dict[str, set[str]] = collections.defaultdict(set)
    premangled_decl_spans_by_file: dict[str, dict[str, list[tuple[int, int]]]] = collections.defaultdict(
        lambda: collections.defaultdict(list)
    )
    for d in all_decls:
        if d.is_premangled:
            premangled_decl_spans_by_file[d.path][d.symbol].append((d.start_line, d.end_line))

    for rel, raw in file_raw.items():
        if "__" not in raw:
            continue
        masked = UEC.mask_comments_and_strings(raw)
        dspans = premangled_decl_spans_by_file.get(rel, {})
        for m in _PREMANGLED_RE.finditer(masked):
            sym = m.group(0)
            ln = UP._line_of_offset(masked, m.start())
            if any(a <= ln <= b for a, b in dspans.get(sym, ())):
                continue
            ls = masked.rfind("\n", 0, m.start()) + 1
            if masked[ls : m.start()].lstrip().startswith("#"):
                continue
            premangled_user_files[sym].add(rel)

    # 2. Index definitions and declarations into Function Families
    # 2a. Premangled / C++ member families (keyed by mangled symbol for unambiguous overload handling)
    member_defs_by_scope_name: dict[tuple[tuple[str, ...], str], list[DefEntry]] = collections.defaultdict(list)
    premangled_defs_by_sym: dict[str, list[DefEntry]] = collections.defaultdict(list)
    free_defs_by_name: dict[str, list[DefEntry]] = collections.defaultdict(list)
    static_defs_by_file_name: dict[tuple[str, str], list[DefEntry]] = collections.defaultdict(list)

    for df in all_defs:
        if df.is_member_def:
            member_defs_by_scope_name[(df.scope, df.symbol)].append(df)
        elif _PREMANGLED_RE.fullmatch(df.symbol) and not is_special_non_function(df.symbol):
            premangled_defs_by_sym[df.symbol].append(df)
        elif df.is_static and not df.is_extern_c:
            static_defs_by_file_name[(df.path, df.symbol)].append(df)
        else:
            free_defs_by_name[df.symbol].append(df)

    header_members_by_scope_name: dict[tuple[tuple[str, ...], str], list[DeclEntry]] = collections.defaultdict(list)
    premangled_decls_by_sym: dict[str, list[DeclEntry]] = collections.defaultdict(list)
    free_decls_by_name: dict[str, list[DeclEntry]] = collections.defaultdict(list)
    static_decls_by_file_name: dict[tuple[str, str], list[DeclEntry]] = collections.defaultdict(list)

    for dc in all_decls:
        if dc.decl_kind in ("header_member", "header_namespace"):
            header_members_by_scope_name[(dc.scope, dc.symbol)].append(dc)
        elif dc.is_premangled:
            premangled_decls_by_sym[dc.symbol].append(dc)
        elif dc.is_static and not dc.is_extern_c:
            static_decls_by_file_name[(dc.path, dc.symbol)].append(dc)
        else:
            free_decls_by_name[dc.symbol].append(dc)

    # Also build demangled map for free symbols in symbols.txt (e.g. `foo__Fi` -> `foo`)
    free_mangled_by_name: dict[str, list[DemangledSymbol]] = collections.defaultdict(list)
    for sym in us_syms:
        if "__F" in sym and not is_special_non_function(sym):
            dm = demangle(sym)
            if dm is not None and dm.kind == "free":
                free_mangled_by_name[dm.name].append(dm)

    # Collect all premangled symbols of interest (decls, defs, or header members paired with symbols.txt)
    all_premangled_syms: set[str] = set(premangled_decls_by_sym.keys()) | set(premangled_defs_by_sym.keys())
    # Also include premangled symbols used in source that had no local decl (e.g. `no_header_decl` via included header)
    all_premangled_syms.update(premangled_user_files.keys())

    # Assemble raw family specs before ASM return-type pass so we only scan ASM for symbols lacking defs
    @dataclass
    class _RawFamily:
        key: str
        name: str
        scope: tuple[str, ...]
        mangled_symbol: str | None
        dem: DemangledSymbol | None
        is_premangled_family: bool
        is_class_member_family: bool
        defs: list[DefEntry]
        decls: list[DeclEntry]
        asm_lookup_sym: str | None

    families: list[_RawFamily] = []
    seen_member_keys: set[tuple[tuple[str, ...], str]] = set()

    # Family group A: Premangled symbols (connects premangled decls + header members + C++ defs)
    for sym in sorted(all_premangled_syms):
        if is_special_non_function(sym):
            continue
        dem = demangle(sym)
        if dem is None or dem.kind in ("ctor", "dtor"):
            continue
        p_decls = list(premangled_decls_by_sym.get(sym, ()))
        p_defs = list(premangled_defs_by_sym.get(sym, ()))

        # Find matching header members for `(dem.scope, dem.name)`
        h_cands = list(header_members_by_scope_name.get((dem.scope, dem.name), ()))
        matched_h: list[DeclEntry] = []
        if len(h_cands) == 1:
            matched_h = h_cands
        elif len(h_cands) > 1:
            # Exact param+const match first
            exact_h = [
                h for h in h_cands
                if h.params_canon == dem.param_canonical_sig
                and (h.owner_kind == "namespace" or h.is_const == dem.is_const)
            ]
            if exact_h:
                matched_h = exact_h
            else:
                # Match same arity or stub `()`
                same_arity = [
                    h for h in h_cands
                    if h.params_canon is not None and len(h.params_canon) == len(dem.param_canonical_sig)
                ]
                matched_h = same_arity if len(same_arity) == 1 else []

        # Find matching C++ member definition
        c_defs_all = member_defs_by_scope_name.get((dem.scope, dem.name), [])
        matched_c_defs: list[DefEntry] = []
        if len(c_defs_all) == 1:
            matched_c_defs = list(c_defs_all)
        elif len(c_defs_all) > 1:
            exact_d = [d for d in c_defs_all if d.params_canon == dem.param_canonical_sig and d.is_const == dem.is_const]
            matched_c_defs = exact_d

        combined_defs = p_defs + matched_c_defs
        combined_decls = matched_h + p_decls
        if not combined_decls and not combined_defs:
            continue

        is_cls_mem = bool(dem.scope) and ("::".join(dem.scope) in index.classes or any(d.owner_kind in ("class", "struct") for d in matched_h))
        seen_member_keys.add((dem.scope, dem.name))
        families.append(
            _RawFamily(
                key=sym,
                name=dem.name,
                scope=dem.scope,
                mangled_symbol=sym,
                dem=dem,
                is_premangled_family=True,
                is_class_member_family=is_cls_mem,
                defs=combined_defs,
                decls=combined_decls,
                asm_lookup_sym=sym if not combined_defs else None,
            )
        )

    # Family group B: C++ member definitions vs header member declarations (non-premangled drift!)
    for (scope, name), mdefs in sorted(member_defs_by_scope_name.items()):
        if (scope, name) in seen_member_keys:
            continue
        h_cands = list(header_members_by_scope_name.get((scope, name), ()))
        if len(mdefs) == 1 and len(h_cands) >= 1:
            # Skip genuine overloads in same header unless single header decl
            distinct_h = {(h.params_canon, h.is_const) for h in h_cands}
            if len(distinct_h) > 1:
                continue
            families.append(
                _RawFamily(
                    key="::".join(scope + (name,)),
                    name=name,
                    scope=scope,
                    mangled_symbol=None,
                    dem=None,
                    is_premangled_family=False,
                    is_class_member_family="::".join(scope) in index.classes,
                    defs=list(mdefs),
                    decls=h_cands,
                    asm_lookup_sym=None,
                )
            )

    # Family group C: Free / extern "C" functions
    all_free_names = sorted(set(free_defs_by_name.keys()) | set(free_decls_by_name.keys()))
    for name in all_free_names:
        f_defs = list(free_defs_by_name.get(name, ()))
        f_decls = list(free_decls_by_name.get(name, ()))
        if not f_decls and not f_defs:
            continue
        # Skip overloads of plain C++ functions if all decls are non-extern "C" in same header
        if not f_defs and not any(d.is_extern_c for d in f_decls):
            if len({d.path for d in f_decls}) <= 1:
                continue
        # Check if there is a unique free mangled symbol in symbols.txt
        free_dems = free_mangled_by_name.get(name, [])
        dem = free_dems[0] if len(free_dems) == 1 else None
        asm_sym = None
        if not f_defs:
            if name in us_syms:
                asm_sym = name
            elif dem is not None:
                asm_sym = dem.mangled
        families.append(
            _RawFamily(
                key=name,
                name=name,
                scope=(),
                mangled_symbol=name if name in us_syms else (dem.mangled if dem else None),
                dem=dem,
                is_premangled_family=False,
                is_class_member_family=False,
                defs=f_defs,
                decls=f_decls,
                asm_lookup_sym=asm_sym,
            )
        )

    # Family group D: Same-file static defs vs same-file static decls
    for (fpath, name), sdefs in sorted(static_defs_by_file_name.items()):
        sdecls = list(static_decls_by_file_name.get((fpath, name), ()))
        if not sdecls:
            continue
        families.append(
            _RawFamily(
                key=f"{fpath}::{name}",
                name=name,
                scope=(),
                mangled_symbol=None,
                dem=None,
                is_premangled_family=False,
                is_class_member_family=False,
                defs=list(sdefs),
                decls=sdecls,
                asm_lookup_sym=None,
            )
        )

    # 3. Collect retail ASM return-type evidence for families lacking C++ definitions
    asm_needed = {
        fam.asm_lookup_sym
        for fam in families
        if fam.asm_lookup_sym is not None
        and len({d.return_canon for d in fam.decls if d.return_canon is not None}) > 1
    }
    asm_evidence = collect_asm_return_evidence(root, region, asm_needed) if (use_asm and asm_needed) else {}

    # 4. Evaluate disagreements and propose edits for each family
    plan_entries: list[FunctionPlan] = []
    # Deduplicate edits per (file_path, start_line, end_line)
    seen_edit_spans: set[tuple[str, int, int, str]] = set()

    # Track per-file decl & def ranges for call-site lookups
    decl_ranges_by_file_sym: dict[tuple[str, str], list[tuple[int, int]]] = collections.defaultdict(list)
    def_ranges_by_file_sym: dict[tuple[str, str], list[tuple[int, int]]] = collections.defaultdict(list)
    for dc in all_decls:
        decl_ranges_by_file_sym[(dc.path, dc.symbol)].append((dc.start_line, dc.end_line))
    for df in all_defs:
        def_ranges_by_file_sym[(df.path, df.symbol)].append((df.start_line, df.end_line))

    call_site_cache: dict[tuple[str, str], list[CallSiteInfo]] = {}
    file_precomp_cache: dict[str, tuple[str, list[str], list[Any]]] = {}

    def _get_precomp(fpath: str) -> tuple[str, list[str], list[Any]]:
        pc = file_precomp_cache.get(fpath)
        if pc is None:
            raw = file_raw.get(fpath, "")
            masked = UEC.mask_comments_and_strings(raw)
            clean = UEC.strip_comments_keep_strings(raw)
            pc = (masked, raw.splitlines(), UP._find_enclosing_functions(clean))
            file_precomp_cache[fpath] = pc
        return pc

    def _get_call_sites(fpath: str, sym: str) -> list[CallSiteInfo]:
        ck = (fpath, sym)
        res = call_site_cache.get(ck)
        if res is None:
            raw = file_raw.get(fpath, "")
            if sym not in raw:
                res = []
            else:
                res = find_call_sites_in_file(
                    raw,
                    fpath,
                    sym,
                    decl_ranges_by_file_sym.get(ck, ()),
                    def_ranges_by_file_sym.get(ck, ()),
                    index,
                    _get_var_env(fpath),
                    precomputed=_get_precomp(fpath),
                )
            call_site_cache[ck] = res
        return res

    def _call_sites_affected_by_file(fpath: str, sym: str, is_header: bool) -> list[CallSiteInfo]:
        sites = list(_get_call_sites(fpath, sym))
        if is_header:
            for inc_file in sorted(reverse_includers.get(fpath, ())):
                sites.extend(_get_call_sites(inc_file, sym))
        return sites

    for fam in families:
        asm_ev = asm_evidence.get(fam.asm_lookup_sym) if fam.asm_lookup_sym else None
        canon, primary_def = _pick_canonical_signature(
            defs=fam.defs,
            decls=fam.decls,
            dem=fam.dem,
            asm_ev=asm_ev,
            is_class_member_family=fam.is_class_member_family,
            index=index,
        )

        # Classify every declaration against canonical
        fam_disagreements: set[str] = set()
        decl_disagreements: list[tuple[DeclEntry, list[str]]] = []
        for dc in fam.decls:
            dkinds = classify_decl_vs_canonical(
                dc,
                canon,
                is_class_member_family=fam.is_class_member_family,
                owner_scope=fam.scope,
            )
            decl_disagreements.append((dc, dkinds))
            fam_disagreements.update(dkinds)

        # Detect `missing_header_decl`:
        # (a) Premangled member/namespace family with no header member declaration
        header_decls = [
            dc for dc in fam.decls
            if dc.decl_kind in ("header_member", "header_namespace", "header_free", "header_extern_c")
        ]
        # For free extern "C" functions: cross-TU local decls with no header declaration at all
        local_decls = [dc for dc in fam.decls if not dc.is_header]
        local_other_tu_decls = [
            dc for dc in local_decls
            if primary_def is None or dc.path != primary_def.path
        ]
        has_missing_header = False
        if fam.is_premangled_family and not header_decls:
            has_missing_header = True
            fam_disagreements.add("missing_header_decl")
        elif (
            not fam.is_premangled_family
            and not header_decls
            and local_other_tu_decls
            and primary_def is not None
            and not primary_def.is_static
        ):
            has_missing_header = True
            fam_disagreements.add("missing_header_decl")

        # Also check dead redundant premangled decls (`decl_only_file` with 0 users anywhere!)
        has_dead_premangled = (
            fam.is_premangled_family
            and bool(header_decls)
            and fam.mangled_symbol is not None
            and not premangled_user_files.get(fam.mangled_symbol)
            and any(dc.is_premangled for dc in fam.decls)
        )

        # Also check redundant local re-decls of free functions already covered by a header!
        has_redundant_local_free = (
            not fam.is_premangled_family
            and bool(header_decls)
            and bool(local_decls)
            and bool(fam_disagreements)
        )

        if not fam_disagreements and not has_dead_premangled:
            continue

        # Unit filter (if requested on dry-run)
        if units_filter is not None:
            touched_units = {
                src_to_unit.get(dc.path, dc.path) for dc in fam.decls
            }
            if primary_def is not None:
                touched_units.add(primary_def.unit)
                touched_units.add(primary_def.path)
            if not (touched_units & units_filter):
                continue

        def_scope = primary_def.scope if primary_def is not None else fam.scope
        edits: list[ProposedEdit] = []
        fam_review_reasons: set[str] = set()
        unblocks: set[str] = set()

        # Identify best canonical header (if one exists)
        canonical_header: DeclEntry | None = None
        if header_decls:
            ranked_hdrs = sorted(
                header_decls,
                key=lambda h: (
                    0 if h.is_public_header else 1,
                    0 if _is_editable_path(h.path) else 1,
                    h.path,
                    h.start_line,
                ),
            )
            canonical_header = ranked_hdrs[0]

        # Canonical user types needed when emitting canonical signature
        canon_user_types: set[str] = set()
        canon_user_types.update(_extract_user_types_from_canon(canon.return_canon))
        for pt in (canon.params_canon or ()):
            canon_user_types.update(_extract_user_types_from_canon(pt))

        mangled_placeholder = bool(canon.evidence.get("mangled_is_placeholder"))
        if (
            fam.dem is not None
            and canon.params_canon is not None
            and canon.params_canon != fam.dem.param_canonical_sig
        ):
            mangled_placeholder = True
            canon.evidence["mangled_is_placeholder"] = True

        # Detect mixed extern "C" vs plain C++ linkage on non-premangled families (causes MWCC 10505!)
        mixed_linkage = False
        if not fam.is_premangled_family:
            linkages = {dc.is_extern_c for dc in fam.decls}
            if len(linkages) > 1:
                mixed_linkage = True

        # --- Edit Type 1: Fix disagreeing header declarations (`fix_header_decl`) ---
        for dc, dkinds in decl_disagreements:
            if not dkinds or dc.decl_kind not in ("header_member", "header_namespace", "header_free", "header_extern_c"):
                continue
            reasons: list[str] = []
            if mixed_linkage:
                reasons.append("mixed_extern_c_and_cpp_linkage")
            if not _is_editable_path(dc.path):
                reasons.append("third_party_or_middleware")
            if dc.path in c_headers:
                reasons.append("c_included_header")
            if dc.multi_stmt_line:
                reasons.append("multi_stmt_decl_line")
            if dc.has_pp_in_block:
                reasons.append("preprocessor_in_block")
            if dc.is_inline:
                reasons.append("inline_definition_in_header")
            if dc.decl_kind == "header_member" and _is_virtual_or_overrides_base(
                fam.scope, dc.symbol, dc.is_virtual, index
            ):
                reasons.append("virtual_override_risk")
            if (
                dc.decl_kind in ("header_member", "header_namespace")
                and canon.param_source == "mangled_name"
                and canon.params_canon == ()
                and dc.params_canon is not None
                and len(dc.params_canon) > 0
                and primary_def is None
            ):
                reasons.append("placeholder_fv_vs_typed_header")
            if (
                dc.decl_kind in ("header_member", "header_namespace")
                and canon.return_canon == "void"
                and dc.return_canon not in (None, "void")
                and primary_def is not None
                and primary_def.is_extern_c
            ):
                reasons.append("extern_c_void_thunk_vs_header")
            if "static_vs_member" in dkinds:
                reasons.append("static_vs_member_abi_change")
            if mangled_placeholder and dc.decl_kind in ("header_member", "header_namespace"):
                reasons.append("placeholder_mangling_vs_def")
            if len(fam.defs) > 1:
                reasons.append("multiple_definitions")

            # Check type visibility in header
            f_types, f_globs = _get_types_globals(dc.path)
            vis_ok, inc_add, vis_reasons = _check_types_visibility(
                canon_user_types,
                file_rel=dc.path,
                file_raw=file_raw.get(dc.path, ""),
                file_closure=_get_closure(dc.path),
                file_types=f_types,
                file_globals=f_globs,
                index=index,
                c_headers=c_headers,
                header_qual_classes=header_qual_classes,
            )
            if not vis_ok:
                reasons.extend(vis_reasons)

            # Check call-site compatibility across includers of this header
            if not reasons:
                call_sites = _call_sites_affected_by_file(dc.path, dc.symbol, is_header=True)
                ret_ok, ret_r = _is_return_change_compatible(dc.return_canon, canon.return_canon, call_sites, index)
                if not ret_ok:
                    reasons.extend(ret_r)
                prm_ok, prm_r = _is_params_change_compatible(
                    dc.params_canon, canon.params_canon, call_sites, index, is_variadic=canon.is_variadic
                )
                if not prm_ok:
                    reasons.extend(prm_r)

            new_decl_str = _format_updated_decl(
                dc,
                canon,
                owner_scope=fam.scope,
                def_scope=def_scope,
                index=index,
                original_lines=file_lines[dc.path],
            )
            before_str = "\n".join(file_lines[dc.path][dc.start_line - 1 : dc.end_line])
            if dc.symbol not in before_str and not dc.symbol.startswith("operator"):
                reasons.append("decl_line_localization_mismatch")
            span_key = (dc.path, dc.start_line, dc.end_line, "fix_header_decl")
            if span_key not in seen_edit_spans and new_decl_str != before_str:
                seen_edit_spans.add(span_key)
                safety = "safe" if not reasons else "needs_review"
                edits.append(
                    ProposedEdit(
                        action="fix_header_decl",
                        file_path=dc.path,
                        unit=src_to_unit.get(dc.path),
                        start_line=dc.start_line,
                        end_line=dc.end_line,
                        before=before_str,
                        after=new_decl_str,
                        includes_to_add=inc_add if safety == "safe" else [],
                        safety=safety,
                        review_reasons=sorted(set(reasons)),
                        disagreement_kinds=dkinds,
                        symbol=dc.symbol,
                    )
                )
                if fam.is_premangled_family:
                    if "return_type" in dkinds:
                        unblocks.add("unpremangle:return_type_mismatch")
                    if any(k in dkinds for k in ("param_count", "param_types", "const_ref_ptr")):
                        unblocks.add("unpremangle:signature_mismatch")
                else:
                    if any(k in dkinds for k in ("param_count", "param_types", "const_ref_ptr")):
                        unblocks.add("unextern_c:decl_sig_mismatch")
                    if "param_count" in dkinds:
                        unblocks.add("census_fixes:sigs")

        # --- Edit Type 2: Add missing header declaration (`add_header_decl`) ---
        if has_missing_header:
            if fam.is_premangled_family and fam.scope:
                cls_qual = "::".join(fam.scope)
                ci = index.classes.get(cls_qual)
                if ci is not None and ci.header_path in file_lines:
                    reasons = []
                    if not _is_editable_path(ci.header_path):
                        reasons.append("third_party_or_middleware")
                    if ci.header_path in c_headers:
                        reasons.append("c_included_header")
                    if mangled_placeholder:
                        reasons.append("placeholder_mangling_vs_def")
                    if primary_def is None:
                        reasons.append("no_definition_for_missing_header_decl")
                    elif canon.is_static is None:
                        reasons.append("unknown_static_vs_member")

                    ins = _find_class_insert_line(file_lines[ci.header_path], fam.scope[-1])
                    if ins is None:
                        reasons.append("no_public_insert_point_in_class")
                        ins_ln, ind = 1, "    "
                    else:
                        ins_ln, ind = ins

                    f_types, f_globs = _get_types_globals(ci.header_path)
                    vis_ok, inc_add, vis_reasons = _check_types_visibility(
                        canon_user_types,
                        file_rel=ci.header_path,
                        file_raw=file_raw.get(ci.header_path, ""),
                        file_closure=_get_closure(ci.header_path),
                        file_types=f_types,
                        file_globals=f_globs,
                        index=index,
                        c_headers=c_headers,
                    )
                    if not vis_ok:
                        reasons.extend(vis_reasons)

                    ret_str = _qualify_raw_type(
                        canon.return_raw,
                        def_scope=def_scope,
                        target_scope=fam.scope,
                        index=index,
                    )
                    p_str = _render_params_with_names(
                        canon.params_canon or (),
                        canon.params_raw,
                        "",
                        def_scope=def_scope,
                        target_scope=fam.scope,
                        index=index,
                    )
                    st_kw = "static " if canon.is_static else ""
                    cv_kw = (" const" if (canon.is_const and not canon.is_static) else "") + (
                        " volatile" if (canon.is_volatile and not canon.is_static) else ""
                    )
                    new_line = f"{ind}{st_kw}{ret_str} {fam.name}({p_str}){cv_kw};"
                    safety = "safe" if not reasons else "needs_review"
                    edits.append(
                        ProposedEdit(
                            action="add_header_decl",
                            file_path=ci.header_path,
                            unit=None,
                            start_line=ins_ln,
                            end_line=ins_ln - 1,
                            before="",
                            after=new_line,
                            includes_to_add=inc_add if safety == "safe" else [],
                            safety=safety,
                            review_reasons=sorted(set(reasons)),
                            disagreement_kinds=["missing_header_decl"],
                            symbol=fam.name,
                        )
                    )
                    unblocks.add("unpremangle:no_header_decl")
                else:
                    fam_review_reasons.add("no_owning_class_header")
            else:
                # Free extern "C" function missing header decl: record as review (no invented header)
                fam_review_reasons.add("no_canonical_header_for_free_func")

        # --- Edit Type 3 & 4: Delete redundant local/dead decls OR adjust local/premangled decls ---
        for dc, dkinds in decl_disagreements:
            if dc.decl_kind in ("header_member", "header_namespace", "header_free", "header_extern_c"):
                continue

            # Case 3a: Dead premangled declaration (0 users anywhere in repo) covered by canonical header
            if dc.is_premangled and has_dead_premangled:
                reasons = []
                if not _is_editable_path(dc.path):
                    reasons.append("third_party_or_middleware")
                if dc.path in c_headers:
                    reasons.append("c_included_header")
                if dc.multi_stmt_line:
                    reasons.append("multi_stmt_decl_line")
                if dc.has_pp_in_block:
                    reasons.append("preprocessor_in_block")
                before_str = "\n".join(file_lines[dc.path][dc.start_line - 1 : dc.end_line])
                if dc.symbol not in before_str:
                    reasons.append("decl_line_localization_mismatch")
                span_key = (dc.path, dc.start_line, dc.end_line, "delete_redundant_decl")
                if span_key not in seen_edit_spans:
                    seen_edit_spans.add(span_key)
                    edits.append(
                        ProposedEdit(
                            action="delete_redundant_decl",
                            file_path=dc.path,
                            unit=src_to_unit.get(dc.path),
                            start_line=dc.start_line,
                            end_line=dc.end_line,
                            before=before_str,
                            after="",
                            safety="safe" if not reasons else "needs_review",
                            review_reasons=sorted(set(reasons)),
                            disagreement_kinds=dkinds or ["redundant_decl"],
                            symbol=dc.symbol,
                            details={"reason": "dead_premangled_decl_zero_users"},
                        )
                    )
                    unblocks.add("unpremangle:decl_only_file")
                continue

            # Only touch declarations that actually disagree (or redundant local re-decl of free func)
            if not dkinds and not has_redundant_local_free:
                continue

            # Case 3b: Local re-declaration of a free function already covered by a canonical header!
            if (
                not dc.is_premangled
                and not dc.is_header
                and canonical_header is not None
                and canonical_header.is_extern_c == dc.is_extern_c
                and not dc.multi_stmt_line
                and not dc.has_pp_in_block
            ):
                # Can this .cpp file rely on `canonical_header`?
                hdr_path = canonical_header.path
                closure = _get_closure(dc.path)
                already_inc = hdr_path in closure
                can_cover = False
                inc_to_add: list[str] = []
                if already_inc:
                    can_cover = True
                elif UP.is_header_includable_from(hdr_path, dc.path):
                    f_types, f_globs = _get_types_globals(dc.path)
                    hub_issues = UP._check_hub_conflicts(dc.path, closure, hdr_path, f_types, f_globs, index)
                    if not hub_issues:
                        sp, _ = index.header_include_spelling.get(hdr_path, (None, False))
                        if sp:
                            can_cover = True
                            inc_to_add = [sp]

                if can_cover:
                    # Also ensure canonical_header itself matches (or is being safely fixed!)
                    hdr_ok = (
                        classify_decl_vs_canonical(
                            canonical_header,
                            canon,
                            is_class_member_family=False,
                            owner_scope=(),
                        )
                        == []
                        or any(
                            e.action == "fix_header_decl" and e.file_path == hdr_path and e.safety == "safe"
                            for e in edits
                        )
                    )
                    if hdr_ok:
                        reasons = []
                        if not _is_editable_path(dc.path):
                            reasons.append("third_party_or_middleware")
                        call_sites = _get_call_sites(dc.path, dc.symbol)
                        ret_ok, ret_r = _is_return_change_compatible(
                            dc.return_canon, canon.return_canon, call_sites, index
                        )
                        if not ret_ok:
                            reasons.extend(ret_r)
                        prm_ok, prm_r = _is_params_change_compatible(
                            dc.params_canon, canon.params_canon, call_sites, index, is_variadic=canon.is_variadic
                        )
                        if not prm_ok:
                            reasons.extend(prm_r)
                        before_str = "\n".join(file_lines[dc.path][dc.start_line - 1 : dc.end_line])
                        if dc.symbol not in before_str:
                            reasons.append("decl_line_localization_mismatch")
                        span_key = (dc.path, dc.start_line, dc.end_line, "delete_redundant_decl")
                        if span_key not in seen_edit_spans:
                            seen_edit_spans.add(span_key)
                            safety = "safe" if not reasons else "needs_review"
                            edits.append(
                                ProposedEdit(
                                    action="delete_redundant_decl",
                                    file_path=dc.path,
                                    unit=src_to_unit.get(dc.path),
                                    start_line=dc.start_line,
                                    end_line=dc.end_line,
                                    before=before_str,
                                    after="",
                                    includes_to_add=inc_to_add if safety == "safe" else [],
                                    safety=safety,
                                    review_reasons=sorted(set(reasons)),
                                    disagreement_kinds=dkinds,
                                    symbol=dc.symbol,
                                    details={"covered_by_header": hdr_path},
                                )
                            )
                            unblocks.add("unextern_c:decl_sig_mismatch")
                            if "param_count" in dkinds:
                                unblocks.add("census_fixes:sigs")
                        continue

            # Case 4: Adjust local / companion / premangled decl in place (`adjust_local_decl`)
            if not dkinds:
                continue
            reasons = []
            if mixed_linkage:
                reasons.append("mixed_extern_c_and_cpp_linkage")
            if not _is_editable_path(dc.path):
                reasons.append("third_party_or_middleware")
            if dc.path in c_headers:
                reasons.append("c_included_header")
            if dc.multi_stmt_line:
                reasons.append("multi_stmt_decl_line")
            if dc.has_pp_in_block:
                reasons.append("preprocessor_in_block")
            if len(fam.defs) > 1 and not dc.is_premangled:
                reasons.append("multiple_definitions")
            if dc.is_premangled and mangled_placeholder:
                reasons.append("placeholder_mangling_vs_def")
            if dc.is_premangled and fam.is_class_member_family and canon.is_static is None:
                reasons.append("unknown_static_vs_member")

            # Effective target params for this declaration (includes `this` for non-static premangled)
            eff_target_params = canon.params_canon
            eff_needed_types = set(canon_user_types)
            if dc.is_premangled and fam.is_class_member_family and canon.is_static is False and canon.params_canon is not None:
                cls_qual = "::".join(fam.scope)
                this_ty = f"const {cls_qual}*" if canon.is_const else f"{cls_qual}*"
                eff_target_params = (this_ty,) + canon.params_canon
                eff_needed_types.add(cls_qual)

            f_types, f_globs = _get_types_globals(dc.path)
            vis_ok, inc_add, vis_reasons = _check_types_visibility(
                eff_needed_types,
                file_rel=dc.path,
                file_raw=file_raw.get(dc.path, ""),
                file_closure=_get_closure(dc.path),
                file_types=f_types,
                file_globals=f_globs,
                index=index,
                c_headers=c_headers,
                header_qual_classes=header_qual_classes,
            )
            if not vis_ok:
                reasons.extend(vis_reasons)

            # Check call sites in this file (and includers if this is a companion header)
            call_sites = _call_sites_affected_by_file(dc.path, dc.symbol, is_header=dc.is_header)
            ret_ok, ret_r = _is_return_change_compatible(dc.return_canon, canon.return_canon, call_sites, index)
            if not ret_ok:
                reasons.extend(ret_r)
            prm_ok, prm_r = _is_params_change_compatible(
                dc.params_canon, eff_target_params, call_sites, index, is_variadic=canon.is_variadic
            )
            if not prm_ok:
                reasons.extend(prm_r)

            new_decl_str = _format_updated_decl(
                dc,
                canon,
                owner_scope=fam.scope,
                def_scope=def_scope,
                index=index,
                original_lines=file_lines[dc.path],
            )
            before_str = "\n".join(file_lines[dc.path][dc.start_line - 1 : dc.end_line])
            if dc.symbol not in before_str:
                reasons.append("decl_line_localization_mismatch")
            span_key = (dc.path, dc.start_line, dc.end_line, "adjust_local_decl")
            if span_key not in seen_edit_spans and new_decl_str != before_str:
                seen_edit_spans.add(span_key)
                safety = "safe" if not reasons else "needs_review"
                edits.append(
                    ProposedEdit(
                        action="adjust_local_decl",
                        file_path=dc.path,
                        unit=src_to_unit.get(dc.path),
                        start_line=dc.start_line,
                        end_line=dc.end_line,
                        before=before_str,
                        after=new_decl_str,
                        includes_to_add=inc_add if safety == "safe" else [],
                        safety=safety,
                        review_reasons=sorted(set(reasons)),
                        disagreement_kinds=dkinds,
                        symbol=dc.symbol,
                    )
                )
                if dc.is_premangled:
                    if "return_type" in dkinds:
                        unblocks.add("unpremangle:return_type_mismatch")
                    if any(k in dkinds for k in ("param_count", "param_types", "const_ref_ptr")):
                        unblocks.add("unpremangle:signature_mismatch")
                else:
                    if any(k in dkinds for k in ("param_count", "param_types", "const_ref_ptr")):
                        unblocks.add("unextern_c:decl_sig_mismatch")
                    if "param_count" in dkinds:
                        unblocks.add("census_fixes:sigs")

        # Cross-header declaration consistency guard (prevents MWCC 10505 illegal overloading):
        # For any identifier `sym`, if ANY header declaration of `sym` still disagrees with canonical
        # (either flagged needs_review or unedited), do not modify a sibling declaration of `sym` in
        # another header or in an includer of that unfixed header!
        safe_fixed_spans: set[tuple[str, int, str]] = {
            (ed.file_path, ed.start_line, ed.symbol)
            for ed in edits
            if ed.safety == "safe" and ed.action in ("fix_header_decl", "adjust_local_decl", "delete_redundant_decl")
        }
        unfixed_header_files_by_sym: dict[str, set[str]] = collections.defaultdict(set)
        for dc, dkinds in decl_disagreements:
            if not dc.is_header or dc.decl_kind in ("header_member", "header_namespace"):
                continue
            if dkinds and (dc.path, dc.start_line, dc.symbol) not in safe_fixed_spans:
                unfixed_header_files_by_sym[dc.symbol].add(dc.path)
        for ed in edits:
            if ed.safety != "safe" and ed.action in ("fix_header_decl", "adjust_local_decl"):
                if Path(ed.file_path).suffix.lower() in UEC.HEADER_SUFFIXES:
                    # Exclude class/namespace C++ member decls (distinct C++ scope from global extern "C")
                    is_member_decl = any(
                        dc.path == ed.file_path
                        and dc.start_line == ed.start_line
                        and dc.decl_kind in ("header_member", "header_namespace")
                        for dc in fam.decls
                    )
                    if not is_member_decl:
                        unfixed_header_files_by_sym[ed.symbol].add(ed.file_path)

        if unfixed_header_files_by_sym:
            for ed in edits:
                if ed.safety != "safe":
                    continue
                unfixed_hdrs = unfixed_header_files_by_sym.get(ed.symbol)
                if not unfixed_hdrs:
                    continue
                if ed.action == "delete_redundant_decl":
                    if ed.includes_to_add and bool(_get_closure(ed.file_path) & unfixed_hdrs):
                        ed.safety = "needs_review"
                        ed.review_reasons = sorted(set(ed.review_reasons) | {"co_included_extern_c_header_unfixed"})
                        ed.includes_to_add = []
                    continue
                if ed.action not in ("fix_header_decl", "adjust_local_decl"):
                    continue
                is_member_decl = any(
                    dc.path == ed.file_path
                    and dc.start_line == ed.start_line
                    and dc.decl_kind in ("header_member", "header_namespace")
                    for dc in fam.decls
                )
                if is_member_decl:
                    continue
                ed_is_hdr = Path(ed.file_path).suffix.lower() in UEC.HEADER_SUFFIXES
                if ed_is_hdr or bool(_get_closure(ed.file_path) & unfixed_hdrs):
                    ed.safety = "needs_review"
                    ed.review_reasons = sorted(set(ed.review_reasons) | {"co_included_extern_c_header_unfixed"})
                    ed.includes_to_add = []

        # Aggregate family status
        safe_edits = [e for e in edits if e.safety == "safe"]
        review_edits = [e for e in edits if e.safety != "safe"]
        for e in review_edits:
            fam_review_reasons.update(e.review_reasons)

        if safe_edits and not review_edits and not fam_review_reasons:
            fam_status = "safe"
        elif safe_edits:
            fam_status = "partial"
        else:
            fam_status = "needs_review"

        sorted_kinds = [k for k in DISAGREEMENT_KINDS if k in fam_disagreements]
        if not sorted_kinds and has_dead_premangled:
            sorted_kinds = ["redundant_dead_decl"]

        canon_dict = asdict(canon)
        if canon_dict.get("params_canon") is not None:
            canon_dict["params_canon"] = list(canon_dict["params_canon"])
        def_dict = asdict(primary_def) if primary_def is not None else None
        if def_dict is not None:
            def_dict["scope"] = list(def_dict["scope"])
            if def_dict.get("params_canon") is not None:
                def_dict["params_canon"] = list(def_dict["params_canon"])

        plan_entries.append(
            FunctionPlan(
                key=fam.key,
                name=fam.name,
                scope=list(fam.scope),
                mangled_symbol=fam.mangled_symbol,
                is_premangled_family=fam.is_premangled_family,
                disagreement_kinds=sorted_kinds,
                status=fam_status,
                canonical=canon_dict,
                definition=def_dict,
                declarations=[
                    {
                        "path": dc.path,
                        "start_line": dc.start_line,
                        "end_line": dc.end_line,
                        "decl_kind": dc.decl_kind,
                        "style": dc.style,
                        "is_header": dc.is_header,
                        "is_static": dc.is_static,
                        "is_const": dc.is_const,
                        "return_canon": dc.return_canon,
                        "params_canon": list(dc.params_canon) if dc.params_canon is not None else None,
                        "disagreements": dk,
                    }
                    for dc, dk in decl_disagreements
                ],
                edits=[asdict(e) for e in edits],
                review_reasons=sorted(fam_review_reasons),
                unblocks=sorted(unblocks),
            )
        )

    if limit is not None and limit > 0:
        plan_entries = plan_entries[:limit]

    # 5. Summarize census & plan
    kind_counts = collections.Counter(k for e in plan_entries for k in e.disagreement_kinds)
    status_counts = collections.Counter(e.status for e in plan_entries)
    edit_action_counts = collections.Counter()
    edit_safety_counts = collections.Counter()
    edit_action_safe = collections.Counter()
    review_reason_counts = collections.Counter()
    unblock_safe_counts = collections.Counter()
    unblock_all_counts = collections.Counter()
    safe_files: set[str] = set()
    safe_units: set[str] = set()

    for ent in plan_entries:
        for ub in ent.unblocks:
            unblock_all_counts[ub] += 1
            if ent.status in ("safe", "partial"):
                unblock_safe_counts[ub] += 1
        for ed in ent.edits:
            act = ed["action"]
            saf = ed["safety"]
            edit_action_counts[act] += 1
            edit_safety_counts[saf] += 1
            if saf == "safe":
                edit_action_safe[act] += 1
                safe_files.add(ed["file_path"])
                if ed.get("unit"):
                    safe_units.add(ed["unit"])
            else:
                for r in ed.get("review_reasons", []):
                    # Collapse type-specific suffix for clean summary grouping
                    base_r = r.split(":", 1)[0]
                    review_reason_counts[base_r] += 1
        if not ent.edits:
            for r in ent.review_reasons:
                review_reason_counts[r.split(":", 1)[0]] += 1

    # Group edits by file for clean downstream application
    edits_by_file: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for ent in plan_entries:
        for ed in ent.edits:
            edits_by_file[ed["file_path"]].append({**ed, "function_key": ent.key})

    return {
        "region": region,
        "summary": {
            "total_families_with_disagreements": len(plan_entries),
            "families_safe": status_counts.get("safe", 0),
            "families_partial": status_counts.get("partial", 0),
            "families_needs_review": status_counts.get("needs_review", 0),
            "disagreement_kind_counts": dict(sorted(kind_counts.items(), key=lambda kv: (-kv[1], kv[0]))),
            "total_edits": sum(edit_action_counts.values()),
            "edits_safe": edit_safety_counts.get("safe", 0),
            "edits_needs_review": edit_safety_counts.get("needs_review", 0),
            "edits_by_action": dict(sorted(edit_action_counts.items())),
            "safe_edits_by_action": dict(sorted(edit_action_safe.items())),
            "safe_files_touched": len(safe_files),
            "safe_units_touched": len(safe_units),
            "review_reasons": dict(sorted(review_reason_counts.items(), key=lambda kv: (-kv[1], kv[0]))),
            "unblock_tags_all": dict(sorted(unblock_all_counts.items())),
            "unblock_tags_safe": dict(sorted(unblock_safe_counts.items())),
            "asm_symbols_analyzed": len(asm_evidence),
        },
        "entries": [asdict(e) for e in plan_entries],
        "edits_by_file": dict(sorted(edits_by_file.items())),
    }


# ---------------------------------------------------------------------------
# Pure text patching primitive (testable without disk I/O)
# ---------------------------------------------------------------------------

def apply_edits_to_text(
    raw_text: str,
    edits: Sequence[Mapping[str, Any]],
) -> tuple[str, dict[str, int]]:
    """Apply a list of safe edits (replace, delete, insert, includes) to *raw_text*.

    Handles:
      * ``fix_header_decl`` / ``adjust_local_decl``: line-range replacement
      * ``delete_redundant_decl``: line blanking + unwrapping empty ``extern "C" { ... }``
        blocks (and standalone ``extern "C"`` lines)
      * ``add_header_decl``: line insertion before ``start_line``
      * ``includes_to_add``: deduplicated ``#include`` insertion via ``UP.insert_includes``
    """
    if not edits:
        return raw_text, {"replaced": 0, "deleted": 0, "inserted": 0, "includes_added": 0}

    lines = raw_text.split("\n")
    clean_lines = UEC.strip_comments_keep_strings(raw_text).split("\n")
    blocks = UEC.find_extern_c_blocks(clean_lines)

    # Deduplicate overlapping line spans cleanly
    replaced = 0
    deleted = 0
    inserted = 0
    includes_to_add: list[str] = []

    deleted_line_indices: set[int] = set()
    touched_blocks: set[tuple[int, int]] = set()
    replacements: dict[tuple[int, int], str] = {}
    insertions: dict[int, list[str]] = collections.defaultdict(list)

    for ed in edits:
        if ed.get("safety") != "safe":
            continue
        act = ed["action"]
        s_ln = int(ed["start_line"])
        e_ln = int(ed["end_line"])
        for inc in ed.get("includes_to_add", ()):
            includes_to_add.append(str(inc))

        if act == "add_header_decl":
            if 1 <= s_ln <= len(lines) + 1:
                insertions[s_ln - 1].append(str(ed["after"]))
                inserted += 1
        elif act == "delete_redundant_decl":
            s_idx = s_ln - 1
            e_idx = e_ln - 1
            if 0 <= s_idx <= e_idx < len(lines):
                for k in range(s_idx, e_idx + 1):
                    deleted_line_indices.add(k)
                if s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
                    deleted_line_indices.add(s_idx - 1)
                for blk in blocks:
                    if blk.open_line < s_idx < blk.close_line:
                        touched_blocks.add((blk.open_line, blk.close_line))
                deleted += 1
        elif act in ("fix_header_decl", "adjust_local_decl"):
            s_idx = s_ln - 1
            e_idx = e_ln - 1
            if 0 <= s_idx <= e_idx < len(lines):
                replacements[(s_idx, e_idx)] = str(ed["after"])

    # Unwrap any extern "C" { ... } block that became completely empty from deletions
    for blk in blocks:
        if (blk.open_line, blk.close_line) not in touched_blocks:
            continue
        guard_lines: set[int] = set()
        if blk.is_ifdef_cplusplus_guard:
            if blk.open_line + 1 < blk.close_line and re.search(r"#\s*endif\b", clean_lines[blk.open_line + 1]):
                guard_lines.add(blk.open_line + 1)
            if blk.close_line - 1 > blk.open_line and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.close_line - 1]):
                guard_lines.add(blk.close_line - 1)
        still_has = any(
            clean_lines[k].strip()
            for k in range(blk.open_line + 1, blk.close_line)
            if k not in deleted_line_indices and k not in guard_lines
        )
        if not still_has:
            deleted_line_indices.add(blk.open_line)
            deleted_line_indices.add(blk.close_line)
            if blk.is_ifdef_cplusplus_guard:
                if blk.open_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.open_line - 1]):
                    deleted_line_indices.add(blk.open_line - 1)
                if blk.open_line + 1 < len(lines) and re.search(r"#\s*endif\b", clean_lines[blk.open_line + 1]):
                    deleted_line_indices.add(blk.open_line + 1)
                if blk.close_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.close_line - 1]):
                    deleted_line_indices.add(blk.close_line - 1)
                if blk.close_line + 1 < len(lines) and re.search(r"#\s*endif\b", clean_lines[blk.close_line + 1]):
                    deleted_line_indices.add(blk.close_line + 1)

    # Apply deletions (blanking lines to keep indices stable)
    new_lines = list(lines)
    for k in deleted_line_indices:
        new_lines[k] = ""

    # Apply replacements bottom-up (skipping any span overlapping a deletion or earlier replacement)
    used_indices: set[int] = set(deleted_line_indices)
    for (s_idx, e_idx), repl_text in sorted(replacements.items(), key=lambda kv: kv[0], reverse=True):
        span_set = set(range(s_idx, e_idx + 1))
        if span_set & used_indices:
            continue
        used_indices.update(span_set)
        new_lines[s_idx : e_idx + 1] = repl_text.split("\n")
        replaced += 1

    # Apply insertions bottom-up (if replacements changed line count earlier, insertions are in header classes
    # where spans don't shift above them — adjust for simple bottom-up order)
    for ins_idx in sorted(insertions.keys(), reverse=True):
        idx_clamped = min(ins_idx, len(new_lines))
        new_lines[idx_clamped:idx_clamped] = insertions[ins_idx]

    # Insert missing includes at top of file
    new_lines, inc_added = UP.insert_includes(new_lines, includes_to_add)
    return "\n".join(new_lines), {
        "replaced": replaced,
        "deleted": deleted,
        "inserted": inserted,
        "includes_added": inc_added,
    }


# ---------------------------------------------------------------------------
# Apply engine (per-unit verification, .text identity + rollback + full build)
# ---------------------------------------------------------------------------

def apply_plan_units(
    units: Sequence[str],
    *,
    project: Project,
    region: str = "us",
    plan: Mapping[str, Any] | None = None,
    limit: int | None = None,
    run_full_build_at_end: bool = True,
    run_hexdiff: Callable[..., tuple[int, dict[str, Any] | None, str]] = FU._run_hexdiff_json,
    run_full_build: Callable[[Path, str], tuple[int, str]] = UP._default_run_full_build,
    run_link_gate: Callable[[Path, str], tuple[int, str]] = UP._default_run_link_gate,
    baseline_report: Mapping[str, set[str]] | None = None,
) -> dict[str, Any]:
    """Apply safe edits for *units*, proving ``.text`` byte-identity per unit & transitive includer.

    For each requested unit (up to *limit*):
      1. Collect safe edits touching that unit's source or companion header.
      2. Snapshot backups + baseline ``.text`` SHA-256 + ``✓`` sets for the unit
         and every transitive includer of any edited header.
      3. Apply edits, rebuild every affected unit via ``hexdiff.py`` (repo lock),
         and verify byte-identical ``.text`` and zero lost ``✓``.
      4. Roll back that unit atomically on compile error, ``.text`` drift, or ``✓`` loss.
    After all units finish (if any applied and *run_full_build_at_end* is True):
      5. Run full build (0 FAILED), ``link-gate``, and whole-tree ``✓`` parity
         against ``report_last.json``; restore everything on failure.
    """
    root = project.root
    units_list = list(units)
    if limit is not None and limit > 0:
        units_list = units_list[:limit]
    units_set = set(units_list)

    if plan is None:
        plan = build_plan(root, project=project, region=region, units_filter=units_set)

    # Resolve all objdiff units
    all_units: list[Any] = []
    unit_by_name: dict[str, Any] = {}
    src_to_unit_obj: dict[Path, Any] = {}
    try:
        all_units = list(project.load_objdiff_units())
        for u in all_units:
            unit_by_name[u.name] = u
            if u.source_path is not None:
                src_to_unit_obj[u.source_path.resolve()] = u
    except Exception:
        pass

    # Partition safe edits by unit (assigning header edits to the requesting unit if passed as path or companion)
    edits_by_file: Mapping[str, Sequence[Mapping[str, Any]]] = plan.get("edits_by_file", {})
    unit_files_map: dict[str, list[str]] = collections.defaultdict(list)
    for rel, elist in edits_by_file.items():
        safe_el = [e for e in elist if e.get("safety") == "safe"]
        if not safe_el:
            continue
        # Match by explicit unit name or file path
        matched_u: str | None = None
        for e in safe_el:
            if e.get("unit") and e["unit"] in units_set:
                matched_u = str(e["unit"])
                break
        if matched_u is None and rel in units_set:
            matched_u = rel
        if matched_u is None:
            # Check if rel is a companion header of a requested unit
            rel_resolved = (root / rel).resolve()
            for u_name in units_list:
                uobj = unit_by_name.get(u_name)
                if uobj is not None and uobj.source_path is not None:
                    sp_res = uobj.source_path.resolve()
                    if rel_resolved.stem == sp_res.stem and rel_resolved.parent == sp_res.parent:
                        matched_u = u_name
                        break
        if matched_u is not None:
            unit_files_map[matched_u].append(rel)

    if not unit_files_map:
        return {"status": "no_safe_edits", "units": sorted(units_set), "results": []}

    all_session_backups: dict[Path, bytes] = {}
    unit_results: list[dict[str, Any]] = []
    applied_units: list[str] = []

    for u_key in units_list:
        rels = sorted(set(unit_files_map.get(u_key, ())))
        if not rels:
            unit_results.append({"unit": u_key, "status": "no_safe_edits"})
            continue

        edited_paths = {root / r for r in rels}
        edited_headers = {p for p in edited_paths if p.suffix.lower() in UEC.HEADER_SUFFIXES}

        # Determine every unit to verify: this unit + all transitive includers of edited headers
        verify_units_map: dict[str, Any] = {}
        uobj = unit_by_name.get(u_key)
        if uobj is None:
            try:
                uobj = project.resolve_unit(u_key)
            except Exception:
                uobj = None
        if uobj is not None and uobj.base_path is not None:
            verify_units_map[uobj.name] = uobj
        for fp in edited_paths:
            cu = src_to_unit_obj.get(fp.resolve())
            if cu is not None and cu.base_path is not None:
                verify_units_map[cu.name] = cu
        if edited_headers and all_units:
            for iu in UEC.find_header_includer_units(root, edited_headers, all_units):
                verify_units_map[iu.name] = iu

        # Snapshot baseline .text bytes & ✓ sets
        baselines: dict[str, tuple[bytes, str, dict[str, Any]]] = {}
        abort_reason: str | None = None
        for vn in sorted(verify_units_map):
            vo = verify_units_map[vn]
            if not vo.base_path.is_file():
                rc0, _, err0 = run_hexdiff(vn, root=root, build=True)
                if rc0 == 2 or not vo.base_path.is_file():
                    abort_reason = f"baseline build failed on {vn}: {err0[-300:]}"
                    break
            objread.require_elf(vo.base_path)
            bt = objread.text_bytes(vo.base_path)
            if bt is None:
                abort_reason = f"could not read baseline .text for {vn}"
                break
            _, bhd, _ = run_hexdiff(vn, root=root, build=False)
            baselines[vn] = (bt, hashlib.sha256(bt).hexdigest(), FU._hexdiff_summary(bhd))

        if abort_reason is not None:
            unit_results.append({"unit": u_key, "status": "aborted", "reason": abort_reason})
            continue

        # Back up files touched by this unit
        unit_backups: dict[Path, bytes] = {}
        for fp in sorted(edited_paths):
            if fp.is_file():
                data = fp.read_bytes()
                unit_backups[fp] = data
                all_session_backups.setdefault(fp, data)

        def _rollback_unit(reason: str) -> dict[str, Any]:
            FU._restore_backups(unit_backups, root)
            for vn in sorted(verify_units_map):
                run_hexdiff(vn, root=root, build=True)
            return {"unit": u_key, "status": "reverted", "reason": reason, "files": rels}

        # Apply edits to disk
        file_stats: dict[str, dict[str, int]] = {}
        for rel in rels:
            fp = root / rel
            if not fp.is_file():
                continue
            raw_text = fp.read_bytes().decode("latin-1")
            safe_el = [e for e in edits_by_file[rel] if e.get("safety") == "safe"]
            new_text, st = apply_edits_to_text(raw_text, safe_el)
            fp.write_bytes(new_text.encode("latin-1"))
            file_stats[rel] = st

        # Rebuild & prove .text byte-identity on every verified unit
        drift_err: str | None = None
        verified: list[str] = []
        for vn in sorted(verify_units_map):
            vo = verify_units_map[vn]
            rc, hd, stderr = run_hexdiff(vn, root=root, build=True)
            if rc == 2 or hd is None:
                drift_err = f"compile error on {vn}: {stderr.strip()[-400:]}"
                break
            objread.require_elf(vo.base_path)
            after_text = objread.text_bytes(vo.base_path)
            before_text, before_sha, before_stats = baselines[vn]
            if after_text != before_text:
                after_sha = hashlib.sha256(after_text).hexdigest()[:12] if after_text is not None else "None"
                drift_err = f".text changed on {vn} ({before_sha[:12]} -> {after_sha})"
                break
            after_stats = FU._hexdiff_summary(hd)
            lost = sorted(before_stats["check_syms"] - after_stats["check_syms"])
            if lost:
                drift_err = f"lost ✓ on {vn}: {lost[:5]}"
                break
            if baseline_report:
                rep_lost = UEC.check_report_parity(vn, hd, baseline_report)
                if rep_lost:
                    drift_err = f"report baseline regression on {vn}: {rep_lost[:5]}"
                    break
            verified.append(vn)

        if drift_err is not None:
            unit_results.append(_rollback_unit(drift_err))
            continue

        applied_units.append(u_key)
        unit_results.append(
            {
                "unit": u_key,
                "status": "applied",
                "files_edited": sorted(file_stats.keys()),
                "edit_stats": file_stats,
                "verified_units": verified,
                "text_identical": True,
            }
        )

    # Full build + link-gate + whole-tree parity at the end
    full_build_ok = True
    link_gate_ok = True
    whole_tree_parity_ok = True
    if applied_units and run_full_build_at_end:
        fb_rc, fb_log = run_full_build(root, region)
        if fb_rc != 0:
            FU._restore_backups(all_session_backups, root)
            return {
                "status": "reverted_full_build",
                "reason": f"full build failed (rc={fb_rc}): {fb_log.strip()[-400:]}",
                "results": unit_results,
            }
        lg_rc, lg_msg = run_link_gate(root, region)
        if lg_rc != 0:
            FU._restore_backups(all_session_backups, root)
            return {
                "status": "reverted_link_gate",
                "reason": f"link-gate failed (rc={lg_rc}): {lg_msg}",
                "results": unit_results,
            }
        if baseline_report:
            report_path = root / "build" / region / "report.json"
            tree_lost = UP.check_whole_tree_report_parity(report_path, baseline_report)
            if tree_lost:
                FU._restore_backups(all_session_backups, root)
                return {
                    "status": "reverted_parity",
                    "reason": f"whole-tree parity lost ({len(tree_lost)}): {tree_lost[:5]}",
                    "results": unit_results,
                }

    overall = "applied" if applied_units else "reverted"
    return {
        "status": overall,
        "applied_units": applied_units,
        "results": unit_results,
        "full_build_ok": full_build_ok,
        "link_gate_ok": link_gate_ok,
        "whole_tree_parity_ok": whole_tree_parity_ok,
    }


# ---------------------------------------------------------------------------
# Summary markdown & CLI
# ---------------------------------------------------------------------------

def format_summary_markdown(plan: Mapping[str, Any]) -> str:
    """Render a concise human-readable Markdown summary of the census and dry-run plan."""
    s = plan["summary"]
    lines = [
        "# Declaration Signature Census & Fix Plan",
        "",
        f"- **Region:** `{plan['region']}`",
        f"- **Function families with disagreements:** {s['total_families_with_disagreements']:,}",
        f"  - Safe (all edits mechanical): **{s['families_safe']:,}**",
        f"  - Partial (mix of safe + review edits): **{s['families_partial']:,}**",
        f"  - Needs review (no safe edits): **{s['families_needs_review']:,}**",
        f"- **Proposed edits:** {s['total_edits']:,} total (**{s['edits_safe']:,}** safe across {s['safe_files_touched']:,} files / {s['safe_units_touched']:,} units; **{s['edits_needs_review']:,}** needs review)",
        f"- **Retail ASM symbols analyzed for return-type evidence:** {s['asm_symbols_analyzed']:,}",
        "",
        "## Disagreement Kinds",
        "",
        "| Disagreement Kind | Function Families |",
        "|---|---:|",
    ]
    for kind, cnt in s["disagreement_kind_counts"].items():
        lines.append(f"| `{kind}` | {cnt:,} |")

    lines.extend([
        "",
        "## Proposed Edits by Action",
        "",
        "| Action | Total | Safe / Mechanical | Needs Review |",
        "|---|---:|---:|---:|",
    ])
    for act, tot in s["edits_by_action"].items():
        saf = s["safe_edits_by_action"].get(act, 0)
        lines.append(f"| `{act}` | {tot:,} | {saf:,} | {tot - saf:,} |")

    lines.extend([
        "",
        "## Projected Unblock Tags (Function Families)",
        "",
        "| Downstream Guard | Total Families | Safe/Partial Families |",
        "|---|---:|---:|",
    ])
    for tag, tot in s["unblock_tags_all"].items():
        saf = s["unblock_tags_safe"].get(tag, 0)
        lines.append(f"| `{tag}` | {tot:,} | {saf:,} |")

    lines.extend([
        "",
        "## Top Review Reasons (Why Edits Were Flagged Instead of Auto-Applied)",
        "",
        "| Review Reason | Count |",
        "|---|---:|",
    ])
    for r, cnt in list(s["review_reasons"].items())[:20]:
        lines.append(f"| `{r}` | {cnt:,} |")

    # Sample safe edits
    safe_samples = [
        (ent["key"], ed)
        for ent in plan.get("entries", [])
        for ed in ent.get("edits", [])
        if ed.get("safety") == "safe"
    ][:15]
    if safe_samples:
        lines.extend([
            "",
            "## Sample Safe Mechanical Edits",
            "",
            "| Function | Action | File:Line | Kinds |",
            "|---|---|---|---|",
        ])
        for fkey, ed in safe_samples:
            lines.append(
                f"| `{fkey}` | `{ed['action']}` | `{ed['file_path']}:{ed['start_line']}` | `{', '.join(ed['disagreement_kinds'])}` |"
            )

    return "\n".join(lines) + "\n"


def format_console_summary(plan: Mapping[str, Any]) -> str:
    s = plan["summary"]
    lines = [
        f"fix_decl_sigs plan (region={plan['region']}):",
        f"  families with disagreements : {s['total_families_with_disagreements']} "
        f"(safe={s['families_safe']}, partial={s['families_partial']}, needs_review={s['families_needs_review']})",
        f"  proposed edits              : total={s['total_edits']}  safe={s['edits_safe']}  "
        f"needs_review={s['edits_needs_review']}  (safe files={s['safe_files_touched']}, units={s['safe_units_touched']})",
        f"  asm return-type analyzed    : {s['asm_symbols_analyzed']}",
        "\nDisagreement kinds:",
    ]
    for k, cnt in s["disagreement_kind_counts"].items():
        lines.append(f"  {k:24s}: {cnt:5d}")
    lines.append("\nEdits by action (safe / total):")
    for act, tot in s["edits_by_action"].items():
        saf = s["safe_edits_by_action"].get(act, 0)
        lines.append(f"  {act:24s}: {saf:5d} / {tot:5d}")
    lines.append("\nTop review reasons:")
    for r, cnt in list(s["review_reasons"].items())[:12]:
        lines.append(f"  {r:34s}: {cnt:5d}")
    return "\n".join(lines)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--dry-run", "--dry", dest="dry_run", action="store_true", help="Plan only; write JSON/summary (default)")
    mode.add_argument("--apply", action="store_true", help="Apply safe edits for --units with .text byte-identity verification")
    ap.add_argument("--out", type=Path, default=DEFAULT_PLAN_OUT, help="Dry-run plan JSON path")
    ap.add_argument("--summary-out", type=Path, default=None, help="Optional Markdown summary output path")
    ap.add_argument("--plan", type=Path, default=None, help="Existing plan JSON to consume in --apply mode")
    ap.add_argument("--units", type=str, default=None, help="Comma-separated unit names or file paths")
    ap.add_argument("--limit", type=int, default=None, help="Cap number of plan entries (dry-run) or units (apply)")
    ap.add_argument("--region", type=str, default="us", help="Primary region (default: us)")
    ap.add_argument("--no-asm", action="store_true", help="Skip retail asm return-type inference")
    ap.add_argument("--no-full-build", action="store_true", help="Skip full build / link-gate at end of --apply")
    args = ap.parse_args(argv)

    cfg = load_config(None, ROOT)
    cfg.region = args.region
    project = Project(cfg)
    units_filter = {u.strip() for u in args.units.split(",") if u.strip()} if args.units else None

    if not args.apply:
        plan = build_plan(
            ROOT,
            project=project,
            region=args.region,
            units_filter=units_filter,
            limit=args.limit,
            use_asm=not args.no_asm,
        )
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
        if args.summary_out is not None:
            args.summary_out.parent.mkdir(parents=True, exist_ok=True)
            args.summary_out.write_text(format_summary_markdown(plan), encoding="utf-8")
        print(format_console_summary(plan))
        print(f"\nwrote {args.out}")
        if args.summary_out is not None:
            print(f"wrote {args.summary_out}")
        return 0

    if not units_filter:
        ap.error("--apply requires --units <u1,u2,...>")

    plan = None
    if args.plan and args.plan.is_file():
        plan = json.loads(args.plan.read_text(encoding="utf-8"))

    baseline_path = ROOT / "build" / args.region / "checkpoints" / "report_last.json"
    baseline_report = UEC.load_report_baseline(baseline_path) if baseline_path.is_file() else None
    res = apply_plan_units(
        sorted(units_filter),
        project=project,
        region=args.region,
        plan=plan,
        limit=args.limit,
        run_full_build_at_end=not args.no_full_build,
        baseline_report=baseline_report,
    )
    print(json.dumps(res, indent=2))
    return 0 if res.get("status") in ("applied", "no_safe_edits") else 1


if __name__ == "__main__":
    sys.exit(main())
