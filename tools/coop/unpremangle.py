#!/usr/bin/env python3
"""Rewrite premangled C++ identifiers (``meth__ClsF...``) to real C++ calls.

Retires ``premangled`` ban-counter hits (``tools/coop/land/bans.py``) and
``mangled_c`` ``extern "C"`` declarations (``tools/coop/faithful.py``) for
symbols whose real ``Class::method`` (or ``ns::func``) is already declared in a
project header, with zero codegen change.

Key design invariants:
  * **Real MWCC demangler** (``tools/coop/lib/mwcc_demangle.py``) parses class,
    namespace (``Q``), ``const``/``volatile`` methods (``CF``), pointers,
    references, arrays, function pointers, templates, operators, and variadics.
    Non-functions (``__vt__``, ``__RTTI__``) and hex placeholders
    (``__ct__800FBF08``) are rejected cleanly.
  * **Exact signature matching** against indexed header declarations (class,
    constness, parameter types after typedef/scope resolution, and return type
    against the TU's ``extern "C"`` declaration).
  * **Static, non-static, namespace, and virtual dispatch**:
      - static member / namespace function: ``sym(a, b)`` -> ``Qual::meth(a, b)``
      - non-static non-virtual member: ``sym(p, a, b)`` -> ``p->meth(a, b)``
        (or ``obj.meth(a, b)`` when receiver is ``&obj``)
      - non-static virtual member (direct or inherited): emits qualified call
        ``p->Qual::meth(a, b)`` (or ``obj.Qual::meth(a, b)``) to preserve the
        original direct ``bl`` codegen rather than switching to vtable dispatch.
      - address-of (``&sym`` / bare table entry): becomes ``&Qual::meth`` only
        for non-overloaded static/namespace functions (same 4-byte function
        pointer type); non-static member pointers (12-byte PTMF in MWCC PPC)
        are guarded and reported.
  * **Guards**: skips headers not includable from the TU (search-path/layering,
    include cycles, hub type/symbol conflicts, C-included headers), signature or
    return-type mismatches, inaccessible ``private``/``protected`` members,
    mismatched/unknown receiver expression types, data symbols, and definitions.
  * **Verification in ``--apply`` mode** (reusing ``tools/coop/unextern_c.py``
    helpers): ``.text`` SHA-256 byte-identity on every edited TU and every
    transitive includer of any changed header, full build (0 FAILED),
    ``link-gate``, and whole-tree ``✓`` parity against
    ``build/<region>/checkpoints/report_last.json``, with atomic rollback on any
    failure.

Usage:
  .venv/bin/python3 tools/coop/unpremangle.py --dry
  .venv/bin/python3 tools/coop/unpremangle.py --apply --units main/kyoshin/CCollepedia
"""

from __future__ import annotations

import argparse
import collections
import hashlib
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

from tools.coop import fix_unpaired as FU  # noqa: E402
from tools.coop import link_gate  # noqa: E402
from tools.coop import unextern_c as UEC  # noqa: E402
from tools.coop.land import bans  # noqa: E402
from tools.coop.lib import objread  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.mwcc_demangle import (  # noqa: E402
    DemangledSymbol,
    demangle,
    is_special_non_function,
)
from tools.coop.lib.project import Project  # noqa: E402

DEFAULT_PLAN_OUT = Path("/tmp/xb/premangled/plan.json")

# Source/header roots scanned for premangled uses.
SCAN_SOURCE_ROOTS = ("src", "include", "libs/monolib", "libs/nw4r")

# Header roots indexed for class/namespace declarations (order = preference).
HEADER_INDEX_ROOTS: tuple[tuple[str, str, bool], ...] = (
    # (repo-relative prefix, quote style '"' or '<', is_public)
    ("include", '"', True),
    ("libs/monolib/include", '"', True),
    ("libs/nw4r/include", "<", True),
    ("libs/RVL_SDK/include", "<", True),
    ("libs/CriWare/include", "<", True),
    ("libs/PowerPC_EABI_Support/include/stl", "<", True),
    ("libs/PowerPC_EABI_Support/include", "<", True),
    ("src", '"', True),
    ("libs/monolib/src", '"', False),
)

# Extra canonical typedef aliases beyond unextern_c._TYPE_ALIASES.
EXTRA_TYPE_ALIASES: dict[str, str] = {
    **UEC._TYPE_ALIASES,
    "UNKWORD": "int",
    "uint": "unsigned int",
    "size_t": "unsigned long",
    "ptrdiff_t": "long",
    "s8": "signed char",
    "u8": "unsigned char",
    "s16": "short",
    "u16": "unsigned short",
    "s32": "long",
    "u32": "unsigned long",
    "s64": "long long",
    "u64": "unsigned long long",
    "f32": "float",
    "f64": "double",
    "BOOL": "int",
    "UNKTYPE": "void",
}

_INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*([<"])([^>"]+)[>"]', re.M)
_PREMANGLED_RE = bans.BANS["premangled"]
_IDENT_RE = re.compile(r"\b[A-Za-z_]\w*\b")
_TYPE_KEYWORDS = frozenset({
    "void", "bool", "char", "short", "int", "long", "float", "double",
    "signed", "unsigned", "const", "volatile", "wchar_t",
})
_NON_TYPE_WORDS = frozenset({
    "if", "else", "for", "while", "switch", "return", "case", "goto",
    "sizeof", "typedef", "using", "throw", "new", "delete", "catch", "do",
    "break", "continue", "default", "public", "protected", "private",
    "friend", "extern", "static", "inline", "__inline", "virtual", "explicit",
    "mutable", "register", "operator", "namespace", "template", "typename",
    "true", "false", "NULL",
})

# Regex for class/struct header openings.
_CLASS_HEAD_RE = re.compile(
    r"\b(class|struct)\s+(?:__declspec\s*\([^)]*\)\s+)?"
    r"([A-Za-z_]\w*)\s*(?::\s*([^{;]+?))?\s*\{"
)
_NS_HEAD_RE = re.compile(r"\bnamespace\s+([A-Za-z_]\w*)\s*\{")
_TYPEDEF_SIMPLE_RE = re.compile(
    r"\btypedef\s+([^;{}]+?)\s+([A-Za-z_]\w*)\s*(?:\[\s*[^\]]*\s*\])?\s*;"
)
_TYPEDEF_STRUCT_RE = re.compile(
    r"\btypedef\s+(?:struct|class|union|enum)\s+([A-Za-z_]\w*)\s*\{[^}]*\}\s*([A-Za-z_]\w*)\s*;",
    re.S,
)
_ACCESS_LABEL_RE = re.compile(r"^\s*(public|protected|private)\s*:")
_FRIEND_CLASS_RE = re.compile(r"\bfriend\s+(?:class|struct)\s+([A-Za-z_][\w:]*)\s*;")


# ---------------------------------------------------------------------------
# Data models
# ---------------------------------------------------------------------------

@dataclass
class HeaderMember:
    """One member function or namespace function declared in a header."""

    header_path: str  # repo-relative
    include_spelling: str  # e.g. '"monolib/device/CDeviceFont.hpp"' or '<nw4r/math/math_triangular.h>'
    is_public_header: bool
    scope: tuple[str, ...]  # e.g. ("CDeviceFont",) or ("cf", "CfGameManager") or ("nw4r", "math")
    owner_kind: str  # "class" | "struct" | "namespace"
    name: str
    access: str  # "public" | "protected" | "private"
    is_static: bool
    is_virtual: bool
    is_const: bool
    is_volatile: bool
    is_inline: bool
    return_raw: str
    return_canon: str | None
    params_raw: str
    params_canon: tuple[str, ...] | None
    is_variadic: bool
    line: int

    @property
    def qual_scope(self) -> str:
        return "::".join(self.scope)


@dataclass
class ClassInfo:
    """Indexed class/struct metadata from headers."""

    qual_name: str
    scope: tuple[str, ...]
    header_path: str
    bases: list[tuple[str, str]] = field(default_factory=list)  # (access, qual_base_name)
    fields: dict[str, str] = field(default_factory=dict)  # field_name -> raw type
    friends: set[str] = field(default_factory=set)


@dataclass
class HeaderIndex:
    """Repository-wide header index for member lookup, typedefs, and hub guards."""

    root: Path
    members: dict[tuple[tuple[str, ...], str], list[HeaderMember]] = field(
        default_factory=lambda: collections.defaultdict(list)
    )
    classes: dict[str, ClassInfo] = field(default_factory=dict)  # qual_name -> ClassInfo
    short_to_qual_types: dict[str, set[str]] = field(
        default_factory=lambda: collections.defaultdict(set)
    )
    typedefs: dict[str, str] = field(default_factory=dict)  # qual_or_short -> raw underlying
    header_includes: dict[str, list[str]] = field(default_factory=dict)  # rel -> list[resolved rel]
    header_defined_types: dict[str, set[str]] = field(
        default_factory=lambda: collections.defaultdict(set)
    )
    header_typedefs: dict[str, dict[str, str]] = field(
        default_factory=lambda: collections.defaultdict(dict)
    )
    header_global_decls: dict[str, dict[str, str]] = field(
        default_factory=lambda: collections.defaultdict(dict)
    )
    header_include_spelling: dict[str, tuple[str, bool]] = field(default_factory=dict)
    hdr_by_tail: dict[str, list[str]] = field(
        default_factory=lambda: collections.defaultdict(list)
    )
    _transitive_cache: dict[str, frozenset[str]] = field(default_factory=dict)

    def transitive_includes(self, start_rel: str) -> frozenset[str]:
        """Return all headers transitively included by *start_rel* (excluding *start_rel*)."""
        cached = self._transitive_cache.get(start_rel)
        if cached is not None:
            return cached
        visited: set[str] = set()
        queue = collections.deque(self.header_includes.get(start_rel, ()))
        while queue:
            cur = queue.popleft()
            if cur in visited or cur == start_rel:
                continue
            visited.add(cur)
            for nxt in self.header_includes.get(cur, ()):
                if nxt not in visited:
                    queue.append(nxt)
        res = frozenset(visited)
        self._transitive_cache[start_rel] = res
        return res

    def is_derived_or_same(self, derived_qual: str, base_qual: str) -> bool:
        """True if *derived_qual* equals *base_qual* or inherits from it."""
        if derived_qual == base_qual:
            return True
        visited: set[str] = {derived_qual}
        queue = collections.deque([derived_qual])
        while queue:
            cur = queue.popleft()
            ci = self.classes.get(cur)
            if ci is None:
                continue
            for _acc, bname in ci.bases:
                if bname == base_qual:
                    return True
                if bname not in visited:
                    visited.add(bname)
                    queue.append(bname)
        return False

    def resolve_type_name(self, name: str, scope: tuple[str, ...] = ()) -> str:
        """Resolve an unqualified or partially-qualified type name within *scope*."""
        clean = name.lstrip(":")
        for k in range(len(scope), 0, -1):
            cand = "::".join(scope[:k]) + "::" + clean
            if cand in self.classes or cand in self.typedefs:
                return cand
        if clean in self.classes or clean in self.typedefs:
            return clean
        if "::" not in clean:
            matches = self.short_to_qual_types.get(clean)
            if matches and len(matches) == 1:
                only = next(iter(matches))
                if scope and only.startswith(scope[0] + "::"):
                    return only
        return clean


@dataclass
class DeclRecord:
    """One forward/extern declaration of a premangled identifier in a file."""

    path: str
    symbol: str
    start_line: int  # 1-based
    end_line: int  # 1-based inclusive
    style: str  # "inline" | "standalone" | "block" | "plain_extern" | "plain"
    return_raw: str
    return_canon: str | None
    params_raw: str
    params_canon: tuple[str, ...] | None
    multi_stmt_line: bool = False
    block_open_line: int | None = None
    block_close_line: int | None = None
    has_pp_in_block: bool = False


@dataclass
class Occurrence:
    """One occurrence of a premangled identifier in a file."""

    symbol: str
    kind: str  # "call" | "addr_of" | "decl" | "def" | "data_decl" | "other"
    start: int  # char offset of identifier start
    end: int  # char offset of identifier end
    line: int  # 1-based line
    # Call-specific offsets (when kind == "call")
    call_close_paren: int | None = None
    arg_spans: list[tuple[int, int]] = field(default_factory=list)
    args_raw: list[str] = field(default_factory=list)
    # Address-of info
    has_leading_amp: bool = False
    amp_start: int | None = None
    # Enclosing function/method context
    enclosing_class: str | None = None
    enclosing_namespace: tuple[str, ...] = ()
    enclosing_const: bool = False
    enclosing_func_start: int = 0
    enclosing_func_header: str = ""
    snippet: str = ""


@dataclass
class SpanEdit:
    """One half-open character-range replacement ``raw[start:end] = replacement``."""

    start: int
    end: int
    replacement: str
    priority: int = 0  # tie-breaker for zero-length insertions at same offset


@dataclass
class RewriteSite:
    """One planned rewrite of a premangled call or address-of occurrence."""

    line: int
    kind: str  # "member" | "member_dot" | "qualified_virtual" | "qualified_virtual_dot" | "static" | "namespace" | "addr_of_static"
    before: str
    after: str
    receiver_expr: str | None = None
    receiver_type: str | None = None


@dataclass
class SymbolPlan:
    """Plan entry for one ``(file, premangled_symbol)`` pair."""

    unit: str
    file_path: str
    library: str
    symbol: str
    demangled_sig: str | None
    demangled_kind: str | None
    status: str  # "convertible" | "guarded"
    guards: list[str] = field(default_factory=list)
    guard_details: dict[str, Any] = field(default_factory=dict)
    total_hits: int = 0  # bans["premangled"] hits in this file for this symbol
    call_count: int = 0
    addr_of_count: int = 0
    decl_count: int = 0
    mangled_c_decls: int = 0
    target_header: str | None = None
    include_spelling: str | None = None
    include_needed: bool = False
    member_is_static: bool = False
    member_is_virtual: bool = False
    member_is_const: bool = False
    member_owner_kind: str | None = None
    member_access: str | None = None
    rewrites: list[dict[str, Any]] = field(default_factory=list)
    addr_of_reports: list[dict[str, Any]] = field(default_factory=list)
    decls_in_file: list[dict[str, Any]] = field(default_factory=list)
    companion_decls_to_remove: list[dict[str, Any]] = field(default_factory=list)


# ---------------------------------------------------------------------------
# Type normalization (with typedef & enclosing-scope resolution)
# ---------------------------------------------------------------------------

def _canonicalize_base_and_suffix(
    raw_type: str,
    *,
    scope: tuple[str, ...] = (),
    index: HeaderIndex | None = None,
    strip_param_name: bool = True,
    top_level_param: bool = True,
) -> str | None:
    """Normalize a C++ type (param or return type) to match ``mwcc_demangle`` canonical form."""
    s = re.sub(r"\s+", " ", raw_type.strip())
    if not s:
        return None
    if s == "...":
        return "..."
    # Strip default value `= ...`
    if strip_param_name and "=" in s:
        s = s.split("=", 1)[0].strip()

    # Handle function pointer `ret (*name)(args)` or `ret (*)(args)`
    m_fp = re.match(r"^(.+?)\(\s*\*\s*(?:[A-Za-z_]\w*)?\s*\)\s*\((.*)\)\s*$", s)
    if m_fp:
        ret_n = _canonicalize_base_and_suffix(
            m_fp.group(1), scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
        p_raw = m_fp.group(2).strip()
        if p_raw in ("", "void"):
            p_str = ""
        else:
            p_list: list[str] = []
            for part in UEC._split_top_level_args(p_raw):
                pn = _canonicalize_base_and_suffix(
                    part, scope=scope, index=index, strip_param_name=True, top_level_param=True
                )
                if pn is None:
                    return None
                p_list.append(pn)
            p_str = ", ".join(p_list)
        if ret_n is None:
            return None
        return f"{ret_n} (*)({p_str})"

    # Handle pointer/ref to array `const float (*m)[3][4]` or `float (&m)[3][4]`
    m_arrptr = re.match(r"^(.+?)\(\s*([*&])\s*(?:[A-Za-z_]\w*)?\s*\)\s*((?:\[\s*\d+\s*\])+)\s*$", s)
    if m_arrptr:
        elem_n = _canonicalize_base_and_suffix(
            m_arrptr.group(1), scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
        if elem_n is None:
            return None
        dims = re.sub(r"\s+", "", m_arrptr.group(3))
        return f"{elem_n} ({m_arrptr.group(2)}){dims}"

    # Array parameter `T a[N]` decays to `T*` (or `T (*)[M]` for `T a[N][M]`)
    arr_dims = re.findall(r"\[\s*(\d*)\s*\]", s)
    if arr_dims:
        s = re.sub(r"\s*(?:\[\s*\d*\s*\])+\s*$", "", s).strip()

    # Strip elaborated/storage keywords
    s = re.sub(r"\b(?:register|struct|class|enum|typename|inline|__inline|static|virtual|explicit|extern)\b", " ", s)
    s = re.sub(r'__declspec\s*\([^)]*\)', " ", s)
    s = re.sub(r"\s+", " ", s).strip()
    if not s:
        return None

    # Tokenize around * and & (preserving template <...> and ::)
    s = re.sub(r"\s*([*&])\s*", r" \1 ", s)
    toks = [t for t in s.split() if t]
    if not toks:
        return None

    # Strip trailing parameter identifier if requested
    if strip_param_name and len(toks) >= 2:
        last = toks[-1]
        prev = toks[-2]
        if (
            re.fullmatch(r"[A-Za-z_]\w*", last)
            and last not in _TYPE_KEYWORDS
            and (
                prev in ("*", "&", "const", "volatile")
                or prev in _TYPE_KEYWORDS
                or re.fullmatch(r"[A-Za-z_:][\w:<>]*", prev)
            )
        ):
            if prev in ("const", "volatile") and len(toks) == 2:
                pass
            elif (
                prev in ("const", "volatile")
                and len(toks) >= 3
                and toks[-3] not in ("*", "&")
                and toks[-3] not in _TYPE_KEYWORDS
            ):
                pass
            else:
                toks.pop()

    if arr_dims:
        if len(arr_dims) == 1:
            toks.append("*")
        else:
            # T a[N][M] decays to T (*)[M]
            elem = _canonicalize_base_and_suffix(
                " ".join(toks), scope=scope, index=index, strip_param_name=False, top_level_param=False
            )
            if elem is None:
                return None
            rest_dims = "".join(f"[{d}]" for d in arr_dims[1:])
            return f"{elem} (*){rest_dims}"

    # Drop top-level cv-qualifiers on by-value params or after final `*`
    if top_level_param:
        if "*" not in toks and "&" not in toks:
            toks = [t for t in toks if t not in ("const", "volatile")]
        else:
            while toks and toks[-1] in ("const", "volatile"):
                toks.pop()

    split_i = len(toks)
    for idx, t in enumerate(toks):
        if t in ("*", "&"):
            split_i = idx
            break
    base_toks = toks[:split_i]
    suffix_toks = toks[split_i:]

    has_const = "const" in base_toks
    has_vol = "volatile" in base_toks
    base_toks = [t for t in base_toks if t not in ("const", "volatile")]
    base_str = " ".join(base_toks).strip()
    if not base_str:
        return None
    if base_str.startswith("::"):
        base_str = base_str[2:]

    # Iteratively resolve built-in aliases + header typedefs (up to 6 hops)
    resolved_extra_const = False
    resolved_extra_suffix: list[str] = []
    for _ in range(6):
        if base_str in EXTRA_TYPE_ALIASES:
            base_str = EXTRA_TYPE_ALIASES[base_str]
            continue
        if index is not None:
            # Try scoped then unscoped typedef lookup
            td_raw: str | None = None
            for k in range(len(scope), 0, -1):
                cand = "::".join(scope[:k]) + "::" + base_str
                if cand in index.typedefs:
                    td_raw = index.typedefs[cand]
                    break
            if td_raw is None and base_str in index.typedefs:
                td_raw = index.typedefs[base_str]
            if td_raw is not None and td_raw != base_str:
                # Re-parse underlying typedef
                sub = _canonicalize_base_and_suffix(
                    td_raw, scope=scope, index=None, strip_param_name=False, top_level_param=False
                )
                if sub and sub != base_str:
                    # Extract leading const and trailing */& from underlying typedef
                    if sub.startswith("const "):
                        resolved_extra_const = True
                        sub = sub[6:].strip()
                    m_tr = re.search(r"([*&]+)$", sub)
                    if m_tr:
                        resolved_extra_suffix = list(m_tr.group(1)) + resolved_extra_suffix
                        sub = sub[: m_tr.start()].strip()
                    if sub != base_str:
                        base_str = sub
                        continue
        break

    if index is not None and base_str not in _TYPE_KEYWORDS and " " not in base_str:
        base_str = index.resolve_type_name(base_str, scope)

    eff_const = (has_const or resolved_extra_const) and (
        bool(suffix_toks) or bool(resolved_extra_suffix) or not top_level_param
    )
    prefix = ""
    if eff_const:
        prefix += "const "
    if has_vol and (bool(suffix_toks) or not top_level_param):
        prefix += "volatile "

    # Format suffix (preserving inner `* const` if present)
    all_suffix = resolved_extra_suffix + suffix_toks
    suffix_parts: list[str] = []
    for t in all_suffix:
        if t in ("*", "&"):
            suffix_parts.append(t)
        elif t in ("const", "volatile"):
            suffix_parts.append(f" {t}")
    suffix = "".join(suffix_parts)
    return f"{prefix}{base_str}{suffix}".strip()


def normalize_param_list_with_index(
    raw_params: str,
    *,
    scope: tuple[str, ...] = (),
    index: HeaderIndex | None = None,
) -> tuple[str, ...] | None:
    inner = re.sub(r"\s+", " ", raw_params.strip())
    if inner == "" or inner == "void":
        return ()
    out: list[str] = []
    for part in UEC._split_top_level_args(inner):
        norm = _canonicalize_base_and_suffix(
            part, scope=scope, index=index, strip_param_name=True, top_level_param=True
        )
        if norm is None:
            return None
        out.append(norm)
    return tuple(out)


def normalize_return_type_with_index(
    raw_ret: str,
    *,
    scope: tuple[str, ...] = (),
    index: HeaderIndex | None = None,
) -> str | None:
    return _canonicalize_base_and_suffix(
        raw_ret, scope=scope, index=index, strip_param_name=False, top_level_param=False
    )


# ---------------------------------------------------------------------------
# Header indexing (classes, namespaces, members, typedefs, include graph)
# ---------------------------------------------------------------------------

def _compute_include_spelling(rel_path: str) -> tuple[str, bool]:
    """Return ``(include_spelling, is_public)`` for a repo-relative header path."""
    norm = rel_path.replace("\\", "/")
    for prefix, quote, is_pub in HEADER_INDEX_ROOTS:
        pref_slash = prefix.rstrip("/") + "/"
        if norm.startswith(pref_slash):
            sub = norm[len(pref_slash):]
            if quote == "<":
                return f"<{sub}>", is_pub
            return f'"{sub}"', is_pub
    return f'"{norm}"', False


def _allowed_include_prefixes_for_file(file_rel: str) -> tuple[str, ...]:
    """Return header repo-relative prefixes legally includable from *file_rel*."""
    norm = file_rel.replace("\\", "/")
    if norm.startswith("src/kyoshin/") or norm.startswith("include/"):
        return (
            "include/",
            "src/",
            "libs/monolib/include/",
            "libs/nw4r/include/",
            "libs/RVL_SDK/include/",
            "libs/CriWare/include/",
            "libs/PowerPC_EABI_Support/include/",
        )
    if norm.startswith("libs/monolib/"):
        parent_dir = str(Path(norm).parent).replace("\\", "/") + "/"
        return (
            "include/",
            "libs/monolib/include/",
            "libs/nw4r/include/",
            "libs/RVL_SDK/include/",
            "libs/CriWare/include/",
            "libs/PowerPC_EABI_Support/include/",
            parent_dir,
        )
    if norm.startswith("libs/nw4r/"):
        return (
            "include/",
            "libs/nw4r/include/",
            "libs/RVL_SDK/include/",
            "libs/PowerPC_EABI_Support/include/",
        )
    return ("include/",)


def is_header_includable_from(header_rel: str, file_rel: str) -> bool:
    """True if *header_rel* sits on a legal compiler ``-i`` search path for *file_rel*."""
    h_norm = header_rel.replace("\\", "/")
    f_norm = file_rel.replace("\\", "/")
    if Path(h_norm).parent == Path(f_norm).parent:
        return True
    for pref in _allowed_include_prefixes_for_file(f_norm):
        if h_norm.startswith(pref):
            return True
    return False


def _resolve_include_target(
    inc_path: str,
    from_file_rel: str,
    hdr_by_tail: Mapping[str, list[str]],
    all_headers: set[str],
) -> str | None:
    """Resolve an ``#include`` path to a repo-relative header path."""
    norm = inc_path.replace("\\", "/").lstrip("./")
    # 1. Relative to the including file's directory
    rel_cand = str((Path(from_file_rel).parent / norm)).replace("\\", "/")
    # Collapse `..`
    try:
        rel_norm = str(Path(rel_cand).as_posix())
        if ".." in rel_norm:
            parts: list[str] = []
            for p in rel_norm.split("/"):
                if p == ".." and parts:
                    parts.pop()
                elif p and p != ".":
                    parts.append(p)
            rel_norm = "/".join(parts)
    except Exception:
        rel_norm = rel_cand
    if rel_norm in all_headers:
        return rel_norm

    # 2. Search-path prefixes in compiler order
    for pref, _q, _pub in HEADER_INDEX_ROOTS:
        cand = f"{pref.rstrip('/')}/{norm}"
        if cand in all_headers:
            return cand

    # 3. Fallback tail index
    hits = hdr_by_tail.get(norm)
    if hits:
        return hits[0]
    return None


def _parse_member_or_func_statement(stmt: str) -> dict[str, Any] | None:
    """Parse a single C++ function declaration/signature head (before ``;`` or ``{``).

    Returns a dict with ``name``, ``return_raw``, ``params_raw``, ``is_static``,
    ``is_virtual``, ``is_const``, ``is_volatile``, ``is_inline``, ``is_variadic``,
    or ``None`` if not a parseable function declaration.
    """
    s = re.sub(r"\s+", " ", stmt).strip()
    if not s or "(" not in s:
        return None
    if s.startswith(("#", "typedef ", "friend ", "using ", "template ", "return ")):
        return None
    if re.match(r"^(?:class|struct|enum|union|namespace)\b", s):
        return None
    # Strip trailing `= 0` (pure virtual)
    s = re.sub(r"\s*=\s*0\s*$", "", s).strip()
    # Strip initializer list if constructor/inline
    # Find the parameter list `(...)` matching the function name.
    # Handle `operator()` specially!
    op_paren_m = re.search(r"\boperator\s*\(\s*\)\s*\(", s)
    if op_paren_m:
        open_p = op_paren_m.end() - 1
    else:
        # Find the first `(` that isn't inside `__declspec(...)` or `__attribute__((...))`
        scan_s = re.sub(r"__declspec\s*\([^)]*\)", lambda m: " " * len(m.group(0)), s)
        scan_s = re.sub(r"__attribute__\s*\(\([^)]*\)\)", lambda m: " " * len(m.group(0)), scan_s)
        open_p = scan_s.find("(")
        if open_p == -1:
            return None

    # Balance parens from open_p
    depth = 0
    close_p = -1
    for idx in range(open_p, len(s)):
        ch = s[idx]
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                close_p = idx
                break
    if close_p == -1:
        return None

    head = s[:open_p].strip()
    params_raw = s[open_p + 1 : close_p].strip()
    tail = s[close_p + 1 :].strip()

    # Reject function-pointer variable declarations like `void (*cb)(int)`
    if re.search(r"\(\s*\*\s*[A-Za-z_]\w*\s*$", head):
        return None
    # Reject macro invocations like `DECL_WORKTHREAD_CREATE(CDeviceFont)` (single token head)
    # and constructors/destructors (no return type)
    if "~" in head:
        return None

    # Parse qualifiers on tail (`const`, `volatile`, `override`)
    # Reject constructor initializer lists `: mField(...)`
    if tail.startswith(":"):
        return None
    tail_toks = set(re.findall(r"\b[A-Za-z_]\w*\b", tail))
    is_const = "const" in tail_toks
    is_volatile = "volatile" in tail_toks

    # Extract function name from end of head
    # Support `operator[]`, `operator=`, `operator+`, etc.
    op_m = re.search(r"\b(operator\s*(?:\[\s*\]|\(\s*\)|[+\-*/%^&|~!=<>]+|new\s*\[\s*\]|delete\s*\[\s*\]|new|delete))\s*$", head)
    if op_m:
        fn_name = re.sub(r"\s+", "", op_m.group(1))
        if fn_name in ("operatornew", "operatordelete", "operatornew[]", "operatordelete[]"):
            fn_name = fn_name.replace("operator", "operator ")
        prefix = head[: op_m.start()].strip()
    else:
        nm_m = re.search(r"(?<!::)([A-Za-z_]\w*)\s*$", head)
        if not nm_m:
            return None
        fn_name = nm_m.group(1)
        if fn_name in _NON_TYPE_WORDS:
            return None
        prefix = head[: nm_m.start()].strip()

    if not prefix:
        # Constructor or macro invocation without return type
        return None

    # Extract storage/function specifiers from prefix
    is_static = bool(re.search(r"\bstatic\b", prefix))
    is_virtual = bool(re.search(r"\bvirtual\b", prefix))
    is_inline = bool(re.search(r"\b(?:inline|__inline)\b", prefix))
    if re.search(r'\bextern\s+"C"', prefix):
        return None

    # Clean specifiers to isolate return type
    ret_raw = re.sub(
        r"\b(?:static|virtual|inline|__inline|explicit|extern|friend)\b",
        " ",
        prefix,
    )
    ret_raw = re.sub(r"__declspec\s*\([^)]*\)", " ", ret_raw)
    ret_raw = re.sub(r"__attribute__\s*\(\([^)]*\)\)", " ", ret_raw)
    ret_raw = re.sub(r"\s+", " ", ret_raw).strip()
    if not ret_raw:
        return None
    # Reject control flow or macros masquerading as decls
    first_ret = ret_raw.split()[0]
    if first_ret in _NON_TYPE_WORDS:
        return None

    is_variadic = "..." in params_raw
    return {
        "name": fn_name,
        "return_raw": ret_raw,
        "params_raw": params_raw,
        "is_static": is_static,
        "is_virtual": is_virtual,
        "is_const": is_const,
        "is_volatile": is_volatile,
        "is_inline": is_inline,
        "is_variadic": is_variadic,
    }


def _scan_header_file(rel_path: str, raw_text: str, index: HeaderIndex) -> None:
    """Parse one header file into *index* (classes, namespaces, members, typedefs, globals)."""
    include_spelling, is_public = _compute_include_spelling(rel_path)
    index.header_include_spelling[rel_path] = (include_spelling, is_public)

    clean = UEC.strip_comments_keep_strings(raw_text)

    # First pass: collect `typedef struct _Tag { ... } Alias;`
    for m in _TYPEDEF_STRUCT_RE.finditer(clean):
        tag, alias = m.group(1), m.group(2)
        if alias != tag:
            index.typedefs.setdefault(alias, tag)
            index.header_typedefs[rel_path][alias] = tag

    # Brace-aware line/statement scanner tracking namespace / class / struct / extern "C" scopes
    # Scope frame: (kind, name, brace_depth_of_body, access)
    # kind in {"namespace", "class", "struct", "extern_c", "other"}
    scope_stack: list[list[Any]] = []
    brace_depth = 0
    in_template_header = False

    # Collect logical statements at class/namespace body depth
    n = len(clean)
    i = 0
    stmt_buf: list[str] = []
    stmt_start_line = 1
    cur_line = 1

    def _current_scope_names() -> tuple[str, ...]:
        return tuple(f[1] for f in scope_stack if f[0] in ("namespace", "class", "struct") and f[1])

    def _current_frame() -> list[Any] | None:
        return scope_stack[-1] if scope_stack else None

    def _in_extern_c() -> bool:
        return any(f[0] == "extern_c" for f in scope_stack)

    def _flush_stmt(ended_with_brace: bool, stmt_line: int) -> None:
        nonlocal in_template_header
        stmt = "".join(stmt_buf).strip()
        stmt_buf.clear()
        if not stmt:
            return
        # Strip leading preprocessor lines if any crept in
        lines_s = [ln for ln in stmt.splitlines() if not ln.lstrip().startswith("#")]
        stmt = "\n".join(lines_s).strip()
        if not stmt:
            return
        # Strip leading access specifiers (`public: ...`)
        while True:
            am = _ACCESS_LABEL_RE.match(stmt)
            if not am:
                break
            fr = _current_frame()
            if fr is not None and fr[0] in ("class", "struct"):
                fr[3] = am.group(1)
            stmt = stmt[am.end():].strip()
        if not stmt:
            return

        if re.match(r"^template\s*<", stmt):
            in_template_header = True
            # Strip the template<...> prefix to inspect what follows
            ang = 0
            pos_t = stmt.find("<")
            end_t = -1
            for k in range(pos_t, len(stmt)):
                if stmt[k] == "<":
                    ang += 1
                elif stmt[k] == ">":
                    ang -= 1
                    if ang == 0:
                        end_t = k
                        break
            if end_t != -1:
                stmt = stmt[end_t + 1:].strip()
            if not stmt:
                return

        fr = _current_frame()
        scope = _current_scope_names()

        # Check typedef at namespace/class/global scope
        if not ended_with_brace and stmt.startswith("typedef "):
            m_td = _TYPEDEF_SIMPLE_RE.match(stmt + ";")
            if m_td:
                under, alias = m_td.group(1).strip(), m_td.group(2).strip()
                qual_alias = "::".join(scope + (alias,)) if scope else alias
                index.typedefs.setdefault(qual_alias, under)
                if not scope:
                    index.typedefs.setdefault(alias, under)
                index.header_typedefs[rel_path][qual_alias] = re.sub(r"\s+", " ", under)
            in_template_header = False
            return

        # Friend declarations inside class
        if not ended_with_brace and fr is not None and fr[0] in ("class", "struct"):
            m_fr = _FRIEND_CLASS_RE.match(stmt + ";")
            if m_fr:
                ci = index.classes.get("::".join(scope))
                if ci is not None:
                    ci.friends.add(m_fr.group(1).lstrip(":"))
                in_template_header = False
                return

        # Skip templates for concrete member indexing
        if in_template_header:
            in_template_header = False
            return

        # Record global/extern declarations for hub-conflict checking
        if not ended_with_brace and fr is None:
            m_ext = re.match(r'^(?:extern\s+"C"\s+|extern\s+)(.+?)\b([A-Za-z_]\w*)\s*(?:\(|;|\[)', stmt)
            if m_ext and not _PREMANGLED_RE.fullmatch(m_ext.group(2)):
                index.header_global_decls[rel_path][m_ext.group(2)] = re.sub(r"\s+", " ", stmt)

        # Parse class/struct members (at immediate class depth)
        if fr is not None and fr[0] in ("class", "struct") and brace_depth == fr[2]:
            if "(" in stmt:
                parsed = _parse_member_or_func_statement(stmt)
                if parsed is not None:
                    index.members[(scope, parsed["name"])].append(
                        HeaderMember(
                            header_path=rel_path,
                            include_spelling=include_spelling,
                            is_public_header=is_public,
                            scope=scope,
                            owner_kind=fr[0],
                            name=parsed["name"],
                            access=fr[3],
                            is_static=parsed["is_static"],
                            is_virtual=parsed["is_virtual"],
                            is_const=parsed["is_const"],
                            is_volatile=parsed["is_volatile"],
                            is_inline=parsed["is_inline"] or ended_with_brace,
                            return_raw=parsed["return_raw"],
                            return_canon=None,  # resolved in post-pass once all typedefs loaded
                            params_raw=parsed["params_raw"],
                            params_canon=None,
                            is_variadic=parsed["is_variadic"],
                            line=stmt_line,
                        )
                    )
            elif not ended_with_brace:
                # Field declaration: `Type fieldName;` or `Type fieldName[N];`
                cleaned_f = re.sub(r"\s*=\s*[^;]+$", "", stmt).strip()
                m_fld = re.match(r"^(.+?)\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*$", cleaned_f)
                if m_fld:
                    f_ty, f_nm = m_fld.group(1).strip(), m_fld.group(2)
                    if f_nm not in _NON_TYPE_WORDS and not f_ty.startswith(("using ", "friend ", "static ")):
                        ci = index.classes.get("::".join(scope))
                        if ci is not None:
                            ci.fields.setdefault(f_nm, f_ty)
            return

        # Parse namespace-scope free functions (non-extern "C")
        if (
            fr is not None
            and fr[0] == "namespace"
            and brace_depth == fr[2]
            and not _in_extern_c()
            and "(" in stmt
        ):
            parsed = _parse_member_or_func_statement(stmt)
            if parsed is not None:
                index.members[(scope, parsed["name"])].append(
                    HeaderMember(
                        header_path=rel_path,
                        include_spelling=include_spelling,
                        is_public_header=is_public,
                        scope=scope,
                        owner_kind="namespace",
                        name=parsed["name"],
                        access="public",
                        is_static=True,  # called as ns::fn(args), no `this`
                        is_virtual=False,
                        is_const=False,
                        is_volatile=False,
                        is_inline=parsed["is_inline"] or ended_with_brace,
                        return_raw=parsed["return_raw"],
                        return_canon=None,
                        params_raw=parsed["params_raw"],
                        params_canon=None,
                        is_variadic=parsed["is_variadic"],
                        line=stmt_line,
                    )
                )

    while i < n:
        ch = clean[i]
        if ch == "\n":
            cur_line += 1
            stmt_buf.append(ch)
            i += 1
            continue

        # Skip preprocessor directive lines cleanly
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

        # Only record statements when at top-level or immediate namespace/class depth
        fr = _current_frame()
        at_decl_level = (fr is None and brace_depth == 0) or (
            fr is not None and fr[0] in ("namespace", "class", "struct") and brace_depth == fr[2]
        )

        if ch == "{":
            if at_decl_level:
                raw_head = "".join(stmt_buf).strip()
                # Strip leading access specifiers (`public: class Inner {`)
                while True:
                    am = _ACCESS_LABEL_RE.match(raw_head)
                    if not am:
                        break
                    if fr is not None and fr[0] in ("class", "struct"):
                        fr[3] = am.group(1)
                    raw_head = raw_head[am.end():].strip()

                # Check if opening extern "C" {
                if re.search(r'\bextern\s+"C"\s*$', raw_head):
                    brace_depth += 1
                    scope_stack.append(["extern_c", "", brace_depth, "public"])
                    stmt_buf.clear()
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check if opening namespace X {
                m_ns = _NS_HEAD_RE.search(raw_head + "{")
                if m_ns and not re.search(r"\b(class|struct|enum|union)\b", raw_head):
                    brace_depth += 1
                    scope_stack.append(["namespace", m_ns.group(1), brace_depth, "public"])
                    stmt_buf.clear()
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check if opening class/struct Name [: bases] {
                is_tpl = bool(re.match(r"^template\s*<", raw_head)) or in_template_header
                m_cls = _CLASS_HEAD_RE.search(raw_head + "{")
                if m_cls and not raw_head.startswith("typedef "):
                    ckind, cname, bases_raw = m_cls.group(1), m_cls.group(2), m_cls.group(3)
                    brace_depth += 1
                    default_acc = "public" if ckind == "struct" else "private"
                    if is_tpl:
                        scope_stack.append(["other", cname, brace_depth, default_acc])
                        in_template_header = False
                    else:
                        parent_scope = _current_scope_names()
                        new_scope = parent_scope + (cname,)
                        qual_name = "::".join(new_scope)
                        index.header_defined_types[rel_path].add(qual_name)
                        index.short_to_qual_types[cname].add(qual_name)
                        ci = index.classes.get(qual_name)
                        if ci is None:
                            ci = ClassInfo(qual_name=qual_name, scope=new_scope, header_path=rel_path)
                            index.classes[qual_name] = ci
                        if bases_raw:
                            for bpart in UEC._split_top_level_args(bases_raw):
                                bm = re.match(
                                    r"^\s*(?:(public|protected|private)\s+)?(?:virtual\s+)?([A-Za-z_:][\w:<>]*)",
                                    bpart.strip(),
                                )
                                if bm:
                                    bacc = bm.group(1) or ("public" if ckind == "struct" else "private")
                                    braw = bm.group(2).lstrip(":")
                                    ci.bases.append((bacc, braw))
                        scope_stack.append([ckind, cname, brace_depth, default_acc])
                    stmt_buf.clear()
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Check if opening enum Name { ... }
                m_enum = re.search(r"\benum\s+([A-Za-z_]\w*)\s*$", raw_head)
                if m_enum:
                    ename = m_enum.group(1)
                    parent_scope = _current_scope_names()
                    qual_e = "::".join(parent_scope + (ename,))
                    index.header_defined_types[rel_path].add(qual_e)
                    index.short_to_qual_types[ename].add(qual_e)
                    brace_depth += 1
                    scope_stack.append(["other", ename, brace_depth, "public"])
                    stmt_buf.clear()
                    stmt_start_line = cur_line
                    i += 1
                    continue

                # Otherwise it's a function body `{ ... }`! Flush its signature head first.
                _flush_stmt(ended_with_brace=True, stmt_line=stmt_start_line)
                brace_depth += 1
                scope_stack.append(["other", "", brace_depth, "public"])
                stmt_start_line = cur_line
                i += 1
                continue

            brace_depth += 1
            i += 1
            continue

        if ch == "}":
            if at_decl_level:
                stmt_buf.clear()
            if scope_stack and scope_stack[-1][2] == brace_depth:
                scope_stack.pop()
            brace_depth = max(0, brace_depth - 1)
            stmt_start_line = cur_line
            i += 1
            continue

        if ch == ";" and at_decl_level:
            _flush_stmt(ended_with_brace=False, stmt_line=stmt_start_line)
            stmt_start_line = cur_line
            i += 1
            continue

        if at_decl_level:
            if not stmt_buf and ch.isspace():
                i += 1
                continue
            if not stmt_buf:
                stmt_start_line = cur_line
            stmt_buf.append(ch)
        i += 1


def build_header_index(root: Path) -> HeaderIndex:
    """Index all project headers under *root* (members, classes, typedefs, include graph)."""
    index = HeaderIndex(root=root)

    # 1. Discover all header files
    all_headers: set[str] = set()
    raw_by_header: dict[str, str] = {}
    for prefix, _quote, _pub in HEADER_INDEX_ROOTS:
        base = root / prefix
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name:
                continue
            if p.suffix.lower() not in UEC.HEADER_SUFFIXES:
                continue
            rel = str(p.relative_to(root)).replace("\\", "/")
            if rel in all_headers:
                continue
            all_headers.add(rel)
            parts = Path(rel).parts
            for k in range(len(parts)):
                index.hdr_by_tail["/".join(parts[k:])].append(rel)
            try:
                raw_by_header[rel] = p.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue

    # 2. Build header include graph and scan each header
    for rel, raw in raw_by_header.items():
        resolved_incs: list[str] = []
        for _q, inc in _INCLUDE_RE.findall(raw):
            tgt = _resolve_include_target(inc, rel, index.hdr_by_tail, all_headers)
            if tgt is not None:
                resolved_incs.append(tgt)
        index.header_includes[rel] = resolved_incs
        _scan_header_file(rel, raw, index)

    # 3. Resolve base-class names into qualified names
    for ci in index.classes.values():
        resolved_bases: list[tuple[str, str]] = []
        parent_scope = ci.scope[:-1]
        for bacc, braw in ci.bases:
            resolved_bases.append((bacc, index.resolve_type_name(braw, parent_scope)))
        ci.bases = resolved_bases

    # 4. Normalize all member return/parameter types now that all typedefs & classes are indexed
    for mlist in index.members.values():
        for mem in mlist:
            mem.return_canon = normalize_return_type_with_index(
                mem.return_raw, scope=mem.scope, index=index
            )
            mem.params_canon = normalize_param_list_with_index(
                mem.params_raw, scope=mem.scope, index=index
            )

    # 5. Propagate `virtual` from base classes to overriding derived methods
    virtual_sigs: dict[tuple[str, str], set[tuple[tuple[str, ...] | None, bool]]] = (
        collections.defaultdict(set)
    )
    for (scope, mname), mlist in index.members.items():
        qcls = "::".join(scope)
        for mem in mlist:
            if mem.is_virtual:
                virtual_sigs[(qcls, mname)].add((mem.params_canon, mem.is_const))

    # Fixed-point propagation down inheritance hierarchy
    changed = True
    while changed:
        changed = False
        for (scope, mname), mlist in index.members.items():
            qcls = "::".join(scope)
            ci = index.classes.get(qcls)
            if ci is None or not ci.bases:
                continue
            for mem in mlist:
                if mem.is_static or mem.is_virtual:
                    continue
                sig_key = (mem.params_canon, mem.is_const)
                # Check all ancestor classes
                visited_b: set[str] = set()
                q_b = collections.deque(b for _a, b in ci.bases)
                found_virt = False
                while q_b:
                    bcls = q_b.popleft()
                    if bcls in visited_b:
                        continue
                    visited_b.add(bcls)
                    if sig_key in virtual_sigs.get((bcls, mname), ()):
                        found_virt = True
                        break
                    bci = index.classes.get(bcls)
                    if bci is not None:
                        for _a2, b2 in bci.bases:
                            q_b.append(b2)
                if found_virt:
                    mem.is_virtual = True
                    virtual_sigs[(qcls, mname)].add(sig_key)
                    changed = True

    return index


# ---------------------------------------------------------------------------
# TU scanner: declarations, occurrences, enclosing context, receiver typing
# ---------------------------------------------------------------------------

def _line_of_offset(text: str, pos: int) -> int:
    return text.count("\n", 0, pos) + 1


def _find_balanced_call_args(
    masked: str, open_paren: int
) -> tuple[int, list[tuple[int, int]]] | None:
    """Starting at ``masked[open_paren] == '('``, return ``(close_paren, arg_spans)``."""
    n = len(masked)
    if open_paren >= n or masked[open_paren] != "(":
        return None
    depth = 0
    arg_start = open_paren + 1
    spans: list[tuple[int, int]] = []
    for i in range(open_paren, n):
        ch = masked[i]
        if ch in "([{":
            depth += 1
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                if ch != ")":
                    return None
                seg = masked[arg_start:i]
                if seg.strip() or spans:
                    s0 = arg_start + len(seg) - len(seg.lstrip())
                    s1 = i - (len(seg) - len(seg.rstrip()))
                    spans.append((s0, s1))
                return i, spans
        elif ch == "," and depth == 1:
            seg = masked[arg_start:i]
            s0 = arg_start + len(seg) - len(seg.lstrip())
            s1 = i - (len(seg) - len(seg.rstrip()))
            spans.append((s0, s1))
            arg_start = i + 1
    return None


def _find_enclosing_functions(clean_text: str) -> list[tuple[int, int, str | None, tuple[str, ...], bool, str]]:
    """Return ``[(body_open, body_close, enclosing_class, enclosing_ns, is_const, header_text), ...]``."""
    results: list[tuple[int, int, str | None, tuple[str, ...], bool, str]] = []
    # Scan top-level and namespace-level function definitions `Ret [Cls::]fn(params) [const] { ... }`
    n = len(clean_text)
    depth = 0
    ns_stack: list[tuple[int, str]] = []
    i = 0
    while i < n:
        ch = clean_text[i]
        if ch == "{":
            # Look backward for namespace or function header
            prev_stmt_start = max(
                clean_text.rfind(";", 0, i),
                clean_text.rfind("}", 0, i),
                clean_text.rfind("{", 0, i),
            ) + 1
            head = clean_text[prev_stmt_start:i].strip()
            # Remove leading preprocessor lines from head
            head_lines = [ln for ln in head.splitlines() if not ln.lstrip().startswith("#")]
            head = "\n".join(head_lines).strip()

            m_ns = _NS_HEAD_RE.search(head + "{")
            if m_ns and not re.search(r"\b(class|struct|enum|union)\b", head) and "(" not in head:
                ns_stack.append((depth, m_ns.group(1)))
                depth += 1
                i += 1
                continue

            if "(" in head and not re.match(r"^(?:if|for|while|switch|catch|extern)\b", head):
                # Match closing brace of this function body
                bdepth = 1
                j = i + 1
                while j < n and bdepth > 0:
                    if clean_text[j] == "{":
                        bdepth += 1
                    elif clean_text[j] == "}":
                        bdepth -= 1
                    j += 1
                body_close = j - 1
                cur_ns = tuple(x[1] for x in ns_stack)
                # Determine enclosing class from `Cls::method(...)`
                m_cls = re.search(r"([A-Za-z_][\w:]*)::[~A-Za-z_]\w*\s*\(", head)
                encl_cls: str | None = None
                if m_cls:
                    cname = m_cls.group(1).lstrip(":")
                    if cur_ns and "::" not in cname:
                        encl_cls = "::".join(cur_ns) + "::" + cname
                    else:
                        encl_cls = cname
                # Check const qualifier after last `)` before `{` (or `:` ctor init)
                last_rp = head.rfind(")")
                tail = head[last_rp + 1:] if last_rp != -1 else ""
                is_const = bool(re.search(r"\bconst\b", tail.split(":", 1)[0]))
                results.append((i, body_close, encl_cls, cur_ns, is_const, head))
                i = body_close + 1
                continue

            depth += 1
            i += 1
            continue
        elif ch == "}":
            depth = max(0, depth - 1)
            while ns_stack and depth <= ns_stack[-1][0]:
                ns_stack.pop()
            i += 1
            continue
        i += 1
    return results


def _find_premangled_decls_in_file(
    raw_text: str,
    rel_path: str,
    target_syms: set[str],
    index: HeaderIndex,
) -> dict[str, list[DeclRecord]]:
    """Find all forward/extern declarations of *target_syms* in one file."""
    out: dict[str, list[DeclRecord]] = collections.defaultdict(list)
    if not target_syms:
        return out
    clean_text = UEC.strip_comments_keep_strings(raw_text)
    clean_lines = clean_text.split("\n")
    blocks = UEC.find_extern_c_blocks(clean_lines)
    n = len(clean_lines)

    decl_re = re.compile(
        r"(?:^|[;{])[ \t]*"
        r"((?:extern\s+\"C\"\s+|extern\s+|static\s+|inline\s+|__inline\s+|"
        r"__declspec\s*\([^)]*\)\s+|const\s+|volatile\s+|unsigned\s+|signed\s+|"
        r"struct\s+|class\s+|enum\s+)*"
        r"[A-Za-z_:][\w:<>]*(?:\s*[*&])*)"
        r"\s*(?:([*&])\s*)?(?<!::)([A-Za-z_]\w*)\s*\("
    )
    bare_sym_line_re = re.compile(r"^[ \t]*([A-Za-z_]\w*)\s*\(")

    for i, line in enumerate(clean_lines):
        if "(" not in line:
            continue
        hits = set(_IDENT_RE.findall(line)) & target_syms
        if not hits:
            continue
        blk = UEC._block_for_line(blocks, i)
        is_inline_extc = bool(UEC._EXTC_INLINE_RE.search(line))
        is_standalone_prev = i > 0 and clean_lines[i - 1].strip() == 'extern "C"'

        matched_any = False
        for m in decl_re.finditer(line):
            sym = m.group(3)
            if sym not in hits:
                continue
            ret_part = m.group(1)
            if m.group(2):
                ret_part = ret_part + m.group(2)
            first_tok = ret_part.strip().split()[0] if ret_part.strip() else ""
            if first_tok in _NON_TYPE_WORDS and first_tok not in ("extern", "static", "inline", "__inline"):
                continue
            open_col = m.end() - 1
            parsed = UEC._extract_balanced_parens(clean_lines, i, open_col)
            if parsed is None:
                continue
            inner_params, end_paren_ln, end_paren_col = parsed
            # Confirm `;` before `{`
            semi_ln = None
            for j in range(end_paren_ln, min(end_paren_ln + 4, n)):
                tail = clean_lines[j][end_paren_col + 1:] if j == end_paren_ln else clean_lines[j]
                semi = tail.find(";")
                br = tail.find("{")
                if semi != -1 and (br == -1 or semi < br):
                    semi_ln = j
                    break
                if br != -1:
                    break
            if semi_ln is None:
                continue
            matched_any = True
            if blk is not None:
                style = "block"
            elif is_inline_extc:
                style = "inline"
            elif is_standalone_prev:
                style = "standalone"
            elif re.search(r"\bextern\b", ret_part):
                style = "plain_extern"
            else:
                style = "plain"

            ret_clean = re.sub(r'\bextern\s+"C"(?!\w)|\bextern\b|\bstatic\b|\binline\b|\b__inline\b', " ", ret_part)
            ret_clean = re.sub(r"__declspec\s*\([^)]*\)", " ", ret_clean)
            ret_clean = re.sub(r"\s+", " ", ret_clean).strip()

            multi_stmt = (
                line.count(";") > 1
                or (semi_ln > i and clean_lines[semi_ln].count(";") > 1)
                or m.start() > 0
            )
            out[sym].append(
                DeclRecord(
                    path=rel_path,
                    symbol=sym,
                    start_line=i + 1,
                    end_line=semi_ln + 1,
                    style=style,
                    return_raw=ret_clean,
                    return_canon=normalize_return_type_with_index(ret_clean, index=index),
                    params_raw=re.sub(r"\s+", " ", inner_params.strip()),
                    params_canon=normalize_param_list_with_index(inner_params, index=index),
                    multi_stmt_line=multi_stmt,
                    block_open_line=blk.open_line if blk is not None else None,
                    block_close_line=blk.close_line if blk is not None else None,
                    has_pp_in_block=blk.has_preprocessor if blk is not None else False,
                )
            )

        # Handle 2-line declarations where `extern "C" <Ret>` sits on line i-1 and `<sym>(` starts line i
        if not matched_any and i > 0:
            mb = bare_sym_line_re.match(line)
            if mb and mb.group(1) in hits:
                sym = mb.group(1)
                prev_ln = clean_lines[i - 1].strip()
                if (
                    prev_ln
                    and not prev_ln.startswith("#")
                    and not prev_ln.endswith((";", "{", "}", ":", ","))
                    and "(" not in prev_ln
                    and prev_ln != 'extern "C"'
                ):
                    open_col = mb.end() - 1
                    parsed = UEC._extract_balanced_parens(clean_lines, i, open_col)
                    if parsed is not None:
                        inner_params, end_paren_ln, end_paren_col = parsed
                        semi_ln = None
                        for j in range(end_paren_ln, min(end_paren_ln + 4, n)):
                            tail = clean_lines[j][end_paren_col + 1:] if j == end_paren_ln else clean_lines[j]
                            semi = tail.find(";")
                            br = tail.find("{")
                            if semi != -1 and (br == -1 or semi < br):
                                semi_ln = j
                                break
                            if br != -1:
                                break
                        if semi_ln is not None:
                            has_extc_prev = bool(UEC._EXTC_INLINE_RE.search(prev_ln))
                            is_st_prev2 = i >= 2 and clean_lines[i - 2].strip() == 'extern "C"'
                            if blk is not None:
                                style = "block"
                            elif has_extc_prev:
                                style = "inline"
                            elif is_st_prev2:
                                style = "standalone"
                            elif re.search(r"\bextern\b", prev_ln):
                                style = "plain_extern"
                            else:
                                style = "plain"
                            ret_clean = re.sub(
                                r'\bextern\s+"C"(?!\w)|\bextern\b|\bstatic\b|\binline\b|\b__inline\b',
                                " ",
                                prev_ln,
                            )
                            ret_clean = re.sub(r"__declspec\s*\([^)]*\)", " ", ret_clean)
                            ret_clean = re.sub(r"\s+", " ", ret_clean).strip()
                            if ret_clean and ret_clean.split()[0] not in _NON_TYPE_WORDS:
                                out[sym].append(
                                    DeclRecord(
                                        path=rel_path,
                                        symbol=sym,
                                        start_line=i,  # includes prev_ln (1-based)
                                        end_line=semi_ln + 1,
                                        style=style,
                                        return_raw=ret_clean,
                                        return_canon=normalize_return_type_with_index(ret_clean, index=index),
                                        params_raw=re.sub(r"\s+", " ", inner_params.strip()),
                                        params_canon=normalize_param_list_with_index(inner_params, index=index),
                                        multi_stmt_line=clean_lines[semi_ln].count(";") > 1,
                                        block_open_line=blk.open_line if blk is not None else None,
                                        block_close_line=blk.close_line if blk is not None else None,
                                        has_pp_in_block=blk.has_preprocessor if blk is not None else False,
                                    )
                                )
    return out


def scan_file_occurrences(
    raw_text: str,
    rel_path: str,
    index: HeaderIndex,
) -> tuple[dict[str, list[Occurrence]], dict[str, list[DeclRecord]]]:
    """Scan *raw_text* for every premangled identifier occurrence and declaration."""
    masked = UEC.mask_comments_and_strings(raw_text)
    clean = UEC.strip_comments_keep_strings(raw_text)

    found_syms = {m.group(0) for m in _PREMANGLED_RE.finditer(masked)}
    if not found_syms:
        return {}, {}

    decls_by_sym = _find_premangled_decls_in_file(raw_text, rel_path, found_syms, index)
    decl_line_ranges: dict[str, list[tuple[int, int]]] = {
        s: [(d.start_line, d.end_line) for d in dlist] for s, dlist in decls_by_sym.items()
    }
    enclosing_fns = _find_enclosing_functions(clean)

    def _find_enclosing(pos: int) -> tuple[str | None, tuple[str, ...], bool, int, str]:
        for bopen, bclose, ecls, ens, econst, head in enclosing_fns:
            if bopen <= pos <= bclose:
                return ecls, ens, econst, bopen, head
        return None, (), False, 0, ""

    occ_by_sym: dict[str, list[Occurrence]] = collections.defaultdict(list)
    raw_lines = raw_text.splitlines()

    for m in _PREMANGLED_RE.finditer(masked):
        sym = m.group(0)
        start, end = m.start(), m.end()
        line = _line_of_offset(masked, start)
        snippet = raw_lines[line - 1].strip() if 0 <= line - 1 < len(raw_lines) else ""

        # Check if inside a known declaration line span
        in_decl = any(s_ln <= line <= e_ln for s_ln, e_ln in decl_line_ranges.get(sym, ()))
        if in_decl:
            occ_by_sym[sym].append(
                Occurrence(symbol=sym, kind="decl", start=start, end=end, line=line, snippet=snippet)
            )
            continue

        # Check preprocessor line (`#define`, etc.)
        line_start = masked.rfind("\n", 0, start) + 1
        if masked[line_start:start].lstrip().startswith("#"):
            occ_by_sym[sym].append(
                Occurrence(symbol=sym, kind="other", start=start, end=end, line=line, snippet=snippet)
            )
            continue

        # Check preceding non-space token
        j = start - 1
        while j >= 0 and masked[j].isspace():
            j -= 1
        prev_ch = masked[j] if j >= 0 else ""
        prev2 = masked[max(0, j - 1) : j + 1] if j >= 0 else ""

        # Skip member access `.sym`, `->sym`, `::sym`
        if prev_ch == "." or prev2 in ("->", "::"):
            occ_by_sym[sym].append(
                Occurrence(symbol=sym, kind="other", start=start, end=end, line=line, snippet=snippet)
            )
            continue

        # Check following non-space char
        k = end
        while k < len(masked) and masked[k].isspace():
            k += 1
        next_ch = masked[k] if k < len(masked) else ""

        ecls, ens, econst, ef_start, ef_head = _find_enclosing(start)

        if next_ch == "(":
            parsed = _find_balanced_call_args(masked, k)
            if parsed is None:
                occ_by_sym[sym].append(
                    Occurrence(symbol=sym, kind="other", start=start, end=end, line=line, snippet=snippet)
                )
                continue
            close_p, arg_spans = parsed
            # Check if this is a function DEFINITION (`sym(...) {`) or uncaptured DECL
            after_p = close_p + 1
            while after_p < len(masked) and masked[after_p].isspace():
                after_p += 1
            after_ch = masked[after_p] if after_p < len(masked) else ""
            # If preceded by a type name/pointer at file/block scope and followed by `{`, it's a def!
            prefix_on_line = masked[line_start:start].strip()
            looks_like_def_head = (
                ef_start == 0
                and after_ch == "{"
                and bool(prefix_on_line)
                and not prefix_on_line.endswith(("=", "(", ",", "return", "?", ":", "&&", "||"))
            )
            if looks_like_def_head:
                occ_by_sym[sym].append(
                    Occurrence(symbol=sym, kind="def", start=start, end=end, line=line, snippet=snippet)
                )
                continue
            args_raw = [raw_text[a0:a1].strip() for a0, a1 in arg_spans]
            occ_by_sym[sym].append(
                Occurrence(
                    symbol=sym,
                    kind="call",
                    start=start,
                    end=end,
                    line=line,
                    call_close_paren=close_p,
                    arg_spans=arg_spans,
                    args_raw=args_raw,
                    enclosing_class=ecls,
                    enclosing_namespace=ens,
                    enclosing_const=econst,
                    enclosing_func_start=ef_start,
                    enclosing_func_header=ef_head,
                    snippet=snippet,
                )
            )
            continue

        # Not followed by `(`: check if data declaration (`extern T sym;` / `T sym[...]`)
        stmt_prev = max(masked.rfind(";", 0, start), masked.rfind("{", 0, start), masked.rfind("}", 0, start)) + 1
        before_in_stmt = masked[stmt_prev:start].strip()
        if ef_start == 0 and re.match(r"^(?:extern\b|static\b|const\b)", before_in_stmt) and "=" not in before_in_stmt:
            occ_by_sym[sym].append(
                Occurrence(symbol=sym, kind="data_decl", start=start, end=end, line=line, snippet=snippet)
            )
            continue

        # Otherwise: address-of (`&sym`) or bare function reference (`sym` in table/assignment/call arg)
        has_amp = prev_ch == "&" and (j == 0 or masked[j - 1] != "&")
        occ_by_sym[sym].append(
            Occurrence(
                symbol=sym,
                kind="addr_of",
                start=start,
                end=end,
                line=line,
                has_leading_amp=has_amp,
                amp_start=j if has_amp else None,
                enclosing_class=ecls,
                enclosing_namespace=ens,
                enclosing_const=econst,
                enclosing_func_start=ef_start,
                enclosing_func_header=ef_head,
                snippet=snippet,
            )
        )

    return dict(occ_by_sym), decls_by_sym


# ---------------------------------------------------------------------------
# Receiver expression static type inference
# ---------------------------------------------------------------------------

def _extract_var_decls_from_text(text: str, index: HeaderIndex, scope: tuple[str, ...] = ()) -> dict[str, str]:
    """Extract ``{var_name: canonical_type}`` from parameter lists and local declarations."""
    env: dict[str, str] = {}
    # Match declarations like `const CFoo* p = ...;` or `CFoo obj;` or `CFoo& r = ...;`
    decl_re = re.compile(
        r"(?:^|[;{,(\n])[ \t]*"
        r"((?:const\s+|volatile\s+|static\s+|register\s+|struct\s+|class\s+)*"
        r"[A-Za-z_:][\w:<>]*(?:\s*(?:const\s+)?[*&])*)\s+"
        r"([A-Za-z_]\w*)\s*(?=[=,;)\[])"
    )
    for m in decl_re.finditer(text):
        raw_ty = m.group(1).strip()
        vname = m.group(2)
        first = raw_ty.split()[0]
        if first in _NON_TYPE_WORDS or vname in _NON_TYPE_WORDS:
            continue
        canon = _canonicalize_base_and_suffix(
            raw_ty, scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
        if canon:
            env[vname] = canon
    return env


def _strip_outer_parens(expr: str) -> str:
    s = expr.strip()
    while s.startswith("(") and s.endswith(")"):
        depth = 0
        matched = True
        for i, ch in enumerate(s):
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0 and i < len(s) - 1:
                    matched = False
                    break
        if matched:
            s = s[1:-1].strip()
        else:
            break
    return s


def infer_receiver_type(
    expr: str,
    *,
    occ: Occurrence,
    raw_text: str,
    file_env: Mapping[str, str],
    index: HeaderIndex,
) -> tuple[str | None, bool]:
    """Infer ``(pointee_qual_type, is_const_pointee)`` for pointer expression *expr*.

    Returns ``(None, False)`` if the static type cannot be determined reliably.
    """
    s = _strip_outer_parens(expr)
    if not s:
        return None, False

    scope: tuple[str, ...] = occ.enclosing_namespace
    if occ.enclosing_class:
        scope = tuple(occ.enclosing_class.split("::"))

    # 1. `this`
    if s == "this":
        if occ.enclosing_class:
            return index.resolve_type_name(occ.enclosing_class, scope), occ.enclosing_const
        return None, False

    # 2. C++ cast: static_cast<T*>(...) / reinterpret_cast<T*>(...) / const_cast<T*>(...)
    m_cpp_cast = re.match(r"^(?:static_cast|reinterpret_cast|const_cast|dynamic_cast)\s*<\s*([^>]+?)\s*>\s*\(", s)
    if m_cpp_cast:
        cty = _canonicalize_base_and_suffix(
            m_cpp_cast.group(1), scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
        return _unwrap_pointer_type(cty)

    # 3. C-style cast: `(const T*)expr`
    m_c_cast = re.match(r"^\(\s*((?:const\s+|volatile\s+|struct\s+|class\s+)*[A-Za-z_:][\w:<>]*\s*\*+)\s*\)", s)
    if m_c_cast:
        cty = _canonicalize_base_and_suffix(
            m_c_cast.group(1), scope=scope, index=index, strip_param_name=False, top_level_param=False
        )
        return _unwrap_pointer_type(cty)

    # Build local + param environment for enclosing function
    local_env: dict[str, str] = dict(file_env)
    if occ.enclosing_func_header:
        p_start = occ.enclosing_func_header.find("(")
        p_end = occ.enclosing_func_header.rfind(")")
        if p_start != -1 and p_end > p_start:
            local_env.update(
                _extract_var_decls_from_text(
                    occ.enclosing_func_header[p_start : p_end + 1], index, scope
                )
            )
    if occ.enclosing_func_start > 0 and occ.start > occ.enclosing_func_start:
        body_prefix = UEC.mask_comments_and_strings(raw_text[occ.enclosing_func_start : occ.start])
        local_env.update(_extract_var_decls_from_text(body_prefix, index, scope))

    # 4. Address-of `&inner`
    if s.startswith("&"):
        inner_ty = _infer_value_type(s[1:].strip(), occ=occ, env=local_env, scope=scope, index=index)
        if inner_ty is None:
            return None, False
        is_c = inner_ty.startswith("const ")
        base = inner_ty[6:].strip() if is_c else inner_ty
        if base.endswith("*") or base.endswith("&"):
            return None, False
        return base, is_c

    # 5. General value expression expected to yield a pointer `T*`
    val_ty = _infer_value_type(s, occ=occ, env=local_env, scope=scope, index=index)
    return _unwrap_pointer_type(val_ty)


def _unwrap_pointer_type(canon: str | None) -> tuple[str | None, bool]:
    if not canon:
        return None, False
    # Strip trailing ` const` on pointer itself
    s = re.sub(r"\s+(?:const|volatile)$", "", canon).strip()
    if not s.endswith("*") or s.endswith("**"):
        return None, False
    inner = s[:-1].strip()
    is_c = inner.startswith("const ")
    if is_c:
        inner = inner[6:].strip()
    return inner, is_c


def _infer_value_type(
    expr: str,
    *,
    occ: Occurrence,
    env: Mapping[str, str],
    scope: tuple[str, ...],
    index: HeaderIndex,
) -> str | None:
    s = _strip_outer_parens(expr)
    if not s:
        return None

    if s == "this" and occ.enclosing_class:
        c = index.resolve_type_name(occ.enclosing_class, scope)
        return f"const {c}*" if occ.enclosing_const else f"{c}*"

    # Simple identifier
    if re.fullmatch(r"[A-Za-z_]\w*", s):
        if s in env:
            ty = env[s]
            return ty[:-1].strip() if ty.endswith("&") else ty
        # Enclosing class member field
        if occ.enclosing_class:
            c_qual = index.resolve_type_name(occ.enclosing_class, scope)
            fty = _lookup_class_field(c_qual, s, index)
            if fty:
                return fty
        return None

    # Static / qualified call: `Qual::fn(...)`
    m_qcall = re.match(r"^([A-Za-z_:][\w:]*)::([A-Za-z_]\w*)\s*\([^()]*\)$", s)
    if m_qcall:
        qscope = tuple(m_qcall.group(1).lstrip(":").split("::"))
        fname = m_qcall.group(2)
        mlist = index.members.get((qscope, fname))
        if mlist and mlist[0].return_canon:
            return mlist[0].return_canon
        return None

    # Member chain `base->field` or `base.field` (without trailing call)
    m_mem = re.match(r"^(.+?)(->|\.)([A-Za-z_]\w*)$", s)
    if m_mem:
        base_expr, op, fld = m_mem.group(1).strip(), m_mem.group(2), m_mem.group(3)
        base_ty = _infer_value_type(base_expr, occ=occ, env=env, scope=scope, index=index)
        if base_ty is None:
            return None
        if op == "->":
            cls_name, _is_c = _unwrap_pointer_type(base_ty)
        else:
            cls_name = base_ty[6:].strip() if base_ty.startswith("const ") else base_ty
            cls_name = cls_name.rstrip("&").strip()
        if cls_name:
            return _lookup_class_field(cls_name, fld, index)

    # Array element `arr[idx]`
    m_idx = re.match(r"^([A-Za-z_]\w*)\s*\[[^\]]+\]$", s)
    if m_idx:
        arr_ty = _infer_value_type(m_idx.group(1), occ=occ, env=env, scope=scope, index=index)
        if arr_ty and arr_ty.endswith("*"):
            return arr_ty[:-1].strip()

    return None


def _lookup_class_field(cls_qual: str, field_name: str, index: HeaderIndex) -> str | None:
    visited: set[str] = set()
    queue = collections.deque([cls_qual])
    while queue:
        cur = queue.popleft()
        if cur in visited:
            continue
        visited.add(cur)
        ci = index.classes.get(cur)
        if ci is None:
            continue
        raw = ci.fields.get(field_name)
        if raw is not None:
            return _canonicalize_base_and_suffix(
                raw, scope=ci.scope, index=index, strip_param_name=False, top_level_param=False
            )
        for _acc, bname in ci.bases:
            queue.append(bname)
    return None


# ---------------------------------------------------------------------------
# Guard evaluation: hub conflicts, access control, signature, receiver
# ---------------------------------------------------------------------------

def _check_hub_conflicts(
    file_rel: str,
    existing_closure: frozenset[str],
    target_header: str,
    file_defined_types: set[str],
    file_global_decls: Mapping[str, str],
    index: HeaderIndex,
) -> list[tuple[str, dict[str, Any]]]:
    """Check whether adding ``#include`` of *target_header* creates a cycle or hub conflict."""
    issues: list[tuple[str, dict[str, Any]]] = []

    if target_header == file_rel or target_header in existing_closure:
        return issues

    # 1. Include cycle check (target_header transitively includes file_rel)
    target_trans = index.transitive_includes(target_header)
    if file_rel in target_trans:
        issues.append(("include_cycle", {"target_header": target_header, "file": file_rel}))
        return issues

    # New headers pulled into the TU by adding target_header
    new_headers = (target_trans | {target_header}) - existing_closure - {file_rel}

    # Existing types defined in file_rel or its existing closure (excluding identical header)
    existing_types: dict[str, str] = {}
    for ty in file_defined_types:
        existing_types[ty] = file_rel
    for h in existing_closure:
        for ty in index.header_defined_types.get(h, ()):
            existing_types.setdefault(ty, h)

    type_conflicts: list[str] = []
    for nh in sorted(new_headers):
        for ty in index.header_defined_types.get(nh, ()):
            if ty in existing_types and existing_types[ty] != nh:
                type_conflicts.append(f"{ty} ({existing_types[ty]} vs {nh})")

    # Also check conflicting typedefs (identical underlying typedefs are legal in C++)
    existing_tds: dict[str, tuple[str, str]] = {}
    for h in existing_closure:
        for td_nm, td_under in index.header_typedefs.get(h, {}).items():
            existing_tds.setdefault(td_nm, (h, td_under))
    for nh in sorted(new_headers):
        for td_nm, td_under in index.header_typedefs.get(nh, {}).items():
            if td_nm in existing_types and existing_types[td_nm] != nh:
                type_conflicts.append(f"typedef {td_nm} ({existing_types[td_nm]} vs {nh})")
            elif td_nm in existing_tds:
                old_h, old_under = existing_tds[td_nm]
                if old_h != nh and old_under != td_under:
                    type_conflicts.append(f"typedef {td_nm} ({old_h}:{old_under} vs {nh}:{td_under})")

    if type_conflicts:
        issues.append(("hub_type_conflict", {"conflicts": type_conflicts[:5]}))

    # Existing non-premangled global decls
    existing_globals: dict[str, tuple[str, str]] = {}
    for gname, gsig in file_global_decls.items():
        existing_globals[gname] = (file_rel, gsig)
    for h in existing_closure:
        for gname, gsig in index.header_global_decls.get(h, {}).items():
            existing_globals.setdefault(gname, (h, gsig))

    sym_conflicts: list[str] = []
    for nh in sorted(new_headers):
        for gname, gsig in index.header_global_decls.get(nh, {}).items():
            if gname in existing_globals:
                old_h, old_sig = existing_globals[gname]
                if old_h != nh and old_sig != gsig:
                    # Only flag real linkage/return mismatch (ignore whitespace/param-name diffs)
                    old_extc = 'extern "C"' in old_sig
                    new_extc = 'extern "C"' in gsig
                    if old_extc != new_extc:
                        sym_conflicts.append(f"{gname} ({old_h} vs {nh})")

    if sym_conflicts:
        issues.append(("hub_symbol_conflict", {"conflicts": sym_conflicts[:5]}))

    return issues


def _has_member_access(
    member: HeaderMember,
    enclosing_class: str | None,
    index: HeaderIndex,
) -> bool:
    if member.access == "public":
        return True
    if not enclosing_class:
        return False
    owner_qual = member.qual_scope
    encl_qual = index.resolve_type_name(enclosing_class)
    if encl_qual == owner_qual:
        return True
    ci = index.classes.get(owner_qual)
    if ci is not None and (encl_qual in ci.friends or enclosing_class in ci.friends):
        return True
    if member.access == "protected" and index.is_derived_or_same(encl_qual, owner_qual):
        return True
    return False


def _needs_parens_for_member_op(expr: str) -> bool:
    """True if *expr* needs parentheses before ``->`` or ``.``."""
    s = expr.strip()
    if not s:
        return True
    if s.startswith("(") and s.endswith(")"):
        # Check if balanced outer parens wrap the whole expression
        if _strip_outer_parens(s) != s:
            return False
    # Simple primary / postfix expressions: `p`, `this`, `a->b`, `a.b`, `a[i]`, `f(...)`
    if re.fullmatch(r"[A-Za-z_:][\w:]*(?:(?:->|\.)[A-Za-z_]\w*|\[[^\]]+\]|\([^()]*\))*", s):
        return False
    return True


def _is_simple_address_of_obj(expr: str) -> str | None:
    """If *expr* is ``&obj`` (simple lvalue suitable for ``obj.meth()``), return ``obj``."""
    s = expr.strip()
    if not s.startswith("&") or s.startswith("&&"):
        return None
    inner = s[1:].strip()
    if re.fullmatch(r"[A-Za-z_]\w*(?:(?:->|\.)[A-Za-z_]\w*|\[[^\]]+\])*", inner):
        return inner
    return None


def _match_header_member(
    dem: DemangledSymbol,
    index: HeaderIndex,
    existing_closure: frozenset[str],
    file_rel: str,
) -> tuple[HeaderMember | None, list[str], dict[str, Any]]:
    """Find the unique matching header declaration for *dem*, checking exact signature."""
    candidates = index.members.get((dem.scope, dem.name), [])
    if not candidates:
        return None, ["no_header_decl"], {"expected": dem.display_signature()}

    # Filter by exact constness, volatile, and parameter signature
    dem_sig = dem.param_canonical_sig
    exact: list[HeaderMember] = []
    near_mismatches: list[dict[str, Any]] = []
    for m in candidates:
        if m.owner_kind != "namespace":
            if m.is_const != dem.is_const or m.is_volatile != dem.is_volatile:
                near_mismatches.append({
                    "header": m.header_path,
                    "line": m.line,
                    "reason": "const_mismatch",
                    "header_const": m.is_const,
                    "demangled_const": dem.is_const,
                })
                continue
        if m.params_canon is None or m.params_canon != dem_sig:
            near_mismatches.append({
                "header": m.header_path,
                "line": m.line,
                "reason": "param_mismatch",
                "header_params": list(m.params_canon) if m.params_canon is not None else None,
                "demangled_params": list(dem_sig),
            })
            continue
        exact.append(m)

    if not exact:
        return None, ["signature_mismatch"], {"mismatches": near_mismatches[:4]}

    # Prefer: (1) already in existing_closure (or same file), (2) public header, (3) includable header
    def _rank(m: HeaderMember) -> tuple[int, int, int, str]:
        already = 0 if (m.header_path == file_rel or m.header_path in existing_closure) else 1
        includable = 0 if is_header_includable_from(m.header_path, file_rel) else 1
        pub = 0 if m.is_public_header else 1
        return (already, includable, pub, m.header_path)

    exact.sort(key=_rank)
    best = exact[0]

    # Check for conflicting return types among equally ranked public headers
    if best.header_path not in existing_closure and best.header_path != file_rel:
        same_tier = [m for m in exact if _rank(m)[:3] == _rank(best)[:3]]
        distinct_rets = {m.return_canon for m in same_tier}
        if len(distinct_rets) > 1:
            return None, ["ambiguous_header_decl"], {
                "headers": [f"{m.header_path}:{m.line}->{m.return_canon}" for m in same_tier[:4]]
            }

    return best, [], {}


# ---------------------------------------------------------------------------
# Pure source rewriting primitives (testable on strings, zero disk I/O)
# ---------------------------------------------------------------------------

def build_call_span_edits(
    occ: Occurrence,
    member: HeaderMember,
    raw_text: str,
) -> tuple[list[SpanEdit], RewriteSite]:
    """Build disjoint :class:`SpanEdit` entries for one call occurrence."""
    qual_cls = member.qual_scope
    mname = member.name
    before_text = raw_text[occ.start : (occ.call_close_paren + 1) if occ.call_close_paren is not None else occ.end]

    # Case 1: Static class member or namespace function -> `Qual::name(args)`
    if member.is_static or member.owner_kind == "namespace":
        repl = f"{qual_cls}::{mname}"
        kind = "namespace" if member.owner_kind == "namespace" else "static"
        edit = SpanEdit(start=occ.start, end=occ.end, replacement=repl)
        after_text = repl + before_text[len(occ.symbol):]
        return [edit], RewriteSite(line=occ.line, kind=kind, before=before_text, after=after_text)

    # Case 2: Non-static member function -> `recv->meth(rest)` / `recv->Qual::meth(rest)` / `obj.meth(rest)`
    recv_span = occ.arg_spans[0]
    recv_raw = raw_text[recv_span[0] : recv_span[1]].strip()
    call_target = f"{qual_cls}::{mname}" if member.is_virtual else mname

    dot_obj = _is_simple_address_of_obj(recv_raw)
    if dot_obj is not None:
        # Strip `sym(&` up to start of `obj`, replace separator after `obj` with `.call_target(`
        amp_pos = raw_text.find("&", recv_span[0], recv_span[1])
        obj_start = amp_pos + 1
        while obj_start < recv_span[1] and raw_text[obj_start].isspace():
            obj_start += 1
        prefix_edit = SpanEdit(start=occ.start, end=obj_start, replacement="", priority=1)
        if len(occ.arg_spans) == 1:
            sep_edit = SpanEdit(
                start=recv_span[1],
                end=occ.call_close_paren if occ.call_close_paren is not None else recv_span[1],
                replacement=f".{call_target}(",
                priority=0,
            )
            after_text = f"{dot_obj}.{call_target}()"
        else:
            next_arg_start = occ.arg_spans[1][0]
            sep_edit = SpanEdit(
                start=recv_span[1],
                end=next_arg_start,
                replacement=f".{call_target}(",
                priority=0,
            )
            rest_raw = raw_text[next_arg_start : occ.call_close_paren + 1] if occ.call_close_paren is not None else ")"
            after_text = f"{dot_obj}.{call_target}({rest_raw}"
        kind = "qualified_virtual_dot" if member.is_virtual else "member_dot"
        return [prefix_edit, sep_edit], RewriteSite(
            line=occ.line, kind=kind, before=before_text, after=after_text, receiver_expr=recv_raw
        )

    # Pointer receiver: `recv->call_target(rest)` (parenthesize recv if needed)
    need_p = _needs_parens_for_member_op(recv_raw)
    open_wrap = "(" if need_p else ""
    close_wrap = ")" if need_p else ""
    prefix_edit = SpanEdit(start=occ.start, end=recv_span[0], replacement=open_wrap, priority=1)
    if len(occ.arg_spans) == 1:
        sep_edit = SpanEdit(
            start=recv_span[1],
            end=occ.call_close_paren if occ.call_close_paren is not None else recv_span[1],
            replacement=f"{close_wrap}->{call_target}(",
            priority=0,
        )
        after_text = f"{open_wrap}{recv_raw}{close_wrap}->{call_target}()"
    else:
        next_arg_start = occ.arg_spans[1][0]
        sep_edit = SpanEdit(
            start=recv_span[1],
            end=next_arg_start,
            replacement=f"{close_wrap}->{call_target}(",
            priority=0,
        )
        rest_raw = raw_text[next_arg_start : occ.call_close_paren + 1] if occ.call_close_paren is not None else ")"
        after_text = f"{open_wrap}{recv_raw}{close_wrap}->{call_target}({rest_raw}"
    kind = "qualified_virtual" if member.is_virtual else "member"
    return [prefix_edit, sep_edit], RewriteSite(
        line=occ.line, kind=kind, before=before_text, after=after_text, receiver_expr=recv_raw
    )


def build_addr_of_span_edits(
    occ: Occurrence,
    member: HeaderMember,
) -> tuple[list[SpanEdit], RewriteSite]:
    """Build span edit for taking the address of a non-overloaded static/namespace function."""
    qual = f"{member.qual_scope}::{member.name}"
    if occ.has_leading_amp:
        edit = SpanEdit(start=occ.start, end=occ.end, replacement=qual)
        return [edit], RewriteSite(
            line=occ.line, kind="addr_of_static", before=f"&{occ.symbol}", after=f"&{qual}"
        )
    edit = SpanEdit(start=occ.start, end=occ.end, replacement=f"&{qual}")
    return [edit], RewriteSite(
        line=occ.line, kind="addr_of_static", before=occ.symbol, after=f"&{qual}"
    )


def apply_span_edits(text: str, edits: Sequence[SpanEdit]) -> str:
    """Apply non-overlapping :class:`SpanEdit` replacements cleanly (reverse offset order)."""
    if not edits:
        return text
    # Sort descending by (start, end, priority) so earlier offsets never shift.
    ordered = sorted(edits, key=lambda e: (e.start, e.end, e.priority), reverse=True)
    out = text
    for e in ordered:
        out = out[: e.start] + e.replacement + out[e.end :]
    return out


def remove_unused_premangled_decls(
    lines: list[str],
    decls: Sequence[DeclRecord],
) -> tuple[list[str], int]:
    """Remove now-unused premangled ``extern "C"`` declarations from *lines*.

    Blanking lines inside ``extern "C" { ... }`` unwraps the surrounding block
    (and ``#ifdef __cplusplus`` guard if present) when no other code remains.
    Returns ``(new_lines, removed_count)``.
    """
    if not decls:
        return list(lines), 0

    new_lines = list(lines)
    clean_lines = UEC.strip_comments_keep_strings("\n".join(new_lines)).split("\n")
    blocks = UEC.find_extern_c_blocks(clean_lines)
    removed = 0
    touched_blocks: dict[tuple[int, int], set[int]] = collections.defaultdict(set)
    seen_spans: set[tuple[int, int]] = set()

    for d in decls:
        s_idx = d.start_line - 1
        e_idx = d.end_line - 1
        if (s_idx, e_idx) in seen_spans:
            continue
        seen_spans.add((s_idx, e_idx))
        if s_idx < 0 or e_idx >= len(new_lines):
            continue
        for k in range(s_idx, e_idx + 1):
            new_lines[k] = ""
        if d.style == "standalone" and s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
            new_lines[s_idx - 1] = ""
        if d.style == "block" and d.block_open_line is not None and d.block_close_line is not None:
            key = (d.block_open_line, d.block_close_line)
            for k in range(s_idx, e_idx + 1):
                touched_blocks[key].add(k)
        removed += 1

    # Unwrap any extern "C" { ... } blocks that became completely empty
    for blk in sorted(blocks, key=lambda b: b.open_line, reverse=True):
        key = (blk.open_line, blk.close_line)
        if key not in touched_blocks:
            continue
        guard_lines: set[int] = set()
        if blk.is_ifdef_cplusplus_guard:
            if blk.open_line + 1 < blk.close_line and re.search(r"#\s*endif\b", clean_lines[blk.open_line + 1]):
                guard_lines.add(blk.open_line + 1)
            if blk.close_line - 1 > blk.open_line and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.close_line - 1]):
                guard_lines.add(blk.close_line - 1)
        still_has_code = any(
            UEC.strip_comments_keep_strings(new_lines[k]).strip()
            for k in range(blk.open_line + 1, blk.close_line)
            if k not in guard_lines
        )
        if not still_has_code:
            if blk.is_ifdef_cplusplus_guard:
                if blk.open_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", new_lines[blk.open_line - 1]):
                    new_lines[blk.open_line - 1] = ""
                new_lines[blk.open_line] = ""
                if blk.open_line + 1 < len(new_lines) and re.search(r"#\s*endif\b", new_lines[blk.open_line + 1]):
                    new_lines[blk.open_line + 1] = ""
                if blk.close_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", new_lines[blk.close_line - 1]):
                    new_lines[blk.close_line - 1] = ""
                new_lines[blk.close_line] = ""
                if blk.close_line + 1 < len(new_lines) and re.search(r"#\s*endif\b", new_lines[blk.close_line + 1]):
                    new_lines[blk.close_line + 1] = ""
            else:
                new_lines[blk.open_line] = ""
                new_lines[blk.close_line] = ""

    return new_lines, removed


def insert_includes(lines: list[str], include_spellings: Sequence[str]) -> tuple[list[str], int]:
    """Insert missing ``#include <...>`` / ``#include "..."`` lines at the end of the top include block."""
    if not include_spellings:
        return list(lines), 0
    existing = {
        f'{q}{p}{">" if q == "<" else q}'
        for q, p in _INCLUDE_RE.findall("\n".join(lines))
    }
    to_add = [sp for sp in sorted(set(include_spellings)) if sp not in existing]
    if not to_add:
        return list(lines), 0

    new_lines = list(lines)
    # Find the last top-level `#include` before the first non-preprocessor code line
    insert_at = 0
    pp_depth = 0
    last_inc_idx: int | None = None
    pragma_once_idx: int | None = None
    for idx, line in enumerate(new_lines):
        s = line.strip()
        if not s or s.startswith("//") or s.startswith("/*"):
            continue
        if s.startswith("#"):
            if re.match(r"#\s*if", s):
                pp_depth += 1
            elif re.match(r"#\s*endif", s):
                pp_depth = max(0, pp_depth - 1)
            elif re.match(r"#\s*pragma\s+once\b", s) and pp_depth == 0:
                pragma_once_idx = idx
            elif re.match(r"#\s*include\b", s) and pp_depth == 0:
                last_inc_idx = idx
            continue
        # Stop scanning once real C++ code starts
        break

    if last_inc_idx is not None:
        insert_at = last_inc_idx + 1
    elif pragma_once_idx is not None:
        insert_at = pragma_once_idx + 1
    else:
        insert_at = 0

    inc_lines = [f"#include {sp}" for sp in to_add]
    new_lines[insert_at:insert_at] = inc_lines
    return new_lines, len(inc_lines)


def patch_file_text(
    raw_text: str,
    span_edits: Sequence[SpanEdit],
    decls_to_remove: Sequence[DeclRecord],
    includes_to_add: Sequence[str],
) -> tuple[str, dict[str, int]]:
    """Apply call/addr rewrites, unused decl removal, and include insertion to *raw_text*."""
    # 1. Remove unused decls FIRST (line indices match original raw_text!), Wait:
    # Span edits use character offsets into original raw_text! So apply span edits
    # (which are line-count preserving or only touch call lines, never decl lines!)
    # Wait: multi-line call edits could change line count if a call spans lines!
    # Therefore: convert DeclRecords into character-offset edits OR apply decl removal
    # on a line-indexed copy AFTER tracking? Better: apply span edits AND decl blanking
    # together on original character offsets, then unwrap empty blocks and insert includes!
    lines = raw_text.split("\n")
    line_starts: list[int] = []
    pos = 0
    for ln in lines:
        line_starts.append(pos)
        pos += len(ln) + 1

    # Blank decl lines via character-offset SpanEdits so call edits & decl removals never clash
    clean_lines = UEC.strip_comments_keep_strings(raw_text).split("\n")
    blocks = UEC.find_extern_c_blocks(clean_lines)
    all_edits = list(span_edits)
    decl_line_indices: set[int] = set()
    touched_blocks: set[tuple[int, int]] = set()
    removed_decls = 0
    seen_decl_spans: set[tuple[int, int]] = set()

    for d in decls_to_remove:
        s_idx = d.start_line - 1
        e_idx = d.end_line - 1
        if (s_idx, e_idx) in seen_decl_spans or s_idx < 0 or e_idx >= len(lines):
            continue
        seen_decl_spans.add((s_idx, e_idx))
        for k in range(s_idx, e_idx + 1):
            decl_line_indices.add(k)
        if d.style == "standalone" and s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
            decl_line_indices.add(s_idx - 1)
        if d.style == "block" and d.block_open_line is not None and d.block_close_line is not None:
            touched_blocks.add((d.block_open_line, d.block_close_line))
        removed_decls += 1

    # Check if any touched extern "C" { ... } block becomes completely empty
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
            if k not in decl_line_indices and k not in guard_lines
        )
        if not still_has:
            decl_line_indices.add(blk.open_line)
            decl_line_indices.add(blk.close_line)
            if blk.is_ifdef_cplusplus_guard:
                if blk.open_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.open_line - 1]):
                    decl_line_indices.add(blk.open_line - 1)
                if blk.open_line + 1 < len(lines) and re.search(r"#\s*endif\b", clean_lines[blk.open_line + 1]):
                    decl_line_indices.add(blk.open_line + 1)
                if blk.close_line > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.close_line - 1]):
                    decl_line_indices.add(blk.close_line - 1)
                if blk.close_line + 1 < len(lines) and re.search(r"#\s*endif\b", clean_lines[blk.close_line + 1]):
                    decl_line_indices.add(blk.close_line + 1)

    for ln_idx in sorted(decl_line_indices):
        s_off = line_starts[ln_idx]
        e_off = s_off + len(lines[ln_idx])
        all_edits.append(SpanEdit(start=s_off, end=e_off, replacement=""))

    updated = apply_span_edits(raw_text, all_edits)
    out_lines, added_incs = insert_includes(updated.split("\n"), includes_to_add)
    return "\n".join(out_lines), {
        "span_edits": len(span_edits),
        "decls_removed": removed_decls,
        "includes_added": added_incs,
    }


# ---------------------------------------------------------------------------
# Planner (read-only; writes /tmp/xb/premangled/plan.json)
# ---------------------------------------------------------------------------

def _classify_library(rel_path: str, unit: str) -> str:
    if rel_path.startswith("src/kyoshin/plugin/") or FU._is_plugin_unit(unit):
        return "kyoshin/plugin"
    if rel_path.startswith("src/kyoshin/"):
        return "kyoshin"
    if rel_path.startswith("include/"):
        return "include"
    if rel_path.startswith("libs/monolib/"):
        return "monolib"
    if rel_path.startswith("libs/nw4r/"):
        return "nw4r"
    return "other"


def _compute_file_include_closure(
    rel_path: str,
    raw_text: str,
    index: HeaderIndex,
    all_headers: set[str],
) -> frozenset[str]:
    direct: list[str] = []
    for _q, inc in _INCLUDE_RE.findall(raw_text):
        tgt = _resolve_include_target(inc, rel_path, index.hdr_by_tail, all_headers)
        if tgt is not None:
            direct.append(tgt)
    visited: set[str] = set()
    queue = collections.deque(direct)
    while queue:
        cur = queue.popleft()
        if cur in visited or cur == rel_path:
            continue
        visited.add(cur)
        for nxt in index.header_includes.get(cur, ()):
            if nxt not in visited:
                queue.append(nxt)
    return frozenset(visited)


def _extract_file_local_types_and_globals(
    raw_text: str,
) -> tuple[set[str], dict[str, str]]:
    """Extract classes/structs/enums/typedefs and non-premangled extern decls defined in a TU."""
    clean = UEC.strip_comments_keep_strings(raw_text)
    defined_types: set[str] = set()
    global_decls: dict[str, str] = {}
    for m in _CLASS_HEAD_RE.finditer(clean):
        defined_types.add(m.group(2))
    for m in _TYPEDEF_STRUCT_RE.finditer(clean):
        defined_types.add(m.group(2))
    for line in clean.splitlines():
        m_ext = re.match(r'^\s*(?:extern\s+"C"\s+|extern\s+)(.+?)\b([A-Za-z_]\w*)\s*(?:\(|;|\[)', line)
        if m_ext and not _PREMANGLED_RE.fullmatch(m_ext.group(2)):
            global_decls[m_ext.group(2)] = re.sub(r"\s+", " ", line.strip())
    return defined_types, global_decls


def build_plan(
    root: Path,
    *,
    project: Project | None = None,
    region: str = "us",
    units_filter: set[str] | None = None,
    allow_inline_headers: bool = False,
) -> dict[str, Any]:
    """Scan the repository and produce a complete dry-run plan for retiring premangled identifiers."""
    index = build_header_index(root)
    all_headers = set(index.header_include_spelling.keys())
    us_syms = FU.load_symbols_map(root / "config" / region / "symbols.txt")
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

    # Scan every source & header file under SCAN_SOURCE_ROOTS for premangled identifiers
    file_raw_cache: dict[str, str] = {}
    file_occs: dict[str, dict[str, list[Occurrence]]] = {}
    file_decls: dict[str, dict[str, list[DeclRecord]]] = {}
    file_closures: dict[str, frozenset[str]] = {}
    # Track all files referencing each symbol (for safe companion-header decl cleanup)
    sym_user_files: dict[str, set[str]] = collections.defaultdict(set)

    for scan_root in SCAN_SOURCE_ROOTS:
        base = root / scan_root
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if not p.is_file() or ".ctx." in p.name:
                continue
            suf = p.suffix.lower()
            if suf not in UEC.SOURCE_CPP_SUFFIXES and suf not in UEC.HEADER_SUFFIXES and suf != ".c":
                continue
            rel = str(p.relative_to(root)).replace("\\", "/")
            try:
                raw = p.read_text(encoding="utf-8", errors="replace")
            except OSError:
                continue
            if "__" not in raw:
                continue
            occs, decls = scan_file_occurrences(raw, rel, index)
            if not occs:
                continue
            file_raw_cache[rel] = raw
            file_occs[rel] = occs
            file_decls[rel] = decls
            for sym, olist in occs.items():
                if any(o.kind != "decl" for o in olist):
                    sym_user_files[sym].add(rel)

    # Pre-index header declarations of premangled symbols (e.g. CCollepedia.hpp declaring readFile__...)
    header_premangled_decls: dict[str, dict[str, list[DeclRecord]]] = collections.defaultdict(
        lambda: collections.defaultdict(list)
    )
    for rel, dmap in file_decls.items():
        if Path(rel).suffix.lower() in UEC.HEADER_SUFFIXES:
            for sym, dlist in dmap.items():
                header_premangled_decls[rel][sym].extend(dlist)

    # Pre-compute include closures for all files with premangled hits
    for rel, raw in file_raw_cache.items():
        file_closures[rel] = _compute_file_include_closure(rel, raw, index, all_headers)

    # Pre-compute file-scope variable environments (for receiver type inference)
    file_var_envs: dict[str, dict[str, str]] = {}
    for rel, raw in file_raw_cache.items():
        masked = UEC.mask_comments_and_strings(raw)
        file_var_envs[rel] = _extract_var_decls_from_text(masked, index)

    # Evaluate every (file, symbol) pair
    entries: list[SymbolPlan] = []
    # Also keep live plan detail for apply_unit (indexed by (file, sym))
    for rel in sorted(file_occs):
        unit = src_to_unit.get(rel, rel)
        if units_filter is not None and unit not in units_filter and rel not in units_filter:
            continue
        raw = file_raw_cache[rel]
        suf = Path(rel).suffix.lower()
        lib = _classify_library(rel, unit)
        closure = file_closures[rel]
        file_types, file_globals = _extract_file_local_types_and_globals(raw)
        file_env = file_var_envs[rel]

        # Also pull variable types from companion headers in closure (minimal scan)
        for sym, olist in sorted(file_occs[rel].items()):
            decls_here = file_decls[rel].get(sym, [])
            # Also find any declaration of sym in directly/transitively included headers
            ext_decls: list[DeclRecord] = []
            for h in closure:
                if sym in header_premangled_decls.get(h, {}):
                    ext_decls.extend(header_premangled_decls[h][sym])
            all_sym_decls = decls_here + ext_decls

            calls = [o for o in olist if o.kind == "call"]
            addrs = [o for o in olist if o.kind == "addr_of"]
            defs = [o for o in olist if o.kind == "def"]
            data_decls = [o for o in olist if o.kind == "data_decl"]
            others = [o for o in olist if o.kind == "other"]
            mangled_c_cnt = sum(
                1 for d in decls_here if d.style in ("inline", "standalone", "block")
            )

            guards: list[str] = []
            details: dict[str, Any] = {}

            # 1. Special non-function or unparseable mangling
            if is_special_non_function(sym):
                guards.append("special_non_function")
                entries.append(SymbolPlan(
                    unit=unit, file_path=rel, library=lib, symbol=sym,
                    demangled_sig=None, demangled_kind=None,
                    status="guarded", guards=guards, guard_details=details,
                    total_hits=len(olist), call_count=len(calls),
                    addr_of_count=len(addrs), decl_count=len(decls_here),
                    mangled_c_decls=mangled_c_cnt,
                ))
                continue

            dem = demangle(sym)
            if dem is None:
                guards.append("unparseable_mangling")
                entries.append(SymbolPlan(
                    unit=unit, file_path=rel, library=lib, symbol=sym,
                    demangled_sig=None, demangled_kind=None,
                    status="guarded", guards=guards, guard_details=details,
                    total_hits=len(olist), call_count=len(calls),
                    addr_of_count=len(addrs), decl_count=len(decls_here),
                    mangled_c_decls=mangled_c_cnt,
                ))
                continue

            # 2. C file or C-included header
            if suf == ".c" or rel in c_headers:
                guards.append("c_source_or_c_included_header")

            # 3. Data symbol check (symbols.txt or source data decl)
            us_entries = us_syms.get(sym, [])
            if data_decls or any(not e.is_function or e.section != ".text" for e in us_entries):
                guards.append("data_symbol")

            # 4. Definition check
            if defs:
                guards.append("is_definition")

            # 5. Constructor / destructor check
            if dem.kind in ("ctor", "dtor"):
                guards.append("ctor_or_dtor_call")

            # 6. Unsupported/other uses (macro/member access)
            if others:
                guards.append("unsupported_use")
                details["other_lines"] = [o.line for o in others[:5]]

            # 7. Declaration-only files (header declaring premangled symbol with no call sites in this file)
            if not calls and not addrs and not defs and decls_here:
                guards.append("decl_only_file")

            # 8. Match header member declaration
            member, m_guards, m_details = _match_header_member(dem, index, closure, rel)
            for g in m_guards:
                if g not in guards:
                    guards.append(g)
            details.update(m_details)

            target_header: str | None = None
            include_spelling: str | None = None
            include_needed = False
            rewrites: list[dict[str, Any]] = []
            addr_reports: list[dict[str, Any]] = []
            companion_removals: list[dict[str, Any]] = []

            if member is not None:
                target_header = member.header_path
                include_spelling = member.include_spelling
                include_needed = target_header != rel and target_header not in closure

                # Inline definition in header check (may change codegen under -inline auto)
                if member.is_inline and not allow_inline_headers:
                    guards.append("inline_definition_in_header")
                    details["inline_header"] = f"{member.header_path}:{member.line}"

                # Includability / cycle / hub-conflict guards when new #include is needed
                if include_needed:
                    if not is_header_includable_from(target_header, rel):
                        guards.append("header_not_includable")
                        details["unincludeable_header"] = target_header
                    else:
                        hub_issues = _check_hub_conflicts(
                            rel, closure, target_header, file_types, file_globals, index
                        )
                        for hg, hdet in hub_issues:
                            if hg not in guards:
                                guards.append(hg)
                            details.update(hdet)

                # Check extern "C" declaration return type & parameter types match header member
                for drec in all_sym_decls:
                    if drec.multi_stmt_line and drec.path == rel:
                        if "multi_stmt_decl_line" not in guards:
                            guards.append("multi_stmt_decl_line")
                    if drec.has_pp_in_block and drec.path == rel:
                        if "preprocessor_in_block" not in guards:
                            guards.append("preprocessor_in_block")
                    # Return type exact match
                    if member.return_canon is None or drec.return_canon is None or drec.return_canon != member.return_canon:
                        if "return_type_mismatch" not in guards:
                            guards.append("return_type_mismatch")
                        details["return_mismatch"] = {
                            "decl_file": drec.path,
                            "decl_line": drec.start_line,
                            "decl_return": drec.return_canon,
                            "header_return": member.return_canon,
                        }
                    # Parameter list exact match (if decl didn't omit params as C `()`)
                    if drec.params_raw != "" and drec.params_canon is not None:
                        expected_params = member.params_canon or ()
                        if member.is_static or member.owner_kind == "namespace":
                            if drec.params_canon != expected_params:
                                if "signature_mismatch" not in guards:
                                    guards.append("signature_mismatch")
                                details["decl_param_mismatch"] = {
                                    "decl_params": list(drec.params_canon),
                                    "header_params": list(expected_params),
                                }
                        else:
                            # Param 0 is `this` pointer; params 1.. must match header params
                            if len(drec.params_canon) != len(expected_params) + 1:
                                if "signature_mismatch" not in guards:
                                    guards.append("signature_mismatch")
                                details["decl_param_mismatch"] = {
                                    "decl_params": list(drec.params_canon),
                                    "expected_this_plus": list(expected_params),
                                }
                            else:
                                if drec.params_canon[1:] != expected_params:
                                    if "signature_mismatch" not in guards:
                                        guards.append("signature_mismatch")
                                    details["decl_param_mismatch"] = {
                                        "decl_params": list(drec.params_canon[1:]),
                                        "header_params": list(expected_params),
                                    }

                # Check every call site: arg count, access control, receiver type
                expected_nargs = len(dem.params) - (1 if dem.is_variadic else 0)
                if not member.is_static and member.owner_kind != "namespace":
                    expected_nargs += 1

                for occ in calls:
                    # Access check
                    if not _has_member_access(member, occ.enclosing_class, index):
                        g_acc = f"inaccessible_{member.access}"
                        if g_acc not in guards:
                            guards.append(g_acc)
                        details.setdefault("inaccessible_lines", []).append(occ.line)
                        continue

                    # Arg count check
                    n_actual = len(occ.args_raw)
                    if dem.is_variadic:
                        if n_actual < expected_nargs:
                            if "arg_count_mismatch" not in guards:
                                guards.append("arg_count_mismatch")
                            continue
                    elif n_actual != expected_nargs:
                        if "arg_count_mismatch" not in guards:
                            guards.append("arg_count_mismatch")
                        details["arg_count"] = {"line": occ.line, "actual": n_actual, "expected": expected_nargs}
                        continue

                    # Receiver type check for non-static member calls
                    recv_ty_str: str | None = None
                    if not member.is_static and member.owner_kind != "namespace":
                        recv_expr = occ.args_raw[0]
                        recv_cls, recv_is_const = infer_receiver_type(
                            recv_expr, occ=occ, raw_text=raw, file_env=file_env, index=index
                        )
                        if recv_cls is None:
                            if "receiver_type_unknown" not in guards:
                                guards.append("receiver_type_unknown")
                            details.setdefault("unknown_receivers", []).append(
                                {"line": occ.line, "expr": recv_expr}
                            )
                            continue
                        recv_ty_str = f"const {recv_cls}*" if recv_is_const else f"{recv_cls}*"
                        if not index.is_derived_or_same(recv_cls, member.qual_scope):
                            if "receiver_type_mismatch" not in guards:
                                guards.append("receiver_type_mismatch")
                            details.setdefault("receiver_mismatches", []).append({
                                "line": occ.line,
                                "expr": recv_expr,
                                "inferred": recv_ty_str,
                                "expected": member.qual_scope + "*",
                            })
                            continue
                        if recv_is_const and not member.is_const:
                            if "receiver_const_mismatch" not in guards:
                                guards.append("receiver_const_mismatch")
                            details.setdefault("receiver_mismatches", []).append({
                                "line": occ.line,
                                "expr": recv_expr,
                                "inferred": recv_ty_str,
                                "expected": f"non-const {member.qual_scope}*",
                            })
                            continue

                    _edits, rw = build_call_span_edits(occ, member, raw)
                    rw.receiver_type = recv_ty_str
                    rewrites.append(asdict(rw))

                # Check every address-of site
                overloads = index.members.get((member.scope, member.name), [])
                distinct_overloads = {
                    (m.params_canon, m.is_const) for m in overloads if m.header_path == member.header_path
                }
                for occ in addrs:
                    if not _has_member_access(member, occ.enclosing_class, index):
                        g_acc = f"inaccessible_{member.access}"
                        if g_acc not in guards:
                            guards.append(g_acc)
                        continue
                    if not member.is_static and member.owner_kind != "namespace":
                        # Non-static member pointer is 12-byte PTMF in MWCC PPC ABI,
                        # incompatible with (void*) / C function pointer tables!
                        if "address_of_nonstatic_member" not in guards:
                            guards.append("address_of_nonstatic_member")
                        addr_reports.append({
                            "file": rel,
                            "line": occ.line,
                            "symbol": sym,
                            "target": f"&{member.qual_scope}::{member.name}",
                            "reason": "nonstatic_member_ptmf_incompatible",
                            "snippet": occ.snippet,
                        })
                    elif len(distinct_overloads) > 1:
                        if "overloaded_address_of" not in guards:
                            guards.append("overloaded_address_of")
                        addr_reports.append({
                            "file": rel,
                            "line": occ.line,
                            "symbol": sym,
                            "target": f"&{member.qual_scope}::{member.name}",
                            "reason": "overloaded_target_ambiguous",
                            "snippet": occ.snippet,
                        })
                    else:
                        _edits, rw = build_addr_of_span_edits(occ, member)
                        rewrites.append(asdict(rw))

                # Check if companion header declarations become completely unused
                if not guards and ext_decls:
                    other_users = sym_user_files.get(sym, set()) - {rel}
                    if not other_users:
                        for drec in ext_decls:
                            if not drec.multi_stmt_line and not drec.has_pp_in_block and drec.path not in c_headers:
                                companion_removals.append(asdict(drec))

            entries.append(
                SymbolPlan(
                    unit=unit,
                    file_path=rel,
                    library=lib,
                    symbol=sym,
                    demangled_sig=dem.display_signature(),
                    demangled_kind=dem.kind,
                    status="guarded" if guards else "convertible",
                    guards=guards,
                    guard_details=details,
                    total_hits=len(olist),
                    call_count=len(calls),
                    addr_of_count=len(addrs),
                    decl_count=len(decls_here),
                    mangled_c_decls=mangled_c_cnt,
                    target_header=target_header,
                    include_spelling=include_spelling,
                    include_needed=include_needed,
                    member_is_static=member.is_static if member else False,
                    member_is_virtual=member.is_virtual if member else False,
                    member_is_const=member.is_const if member else False,
                    member_owner_kind=member.owner_kind if member else None,
                    member_access=member.access if member else None,
                    rewrites=rewrites,
                    addr_of_reports=addr_reports,
                    decls_in_file=[asdict(d) for d in decls_here],
                    companion_decls_to_remove=companion_removals,
                )
            )

    # Aggregate summaries
    conv = [e for e in entries if e.status == "convertible"]
    grdd = [e for e in entries if e.status == "guarded"]

    guard_all_entries = dict(collections.Counter(g for e in grdd for g in e.guards))
    guard_primary_entries = dict(collections.Counter(e.guards[0] for e in grdd if e.guards))
    guard_primary_hits: dict[str, int] = collections.Counter()
    for e in grdd:
        if e.guards:
            guard_primary_hits[e.guards[0]] += e.total_hits

    by_lib: dict[str, dict[str, int]] = collections.defaultdict(
        lambda: {
            "entries_total": 0,
            "entries_convertible": 0,
            "entries_guarded": 0,
            "hits_total": 0,
            "hits_convertible": 0,
            "hits_guarded": 0,
            "calls_rewritten": 0,
            "decls_removed": 0,
            "mangled_c_retired": 0,
        }
    )
    for e in entries:
        d = by_lib[e.library]
        d["entries_total"] += 1
        d["hits_total"] += e.total_hits
        if e.status == "convertible":
            d["entries_convertible"] += 1
            d["hits_convertible"] += e.total_hits
            d["calls_rewritten"] += len(e.rewrites)
            d["decls_removed"] += e.decl_count + len(e.companion_decls_to_remove)
            d["mangled_c_retired"] += e.mangled_c_decls + sum(
                1 for cd in e.companion_decls_to_remove if cd.get("style") in ("inline", "standalone", "block")
            )
        else:
            d["entries_guarded"] += 1
            d["hits_guarded"] += e.total_hits

    by_unit: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for e in entries:
        by_unit[e.unit].append(asdict(e))

    all_addr_reports = [r for e in entries for r in e.addr_of_reports]

    # Demangler coverage across unique premangled identifiers seen in scan
    all_unique_syms = {e.symbol for e in entries}
    demangled_unique = {e.symbol for e in entries if e.demangled_sig is not None}
    special_unique = {e.symbol for e in entries if "special_non_function" in e.guards}
    unparseable_unique = {e.symbol for e in entries if "unparseable_mangling" in e.guards}

    return {
        "region": region,
        "allow_inline_headers": allow_inline_headers,
        "summary": {
            "unique_symbols_seen": len(all_unique_syms),
            "unique_demangled": len(demangled_unique),
            "unique_special_non_function": len(special_unique),
            "unique_unparseable": len(unparseable_unique),
            "entries_total": len(entries),
            "entries_convertible": len(conv),
            "entries_guarded": len(grdd),
            "hits_total": sum(e.total_hits for e in entries),
            "hits_convertible": sum(e.total_hits for e in conv),
            "hits_guarded": sum(e.total_hits for e in grdd),
            "calls_rewritten": sum(len(e.rewrites) for e in conv),
            "decls_removed": sum(e.decl_count + len(e.companion_decls_to_remove) for e in conv),
            "mangled_c_retired": sum(
                e.mangled_c_decls
                + sum(1 for cd in e.companion_decls_to_remove if cd.get("style") in ("inline", "standalone", "block"))
                for e in conv
            ),
            "units_with_convertible": len({e.unit for e in conv}),
            "files_with_convertible": len({e.file_path for e in conv}),
            "address_of_nonstatic_reports": len(all_addr_reports),
            "by_lib": dict(sorted(by_lib.items())),
            "guard_entries_all": guard_all_entries,
            "guard_entries_primary": guard_primary_entries,
            "guard_hits_primary": dict(guard_primary_hits),
        },
        "address_of_reports": all_addr_reports,
        "units": dict(sorted(by_unit.items())),
    }


# ---------------------------------------------------------------------------
# Whole-tree verification helpers (full build, link-gate, report parity)
# ---------------------------------------------------------------------------

def check_whole_tree_report_parity(
    current_report_path: Path,
    baseline_report: Mapping[str, set[str]],
) -> list[str]:
    """Compare EVERY unit's 100%-matched functions in *current_report_path* vs *baseline_report*."""
    if not baseline_report:
        return []
    if not current_report_path.is_file():
        return [f"missing current report: {current_report_path}"]
    cur_matched = UEC.load_report_baseline(current_report_path)
    lost: list[str] = []
    for unit_name, base_syms in sorted(baseline_report.items()):
        cur_syms = cur_matched.get(unit_name, set())
        for sym in sorted(base_syms - cur_syms):
            lost.append(f"{unit_name}:{sym}")
    return lost


def _default_run_full_build(root: Path, region: str) -> tuple[int, str]:
    """Run ``ninja -k 0 all_source`` and ``ninja build/<region>/report.json`` under repo build lock."""
    from tools.coop import run as coop_run

    ninja = str(root / "ninja")
    holder: dict[str, Any] = {}

    def _locked() -> int:
        p1 = subprocess.run([ninja, "-k", "0", "all_source"], cwd=root, capture_output=True, text=True)
        out = p1.stdout + p1.stderr
        if p1.returncode != 0 or "FAILED:" in out:
            holder["rc"] = 1
            holder["log"] = out
            return 1
        p2 = subprocess.run([ninja, f"build/{region}/report.json"], cwd=root, capture_output=True, text=True)
        out2 = out + "\n" + p2.stdout + p2.stderr
        holder["rc"] = p2.returncode
        holder["log"] = out2
        return p2.returncode

    coop_run._with_build_lock(region, _locked)
    return holder.get("rc", 2), holder.get("log", "failed to acquire build lock")


def _default_run_link_gate(root: Path, region: str) -> tuple[int, str]:
    """Run ``link_gate.gate`` under the repo build lock."""
    from tools.coop import run as coop_run

    rc = link_gate.gate(
        region,
        do_ratchet=False,
        init=False,
        with_lock=lambda fn: coop_run._with_build_lock(region, fn),
    )
    return rc, f"link-gate exited {rc}"


# ---------------------------------------------------------------------------
# Apply engine (edits only named --units, full verification + atomic rollback)
# ---------------------------------------------------------------------------

def apply_units(
    units: Sequence[str],
    *,
    project: Project,
    region: str = "us",
    plan: Mapping[str, Any] | None = None,
    allow_inline_headers: bool = False,
    run_hexdiff: Callable[..., tuple[int, dict[str, Any] | None, str]] = FU._run_hexdiff_json,
    run_full_build: Callable[[Path, str], tuple[int, str]] = _default_run_full_build,
    run_link_gate: Callable[[Path, str], tuple[int, str]] = _default_run_link_gate,
    baseline_report: Mapping[str, set[str]] | None = None,
) -> dict[str, Any]:
    """Apply convertible premangled rewrites for *units* with full verification & atomic rollback.

    Verification sequence:
      1. Snapshot backups + baseline ``.text`` bytes & ``✓`` sets for every edited
         TU and every transitive includer of any edited header
         (reusing ``unextern_c.find_header_includer_units``).
      2. Patch edited TUs (and companion headers whose premangled decls have no
         remaining users).
      3. Rebuild each edited TU and every includer TU via ``hexdiff.py`` (repo lock)
         and verify byte-identical ``.text`` + zero lost ``✓`` (vs pre-edit and vs
         ``report_last.json`` via ``unextern_c.check_report_parity``).
      4. Run full build (0 FAILED), ``link-gate``, and whole-tree ``✓`` parity
         against ``build/<region>/checkpoints/report_last.json``.
      5. On ANY failure at step 3 or 4, atomically restore all backed-up files.
    """
    root = project.root
    units_set = set(units)
    if plan is None:
        plan = build_plan(
            root,
            project=project,
            region=region,
            units_filter=units_set,
            allow_inline_headers=allow_inline_headers,
        )

    index = build_header_index(root)
    all_headers = set(index.header_include_spelling.keys())

    # Collect actionable entries restricted strictly to the requested units
    actionable_by_file: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    companion_decls_by_header: dict[str, list[DeclRecord]] = collections.defaultdict(list)
    unit_for_file: dict[str, str] = {}

    for u_name in sorted(units_set):
        for row in plan.get("units", {}).get(u_name, []):
            if row.get("status") != "convertible":
                continue
            rel = str(row["file_path"])
            actionable_by_file[rel].append(row)
            unit_for_file[rel] = u_name
            for cd in row.get("companion_decls_to_remove", []):
                companion_decls_by_header[str(cd["path"])].append(
                    DeclRecord(
                        path=str(cd["path"]),
                        symbol=str(cd["symbol"]),
                        start_line=int(cd["start_line"]),
                        end_line=int(cd["end_line"]),
                        style=str(cd["style"]),
                        return_raw=str(cd.get("return_raw", "")),
                        return_canon=cd.get("return_canon"),
                        params_raw=str(cd.get("params_raw", "")),
                        params_canon=tuple(cd["params_canon"]) if cd.get("params_canon") is not None else None,
                        multi_stmt_line=bool(cd.get("multi_stmt_line", False)),
                        block_open_line=cd.get("block_open_line"),
                        block_close_line=cd.get("block_close_line"),
                        has_pp_in_block=bool(cd.get("has_pp_in_block", False)),
                    )
                )

    if not actionable_by_file:
        return {"status": "no_convertible_rows", "units": sorted(units_set)}

    # Resolve objdiff units for edited TUs AND transitive includers of edited headers
    all_units: list[Any] = []
    src_to_unit_obj: dict[Path, Any] = {}
    unit_by_name: dict[str, Any] = {}
    try:
        all_units = list(project.load_objdiff_units())
        for u in all_units:
            unit_by_name[u.name] = u
            if u.source_path is not None:
                src_to_unit_obj[u.source_path.resolve()] = u
    except Exception:
        pass

    edited_paths: set[Path] = {root / rel for rel in actionable_by_file}
    edited_headers: set[Path] = set()
    for rel in actionable_by_file:
        if Path(rel).suffix.lower() in UEC.HEADER_SUFFIXES:
            edited_headers.add(root / rel)
    for h_rel in companion_decls_by_header:
        hp = root / h_rel
        edited_paths.add(hp)
        edited_headers.add(hp)

    verify_units_map: dict[str, Any] = {}
    for u_name in sorted(units_set):
        uobj = unit_by_name.get(u_name)
        if uobj is None:
            try:
                uobj = project.resolve_unit(u_name)
            except Exception:
                uobj = None
        if uobj is not None and uobj.base_path is not None:
            verify_units_map[uobj.name] = uobj

    if edited_headers and all_units:
        for iu in UEC.find_header_includer_units(root, edited_headers, all_units):
            verify_units_map[iu.name] = iu

    # Snapshot baseline .text bytes and hexdiff ✓ sets for every unit to verify
    baselines: dict[str, tuple[bytes, str, dict[str, Any]]] = {}
    for u_name in sorted(verify_units_map):
        uobj = verify_units_map[u_name]
        if not uobj.base_path.is_file():
            rc0, _, err0 = run_hexdiff(u_name, root=root, build=True)
            if rc0 == 2 or not uobj.base_path.is_file():
                return {"status": "aborted", "reason": f"baseline build failed on {u_name}: {err0[-300:]}"}
        objread.require_elf(uobj.base_path)
        bt = objread.text_bytes(uobj.base_path)
        if bt is None:
            return {"status": "aborted", "reason": f"could not read baseline .text for {u_name}"}
        _, bhd, _ = run_hexdiff(u_name, root=root, build=False)
        baselines[u_name] = (bt, hashlib.sha256(bt).hexdigest(), FU._hexdiff_summary(bhd))

    # Back up every file we will modify
    backups: dict[Path, bytes] = {}
    for fp in sorted(edited_paths):
        if fp.is_file():
            backups[fp] = fp.read_bytes()

    def _rollback(reason: str) -> dict[str, Any]:
        FU._restore_backups(backups, root)
        for u_name in sorted(verify_units_map):
            run_hexdiff(u_name, root=root, build=True)
        return {
            "status": "reverted",
            "units": sorted(units_set),
            "reason": reason,
        }

    # Apply rewrites to each edited file
    edit_stats: dict[str, dict[str, int]] = {}
    for rel, rows in sorted(actionable_by_file.items()):
        fp = root / rel
        if not fp.is_file():
            continue
        raw_bytes = fp.read_bytes()
        raw_text = raw_bytes.decode("latin-1")
        closure = _compute_file_include_closure(rel, raw_text, index, all_headers)
        occs_map, decls_map = scan_file_occurrences(raw_text, rel, index)

        span_edits: list[SpanEdit] = []
        decls_to_remove: list[DeclRecord] = []
        includes_to_add: list[str] = []

        for row in rows:
            sym = str(row["symbol"])
            dem = demangle(sym)
            if dem is None:
                continue
            member, m_guards, _ = _match_header_member(dem, index, closure, rel)
            if member is None or m_guards:
                continue
            if row.get("include_needed") and row.get("include_spelling"):
                includes_to_add.append(str(row["include_spelling"]))
            for occ in occs_map.get(sym, []):
                if occ.kind == "call":
                    se, _rw = build_call_span_edits(occ, member, raw_text)
                    span_edits.extend(se)
                elif occ.kind == "addr_of":
                    se, _rw = build_addr_of_span_edits(occ, member)
                    span_edits.extend(se)
            decls_to_remove.extend(decls_map.get(sym, []))

        new_text, stats = patch_file_text(raw_text, span_edits, decls_to_remove, includes_to_add)
        fp.write_bytes(new_text.encode("latin-1"))
        edit_stats[rel] = stats

    # Apply companion-header unused decl removals
    for h_rel, dlist in sorted(companion_decls_by_header.items()):
        hp = root / h_rel
        if not hp.is_file() or h_rel in actionable_by_file:
            continue
        raw_text = hp.read_bytes().decode("latin-1")
        new_text, stats = patch_file_text(raw_text, [], dlist, [])
        hp.write_bytes(new_text.encode("latin-1"))
        edit_stats[h_rel] = stats

    # 1. Verify .text byte-identity & ✓ parity on every edited TU + every transitive header includer
    verified_units: list[str] = []
    for u_name in sorted(verify_units_map):
        uobj = verify_units_map[u_name]
        rc, hd, stderr = run_hexdiff(u_name, root=root, build=True)
        if rc == 2 or hd is None:
            return _rollback(f"compile error on {u_name}: {stderr.strip()[-400:]}")
        objread.require_elf(uobj.base_path)
        after_text = objread.text_bytes(uobj.base_path)
        before_text, before_sha, before_stats = baselines[u_name]
        if after_text != before_text:
            after_sha = hashlib.sha256(after_text).hexdigest()[:12] if after_text is not None else "None"
            return _rollback(f".text changed on {u_name} ({before_sha[:12]} -> {after_sha})")
        after_stats = FU._hexdiff_summary(hd)
        lost = sorted(before_stats["check_syms"] - after_stats["check_syms"])
        if lost:
            return _rollback(f"lost ✓ on {u_name}: {lost[:5]}")
        if baseline_report:
            rep_lost = UEC.check_report_parity(u_name, hd, baseline_report)
            if rep_lost:
                return _rollback(f"report baseline regression on {u_name}: {rep_lost[:5]}")
        verified_units.append(u_name)

    # 2. Full build (0 FAILED)
    fb_rc, fb_log = run_full_build(root, region)
    if fb_rc != 0:
        return _rollback(f"full build failed (rc={fb_rc}): {fb_log.strip()[-400:]}")

    # 3. Link-gate
    lg_rc, lg_msg = run_link_gate(root, region)
    if lg_rc != 0:
        return _rollback(f"link-gate failed (rc={lg_rc}): {lg_msg}")

    # 4. Whole-tree ✓ parity against build/<region>/checkpoints/report_last.json
    if baseline_report:
        report_path = root / "build" / region / "report.json"
        tree_lost = check_whole_tree_report_parity(report_path, baseline_report)
        if tree_lost:
            return _rollback(f"whole-tree report parity regression ({len(tree_lost)} lost): {tree_lost[:5]}")

    return {
        "status": "applied",
        "units": sorted(units_set),
        "files_edited": sorted(edit_stats.keys()),
        "edit_stats": edit_stats,
        "verified_units": verified_units,
        "text_identical": True,
        "full_build_ok": True,
        "link_gate_ok": True,
        "whole_tree_parity_ok": True,
    }


# ---------------------------------------------------------------------------
# CLI & summary formatting
# ---------------------------------------------------------------------------

def format_summary(plan: Mapping[str, Any]) -> str:
    s = plan["summary"]
    lines = [
        f"unpremangle plan (region={plan['region']}, allow_inline_headers={plan['allow_inline_headers']}):",
        f"  unique premangled symbols : {s['unique_symbols_seen']} "
        f"(demangled={s['unique_demangled']}, special_non_func={s['unique_special_non_function']}, "
        f"unparseable={s['unique_unparseable']})",
        f"  (file, sym) entries       : total={s['entries_total']}  convertible={s['entries_convertible']}  guarded={s['entries_guarded']}",
        f"  premangled hits           : total={s['hits_total']}  convertible={s['hits_convertible']}  guarded={s['hits_guarded']}",
        f"  rewrites / decls retired  : calls/addrs={s['calls_rewritten']}, decls={s['decls_removed']}, "
        f"mangled_c={s['mangled_c_retired']}, units={s['units_with_convertible']}, files={s['files_with_convertible']}",
        f"  non-static addr-of reports: {s['address_of_nonstatic_reports']}",
        "\nBy library:",
    ]
    for lib, d in sorted(s["by_lib"].items()):
        lines.append(
            f"  {lib:15s}: hits={d['hits_total']:4d} (conv={d['hits_convertible']:4d}, guard={d['hits_guarded']:4d})  "
            f"entries={d['entries_convertible']:4d}/{d['entries_total']:4d}  "
            f"decls={d['decls_removed']:4d}  mangled_c={d['mangled_c_retired']:4d}"
        )
    lines.append("\nGuarded by primary reason (entries / hits):")
    for g, cnt in sorted(s["guard_entries_primary"].items(), key=lambda kv: (-s["guard_hits_primary"].get(kv[0], 0), -kv[1], kv[0])):
        hcnt = s["guard_hits_primary"].get(g, 0)
        all_cnt = s["guard_entries_all"].get(g, 0)
        lines.append(f"  {g:30s}: entries={cnt:4d} (all={all_cnt:4d})  hits={hcnt:4d}")
    return "\n".join(lines)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--dry", action="store_true", help="Plan only; write JSON and summary (default)")
    mode.add_argument("--apply", action="store_true", help="Apply rewrites to --units with full verification")
    ap.add_argument("--out", type=Path, default=DEFAULT_PLAN_OUT, help="Dry-run plan JSON path")
    ap.add_argument("--plan", type=Path, default=None, help="Existing plan JSON to consume in --apply mode")
    ap.add_argument("--units", type=str, default=None, help="Comma-separated unit names or source paths")
    ap.add_argument("--region", type=str, default="us", help="Primary region (default: us)")
    ap.add_argument("--allow-inline-headers", action="store_true", help="Also allow rewriting calls whose header member has an inline body")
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
            allow_inline_headers=args.allow_inline_headers,
        )
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
        print(format_summary(plan))
        print(f"\nwrote {args.out}")
        return 0

    if not units_filter:
        ap.error("--apply requires --units <u1,u2,...>")

    plan = None
    if args.plan and args.plan.is_file():
        plan = json.loads(args.plan.read_text(encoding="utf-8"))

    baseline_path = ROOT / "build" / args.region / "checkpoints" / "report_last.json"
    baseline_report = UEC.load_report_baseline(baseline_path) if baseline_path.is_file() else None
    res = apply_units(
        sorted(units_filter),
        project=project,
        region=args.region,
        plan=plan,
        allow_inline_headers=args.allow_inline_headers,
        baseline_report=baseline_report,
    )
    print(json.dumps(res, indent=2))
    return 0 if res.get("status") in ("applied", "no_convertible_rows") else 1


if __name__ == "__main__":
    sys.exit(main())
