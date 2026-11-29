#!/usr/bin/env python3
"""Convert game-code ``extern "C"`` functions to C++ linkage without changing codegen.

Xenoblade Wii's retail DOL is stripped: unmangled placeholder names in
``config/*/symbols.txt`` for ``kyoshin`` and ``monolib`` C++ TUs exist only
from dtk splitting and earlier passes.  Removing ``extern "C"`` from a
game-code function's definition and from all of its declarations across the
tree, then renaming its ``config/{us,eu,jp}/symbols.txt`` and
``tools/coop/targets.json`` entries to the actual MWCC-mangled symbol read from
the compiled ``.o``, retires ``extern "C"`` smell debt with zero codegen
change.

Key invariants:
  * **Never hand-mangles.**  In ``--apply`` mode, each converted function's new
    MWCC symbol name is read directly from the rebuilt ``.o`` ELF symbol table
    by matching ``(section_name, st_value, st_size)`` against the pre-edit
    ``.o`` after confirming byte-identical ``.text`` via
    ``tools/coop/lib/objread.py``.
  * **Guards** exclude:
      - real C libraries (``CriWare/``, ``RVL_SDK/``, ``PowerPC_EABI_Support/``,
        and ``.c`` TUs such as ``monolib/src/vm/yvm2.c``)
      - authoritative C++ middleware (``nw4r/``)
      - data symbols (non-function / non-``.text`` entries)
      - pre-mangled names (``__ct__``, ``__dt__``, ``foo__6CClassFv``) and
        ``sinit_*`` placeholders (would double-mangle; route to class conversion)
      - names referenced from any ``.c`` or ``.s``/``.S`` file (comments and
        strings stripped) or declared in a header included by any ``.c`` file
      - names referenced in ``tools/postprocess_reloc_names.py``,
        ``configure.py``, or ``config/*/splits.txt``
      - symbols missing from ``config/us/symbols.txt`` or appearing >1x in any
        region's ``symbols.txt`` (ambiguous ``scope:local`` collisions)
      - definitions inside namespaces, ``asm`` functions, or multi-definition
        symbols
      - cross-TU/header declarations whose normalized parameter signature
        disagrees with the definition (would break C++ linkage)
      - multi-statement declaration lines or preprocessor-split ``extern "C"``
        blocks
      - optional ``--exclude-plugins`` guard for ``kyoshin/plugin/*`` (off by
        default because retail ``symbols.txt`` proves plugins such as
        ``pluginPad``/``pluginWait``/``pluginGame`` use C++ linkage).
  * **Atomic verification & rollback.**  Builds exclusively through
    ``tools/coop/hexdiff.py`` (repo-wide build lock), checks ``.text`` SHA-256
    identity on the defining TU and every modified caller TU, verifies zero
    ``✓`` regressions, and restores all modified files on any failure.

Usage:
  .venv/bin/python3 tools/coop/unextern_c.py --dry --out /tmp/xb/smells/unextern_plan.json
  .venv/bin/python3 tools/coop/unextern_c.py --apply --units main/kyoshin/CPresentWin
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
from tools.coop.lib import objread  # noqa: E402
from tools.coop.lib.config import load_config  # noqa: E402
from tools.coop.lib.project import Project  # noqa: E402
from tools.ppc_equivalence.elf_symbols import list_code_functions  # noqa: E402

DEFAULT_PLAN_OUT = Path("/tmp/xb/smells/unextern_plan.json")

# Game C++ roots scanned for convertible extern "C" function definitions.
GAME_DEF_ROOTS = ("src/kyoshin", "libs/monolib/src", "libs/nw4r/src")
# All source/header roots scanned for declarations and C/asm references.
ALL_SCAN_ROOTS = (
    "src",
    "include",
    "libs/monolib",
    "libs/nw4r",
    "libs/CriWare",
    "libs/RVL_SDK",
    "libs/PowerPC_EABI_Support",
)

SOURCE_CPP_SUFFIXES = (".cpp", ".cc", ".cxx", ".cp")
HEADER_SUFFIXES = (".h", ".hpp", ".hh", ".hxx")
C_AND_ASM_SUFFIXES = (".c", ".s", ".S")

_CTRL_KEYWORDS = frozenset({
    "if", "else", "for", "while", "switch", "return", "case", "goto",
    "sizeof", "typedef", "using", "throw", "new", "delete", "catch", "do",
    "struct", "class", "enum", "union", "namespace",
    "__declspec", "__attribute__", "asm", "__asm", "__asm__",
})

_TYPE_SPEC = (
    r"(?:extern\s+\"C\"\s+|extern\s+|static\s+|inline\s+|__inline\s+|"
    r"virtual\s+|asm\s+|__asm\s+|__asm__\s+|"
    r"__declspec\s*\([^)]*\)\s+|__attribute__\s*\(\([^)]*\)\)\s+|"
    r"DECOMP_[A-Z0-9_]+\s+|"
    r"const\s+|volatile\s+|unsigned\s+|signed\s+|"
    r"struct\s+|class\s+|enum\s+)*"
)
_RET_TYPE = r"(?:[A-Za-z_][\w:<>]*(?:\s*[\*&])*)"

_DEF_OR_DECL_HEAD_RE = re.compile(
    r"^[ \t]*"
    + _TYPE_SPEC
    + _RET_TYPE
    + r"\s+(?:[\*&]\s*)?(?<!::)([A-Za-z_]\w*)\s*\("
)
_EXTC_BLOCK_OPEN_RE = re.compile(r'\bextern\s+"C"\s*\{')
_EXTC_INLINE_RE = re.compile(r'\bextern\s+"C"(?!\s*\{)')
_ASM_KW_RE = re.compile(r"\b(?:asm|__asm|__asm__)\b")
_INCLUDE_RE = re.compile(r'^[ \t]*#[ \t]*include[ \t]*[<"]([^>"]+)[>"]', re.M)
_IDENT_RE = re.compile(r"[A-Za-z_]\w*")
_SINIT_RE = re.compile(r"^_*sinit_(eu_|jp_|us_)?[0-9A-Fa-f]{8}$")
_SPECIAL_MANGLE_PREFIXES = (
    "__ct__", "__dt__", "__vt__", "__RTTI__", "__op", "__sinit_", "__arraydtor",
)

# Canonical typedef equivalence for MWCC/Wii signature comparison.
# Under include/types.h on MWCC Wii: s32 == signed long, u32 == unsigned long,
# s16 == short, u16 == unsigned short, s8 == signed char, u8 == unsigned char,
# f32 == float, f64 == double, BOOL == int, UNKTYPE == void.
_TYPE_ALIASES: dict[str, str] = {
    "u8": "unsigned char",
    "s8": "signed char",
    "u16": "unsigned short",
    "s16": "short",
    "u32": "unsigned long",
    "s32": "long",
    "u64": "unsigned long long",
    "s64": "long long",
    "f32": "float",
    "f64": "double",
    "BOOL": "int",
    "signed int": "int",
    "signed short": "short",
    "signed short int": "short",
    "short int": "short",
    "unsigned short int": "unsigned short",
    "signed long": "long",
    "signed long int": "long",
    "long int": "long",
    "unsigned long int": "unsigned long",
    "signed long long": "long long",
    "signed long long int": "long long",
    "long long int": "long long",
    "unsigned long long int": "unsigned long long",
    "unsigned": "unsigned int",
    "signed": "int",
    "VMThread": "_sVMThread",
    "UNKTYPE": "void",
}


# ---------------------------------------------------------------------------
# Data models
# ---------------------------------------------------------------------------

@dataclass
class ExternCBlock:
    """One ``extern "C" { ... }`` block in a file (0-based inclusive line indices)."""

    open_line: int
    close_line: int
    has_preprocessor: bool = False
    is_ifdef_cplusplus_guard: bool = False


@dataclass
class DeclSite:
    """One declaration of a candidate symbol."""

    path: str  # repo-relative
    start_line: int  # 1-based
    end_line: int  # 1-based inclusive
    style: str  # "inline" | "block" | "standalone" | "plain_cpp"
    param_sig: tuple[str, ...] | None
    raw_params: str
    multi_stmt_line: bool = False
    block_open_line: int | None = None  # 0-based if style == "block"
    block_close_line: int | None = None


@dataclass
class DefSite:
    """One ``extern "C"`` function definition."""

    unit: str
    path: str  # repo-relative
    name: str
    start_line: int  # 1-based
    end_line: int  # 1-based inclusive (body closing brace)
    header_end_line: int  # 1-based inclusive (closing paren / opening brace line)
    style: str  # "inline" | "block" | "standalone"
    is_static: bool
    is_asm: bool
    in_namespace: bool
    param_sig: tuple[str, ...] | None
    raw_params: str
    block_open_line: int | None = None  # 0-based if style == "block"
    block_close_line: int | None = None


@dataclass
class CandidatePlan:
    """Dry-run / apply plan entry for one ``extern "C"`` function definition."""

    unit: str
    source_path: str
    name: str
    def_line: int
    def_style: str
    is_static: bool
    in_plugin_unit: bool
    in_selector_table: bool
    status: str  # "convertible" | "guarded"
    guards: list[str] = field(default_factory=list)
    guard_details: dict[str, Any] = field(default_factory=dict)
    decl_sites: list[dict[str, Any]] = field(default_factory=list)
    affected_files: list[str] = field(default_factory=list)
    mangled_name: str | None = None  # populated ONLY from actual MWCC .o during --apply


# ---------------------------------------------------------------------------
# Comment / string masking and low-level C++ scanning helpers
# ---------------------------------------------------------------------------

def mask_comments_and_strings(text: str) -> str:
    """Blank comments and string/char literals while preserving newlines and length."""
    out = list(text)
    n = len(text)
    i = 0
    in_str = in_char = in_line = in_block = False
    escape = False
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if escape:
            if (in_str or in_char) and ch != "\n":
                out[i] = " "
            escape = False
        elif in_line:
            if ch == "\n":
                in_line = False
            else:
                out[i] = " "
        elif in_block:
            if ch == "*" and nxt == "/":
                out[i] = out[i + 1] = " "
                i += 1
                in_block = False
            elif ch != "\n":
                out[i] = " "
        elif in_str:
            if ch == "\\":
                escape = True
                out[i] = " "
            elif ch == '"':
                in_str = False
                out[i] = " "
            elif ch != "\n":
                out[i] = " "
        elif in_char:
            if ch == "\\":
                escape = True
                out[i] = " "
            elif ch == "'":
                in_char = False
                out[i] = " "
            elif ch != "\n":
                out[i] = " "
        elif ch == "/" and nxt == "/":
            out[i] = out[i + 1] = " "
            i += 1
            in_line = True
        elif ch == "/" and nxt == "*":
            out[i] = out[i + 1] = " "
            i += 1
            in_block = True
        elif ch == '"':
            in_str = True
            out[i] = " "
        elif ch == "'":
            in_char = True
            out[i] = " "
        i += 1
    return "".join(out)


def strip_comments_keep_strings(text: str) -> str:
    """Blank comments (preserving ``extern "C"`` strings and newlines)."""
    out = list(text)
    n = len(text)
    i = 0
    in_str = in_char = in_line = in_block = False
    escape = False
    while i < n:
        ch = text[i]
        nxt = text[i + 1] if i + 1 < n else ""
        if escape:
            escape = False
        elif in_line:
            if ch == "\n":
                in_line = False
            else:
                out[i] = " "
        elif in_block:
            if ch == "*" and nxt == "/":
                out[i] = out[i + 1] = " "
                i += 1
                in_block = False
            elif ch != "\n":
                out[i] = " "
        elif in_str:
            if ch == "\\":
                escape = True
            elif ch == '"':
                in_str = False
        elif in_char:
            if ch == "\\":
                escape = True
            elif ch == "'":
                in_char = False
        elif ch == "/" and nxt == "/":
            out[i] = out[i + 1] = " "
            i += 1
            in_line = True
        elif ch == "/" and nxt == "*":
            out[i] = out[i + 1] = " "
            i += 1
            in_block = True
        elif ch == '"':
            in_str = True
        elif ch == "'":
            in_char = True
        i += 1
    return "".join(out)


def _split_top_level_args(text: str) -> list[str]:
    """Split a C++ parameter list by top-level commas."""
    parts: list[str] = []
    cur: list[str] = []
    p = b = br = ang = 0
    for ch in text:
        if ch == "(":
            p += 1
        elif ch == ")":
            p = max(0, p - 1)
        elif ch == "[":
            b += 1
        elif ch == "]":
            b = max(0, b - 1)
        elif ch == "{":
            br += 1
        elif ch == "}":
            br = max(0, br - 1)
        elif ch == "<":
            ang += 1
        elif ch == ">":
            ang = max(0, ang - 1)
        if ch == "," and p == b == br == ang == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return parts


def normalize_param_type(raw_param: str) -> str | None:
    """Normalize one C++ parameter declaration to a canonical type string.

    Strips parameter names, default values, storage specifiers (``register``),
    and ``struct``/``class``/``enum`` elaborated keywords, and resolves known
    Wii typedef aliases so ``s32 x`` and ``long`` compare equal while ``s32``
    and ``int`` stay distinct (MWCC mangles ``long`` as ``l`` and ``int`` as
    ``i``).  Returns ``None`` if the parameter is unparseable (e.g. complex
    function-pointer declarator).
    """
    s = re.sub(r"\s+", " ", raw_param.strip())
    if not s:
        return ""
    if s == "...":
        return "..."
    # Strip default argument `= ...`
    if "=" in s:
        s = s.split("=", 1)[0].strip()
    # Function pointer parameter like `int (*cb)(int)` — keep normalized form without param name
    if "(*" in s.replace(" ", ""):
        s_fn = re.sub(r"\(\s*\*\s*[A-Za-z_]\w*\s*\)", "(*)", s)
        return re.sub(r"\s+", " ", s_fn).strip()
    # Array parameter `T a[N]` decays to `T*`
    is_array = False
    m_arr = re.search(r"\s*\[[^\]]*\]\s*$", s)
    if m_arr:
        is_array = True
        s = s[: m_arr.start()].strip()
    # Remove leading register/struct/class/enum keywords
    s = re.sub(r"\b(?:register|struct|class|enum)\b", " ", s)
    s = re.sub(r"\s+", " ", s).strip()
    # Separate trailing parameter identifier (if present).
    # Keep pointer/ref/const tokens; if the final token is an identifier that
    # is NOT a type keyword or part of a type, strip it when preceded by `*`,
    # `&`, `>`, or another type token.
    _TYPE_KEYWORDS = frozenset({
        "void", "bool", "char", "short", "int", "long", "float", "double",
        "signed", "unsigned", "const", "volatile", "wchar_t",
    })
    # Canonicalize spacing around * and &
    s = re.sub(r"\s*([*&])\s*", r" \1 ", s)
    toks = [t for t in s.split() if t]
    if not toks:
        return None
    if len(toks) >= 2:
        last = toks[-1]
        prev = toks[-2]
        if (
            re.fullmatch(r"[A-Za-z_]\w*", last)
            and last not in _TYPE_KEYWORDS
            and (
                prev in ("*", "&", "const", "volatile")
                or prev in _TYPE_KEYWORDS
                or re.fullmatch(r"[A-Za-z_][\w:<>]*", prev)
            )
        ):
            # Only keep `last` when it is the type name after a bare `const`/`volatile`
            # (e.g. `const Foo` or `volatile Bar`, with no prior type token).
            if prev in ("const", "volatile") and len(toks) == 2:
                pass
            elif prev in ("const", "volatile") and len(toks) >= 3 and toks[-3] not in ("*", "&") and toks[-3] not in _TYPE_KEYWORDS:
                pass
            else:
                toks.pop()
    if is_array:
        toks.append("*")

    # Drop top-level cv-qualifiers (on by-value params or after final `*`)
    if "*" not in toks and "&" not in toks:
        toks = [t for t in toks if t != "const"]
    else:
        while toks and toks[-1] == "const":
            toks.pop()

    # Split into base type (before first `*` or `&`) and pointer/ref suffix.
    split_i = len(toks)
    for idx, t in enumerate(toks):
        if t in ("*", "&"):
            split_i = idx
            break
    base_toks = toks[:split_i]
    suffix_toks = toks[split_i:]

    # Pull out leading/trailing `const` on base_toks (pointee const)
    has_pointee_const = False
    if suffix_toks:
        if "const" in base_toks:
            has_pointee_const = True
            base_toks = [t for t in base_toks if t != "const"]

    base_str = " ".join(base_toks).strip()
    if not base_str:
        return None
    base_str = _TYPE_ALIASES.get(base_str, base_str)
    # Strip leading `::`
    if base_str.startswith("::"):
        base_str = base_str[2:]

    prefix = "const " if has_pointee_const else ""
    suffix = "".join(suffix_toks)
    return f"{prefix}{base_str}{suffix}".strip()


def normalize_param_list(raw_params: str) -> tuple[str, ...] | None:
    """Normalize a full parenthesized parameter list ``(a, b)`` -> tuple of canonical types."""
    inner = re.sub(r"\s+", " ", raw_params.strip())
    if inner == "" or inner == "void":
        return ()
    out: list[str] = []
    for p in _split_top_level_args(inner):
        norm = normalize_param_type(p)
        if norm is None:
            return None
        if norm:
            out.append(norm)
    return tuple(out)


def find_extern_c_blocks(clean_lines: Sequence[str], raw_lines: Sequence[str] | None = None) -> list[ExternCBlock]:
    """Locate all ``extern "C" { ... }`` blocks with brace-matched close lines."""
    blocks: list[ExternCBlock] = []
    n = len(clean_lines)
    i = 0
    while i < n:
        line = clean_lines[i]
        m = _EXTC_BLOCK_OPEN_RE.search(line)
        if not m:
            i += 1
            continue
        # Count brace balance starting from the `{` in `extern "C" {`
        depth = 0
        has_pp = False
        close_idx: int | None = None
        for j in range(i, n):
            chunk = clean_lines[j][m.start():] if j == i else clean_lines[j]
            if j > i and clean_lines[j].lstrip().startswith("#"):
                has_pp = True
            depth += chunk.count("{") - chunk.count("}")
            if depth <= 0:
                close_idx = j
                break
        if close_idx is None:
            i += 1
            continue
        is_guard = False
        if i > 0 and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[i - 1]):
            is_guard = True
        # Recompute has_preprocessor excluding the standard #ifdef __cplusplus / #endif guard lines
        # immediately adjacent to `extern "C" {` and `}`.
        if is_guard:
            guard_pp_lines = {i + 1, close_idx - 1}
            has_pp = any(
                clean_lines[j].lstrip().startswith("#")
                for j in range(i + 1, close_idx)
                if j not in guard_pp_lines
            )
        blocks.append(ExternCBlock(
            open_line=i,
            close_line=close_idx,
            has_preprocessor=has_pp,
            is_ifdef_cplusplus_guard=is_guard,
        ))
        i = close_idx + 1
    return blocks


def _block_for_line(blocks: Sequence[ExternCBlock], idx: int) -> ExternCBlock | None:
    for b in blocks:
        if b.open_line < idx < b.close_line:
            return b
    return None


def _namespace_depth_per_line(clean_lines: Sequence[str]) -> list[int]:
    """Approximate namespace brace nesting depth at the start of each line."""
    ns_stack: list[int] = []  # brace depths at which a namespace opened
    depth = 0
    out: list[int] = []
    ns_re = re.compile(r"\bnamespace\b[^{;]*\{")
    for line in clean_lines:
        out.append(len(ns_stack))
        if ns_re.search(line) and not re.search(r"\busing\s+namespace\b", line):
            ns_stack.append(depth)
        depth += line.count("{") - line.count("}")
        while ns_stack and depth <= ns_stack[-1]:
            ns_stack.pop()
    return out


def _extract_balanced_parens(lines: Sequence[str], start_idx: int, open_col: int) -> tuple[str, int, int] | None:
    """Starting at ``lines[start_idx][open_col] == '('``, return ``(inner, end_line, close_col)``."""
    depth = 0
    buf: list[str] = []
    n = len(lines)
    for j in range(start_idx, min(start_idx + 12, n)):
        line = lines[j]
        c0 = open_col if j == start_idx else 0
        for col in range(c0, len(line)):
            ch = line[col]
            if ch == "(":
                if depth > 0:
                    buf.append(ch)
                depth += 1
            elif ch == ")":
                depth -= 1
                if depth == 0:
                    return "".join(buf), j, col
                buf.append(ch)
            else:
                if depth > 0:
                    buf.append(ch)
        if depth > 0:
            buf.append(" ")
    return None


def _find_body_close(clean_lines: Sequence[str], open_line: int, open_col: int) -> int | None:
    """Return 0-based closing brace line index starting at ``clean_lines[open_line][open_col] == '{'``."""
    depth = 0
    for j in range(open_line, len(clean_lines)):
        seg = clean_lines[j][open_col:] if j == open_line else clean_lines[j]
        depth += seg.count("{") - seg.count("}")
        if depth <= 0:
            return j
    return None


def find_extern_c_defs_in_file(
    raw_text: str, *, unit: str, rel_path: str
) -> list[DefSite]:
    """Find every ``extern "C"`` function definition in a C++ source file."""
    clean_text = strip_comments_keep_strings(raw_text)
    clean_lines = clean_text.split("\n")
    blocks = find_extern_c_blocks(clean_lines)
    ns_depths = _namespace_depth_per_line(clean_lines)

    defs: list[DefSite] = []
    n = len(clean_lines)
    i = 0
    brace_depth = 0
    while i < n:
        line = clean_lines[i]
        blk = _block_for_line(blocks, i)
        # Expected top-level brace depth for a function definition
        expected_depth = (1 if blk is not None else 0) + ns_depths[i]
        # Note: if `extern "C" {` opens on this line, just update depth and move on.
        if _EXTC_BLOCK_OPEN_RE.search(line):
            brace_depth += line.count("{") - line.count("}")
            i += 1
            continue

        is_inline_extc = bool(_EXTC_INLINE_RE.search(line))
        is_standalone_prev = (
            i > 0 and clean_lines[i - 1].strip() == 'extern "C"'
        )
        is_extc = is_inline_extc or is_standalone_prev or (blk is not None)

        if is_extc and brace_depth == expected_depth:
            # Skip data/typedef/preprocessor lines
            s = line.strip()
            if s and not s.startswith("#") and "(" in line:
                m = _DEF_OR_DECL_HEAD_RE.match(line)
                if m:
                    name = m.group(1)
                    first_tok = s.split()[0]
                    if first_tok not in _CTRL_KEYWORDS and name not in _CTRL_KEYWORDS:
                        open_paren_col = m.end() - 1
                        # Ensure it is not a function-pointer variable `ret (*name)(...)`
                        prefix_before_name = line[: m.start(1)]
                        if not re.search(r"\(\s*\*\s*$", prefix_before_name):
                            parsed = _extract_balanced_parens(clean_lines, i, open_paren_col)
                            if parsed is not None:
                                inner_params, end_paren_ln, end_paren_col = parsed
                                # Look ahead from `)` for `{` before `;`
                                open_brace_ln = None
                                open_brace_col = None
                                for j in range(end_paren_ln, min(end_paren_ln + 5, n)):
                                    tail = clean_lines[j][end_paren_col + 1:] if j == end_paren_ln else clean_lines[j]
                                    base_c = (end_paren_col + 1) if j == end_paren_ln else 0
                                    semi = tail.find(";")
                                    br = tail.find("{")
                                    if br != -1 and (semi == -1 or br < semi):
                                        open_brace_ln = j
                                        open_brace_col = base_c + br
                                        break
                                    if semi != -1:
                                        break
                                if open_brace_ln is not None and open_brace_col is not None:
                                    body_close = _find_body_close(clean_lines, open_brace_ln, open_brace_col)
                                    if body_close is not None:
                                        if is_inline_extc:
                                            style = "inline"
                                        elif is_standalone_prev:
                                            style = "standalone"
                                        else:
                                            style = "block"
                                        head_text = " ".join(clean_lines[i: end_paren_ln + 1])
                                        is_static = bool(re.search(r"\bstatic\b", head_text[: head_text.find("(")]))
                                        is_asm = bool(_ASM_KW_RE.search(head_text[: head_text.find("(")]))
                                        defs.append(DefSite(
                                            unit=unit,
                                            path=rel_path,
                                            name=name,
                                            start_line=i + 1,
                                            end_line=body_close + 1,
                                            header_end_line=open_brace_ln + 1,
                                            style=style,
                                            is_static=is_static,
                                            is_asm=is_asm,
                                            in_namespace=(ns_depths[i] > 0),
                                            param_sig=normalize_param_list(inner_params),
                                            raw_params=re.sub(r"\s+", " ", inner_params.strip()),
                                            block_open_line=blk.open_line if blk is not None else None,
                                            block_close_line=blk.close_line if blk is not None else None,
                                        ))
                                        # Advance past body, keeping brace_depth accurate
                                        for k in range(i, body_close + 1):
                                            brace_depth += clean_lines[k].count("{") - clean_lines[k].count("}")
                                        i = body_close + 1
                                        continue

        brace_depth += line.count("{") - line.count("}")
        i += 1
    return defs


def find_decls_in_file(
    raw_text: str, *, rel_path: str, target_names: set[str]
) -> dict[str, list[DeclSite]]:
    """Find all function prototype declarations for *target_names* in one file."""
    found_tokens = set(_IDENT_RE.findall(raw_text)) & target_names
    if not found_tokens:
        return {}
    clean_text = strip_comments_keep_strings(raw_text)
    clean_lines = clean_text.split("\n")
    blocks = find_extern_c_blocks(clean_lines)

    out: dict[str, list[DeclSite]] = collections.defaultdict(list)
    n = len(clean_lines)
    # Match declarations even if multiple sit on one line (after `;`)
    decl_cand_re = re.compile(
        r"(?:^|[;{])[ \t]*"
        + _TYPE_SPEC
        + _RET_TYPE
        + r"\s+(?:[\*&]\s*)?(?<!::)([A-Za-z_]\w*)\s*\("
    )
    for i, line in enumerate(clean_lines):
        if "(" not in line:
            continue
        line_hits = set(_IDENT_RE.findall(line)) & found_tokens
        if not line_hits:
            continue
        blk = _block_for_line(blocks, i)
        is_inline_extc = bool(_EXTC_INLINE_RE.search(line))
        is_standalone_prev = (
            i > 0 and clean_lines[i - 1].strip() == 'extern "C"'
        )
        for m in decl_cand_re.finditer(line):
            name = m.group(1)
            if name not in line_hits:
                continue
            seg_start = m.start() + (1 if line[m.start()] in ";{" else 0)
            seg_head = line[seg_start: m.start(1)].strip()
            first_tok = seg_head.split()[0] if seg_head else ""
            if first_tok in _CTRL_KEYWORDS or name in _CTRL_KEYWORDS:
                continue
            if re.search(r"\(\s*\*\s*$", seg_head):
                continue
            open_paren_col = m.end() - 1
            parsed = _extract_balanced_parens(clean_lines, i, open_paren_col)
            if parsed is None:
                continue
            inner_params, end_paren_ln, end_paren_col = parsed
            # Check for `;` before `{`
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
            if blk is not None:
                style = "block"
            elif is_inline_extc:
                style = "inline"
            elif is_standalone_prev:
                style = "standalone"
            else:
                style = "plain_cpp"
            # Multi-statement line check: more than one `;` on line i..semi_ln
            multi_stmt = (
                line.count(";") > 1
                or (semi_ln > i and clean_lines[semi_ln].count(";") > 1)
                or m.start() > 0
            )
            out[name].append(DeclSite(
                path=rel_path,
                start_line=i + 1,
                end_line=semi_ln + 1,
                style=style,
                param_sig=normalize_param_list(inner_params),
                raw_params=re.sub(r"\s+", " ", inner_params.strip()),
                multi_stmt_line=multi_stmt,
                block_open_line=blk.open_line if blk is not None else None,
                block_close_line=blk.close_line if blk is not None else None,
            ))
    return out


# ---------------------------------------------------------------------------
# Repository-wide C/asm and header-include guard scanners
# ---------------------------------------------------------------------------

def collect_c_asm_refs_and_headers(root: Path) -> tuple[set[str], set[str]]:
    """Return ``(c_or_asm_tokens, headers_included_by_c)``.

    * ``c_or_asm_tokens``: identifiers appearing in CODE (comments and strings
      masked!) of any ``.c``, ``.s``, or ``.S`` file under ``ALL_SCAN_ROOTS``.
    * ``headers_included_by_c``: repo-relative paths of headers directly or
      transitively ``#include``d by any ``.c`` file.
    """
    c_tokens: set[str] = set()
    # Map header suffix/tail -> list of repo-relative paths for include resolution
    hdr_by_tail: dict[str, list[str]] = collections.defaultdict(list)
    hdr_includes: dict[str, list[str]] = {}
    c_direct_includes: list[str] = []

    for scan_root in ALL_SCAN_ROOTS:
        base = root / scan_root
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or ".ctx." in p.name:
                continue
            suf = p.suffix
            rel = str(p.relative_to(root))
            if suf in C_AND_ASM_SUFFIXES:
                try:
                    raw = p.read_text(encoding="utf-8", errors="replace")
                except OSError:
                    continue
                masked = mask_comments_and_strings(raw)
                if suf == ".c":
                    # Ignore struct/union member accesses (`.field`, `->field`)
                    # so common field names do not cause false C-reference blocks.
                    for m_id in re.finditer(r"(?<!\.)(?<!->)\b([A-Za-z_]\w*)\b", masked):
                        c_tokens.add(m_id.group(1))
                    c_direct_includes.extend(_INCLUDE_RE.findall(raw))
                else:
                    c_tokens.update(_IDENT_RE.findall(masked))
            elif suf.lower() in HEADER_SUFFIXES:
                parts = Path(rel).parts
                for k in range(len(parts)):
                    tail = "/".join(parts[k:])
                    hdr_by_tail[tail].append(rel)
                try:
                    raw = p.read_text(encoding="utf-8", errors="replace")
                except OSError:
                    continue
                hdr_includes[rel] = _INCLUDE_RE.findall(raw)

    # BFS from C-file includes through header includes
    c_headers: set[str] = set()
    queue = collections.deque(c_direct_includes)
    seen_inc: set[str] = set()
    while queue:
        inc = queue.popleft().replace("\\", "/")
        if inc in seen_inc:
            continue
        seen_inc.add(inc)
        for rel in hdr_by_tail.get(inc, ()):
            if rel not in c_headers:
                c_headers.add(rel)
                for nxt in hdr_includes.get(rel, ()):
                    if nxt not in seen_inc:
                        queue.append(nxt)
    return c_tokens, c_headers


def load_config_protected_symbols(root: Path) -> set[str]:
    """Collect symbol names referenced in UNIT_RULES, configure.py, or splits.txt."""
    protected = FU.load_unit_rule_symbols(root / "tools" / "postprocess_reloc_names.py")
    cfg = root / "configure.py"
    if cfg.is_file():
        protected.update(re.findall(r'"([A-Za-z_]\w*)"', cfg.read_text(encoding="utf-8", errors="replace")))
    for reg in ("us", "eu", "jp"):
        sp = root / "config" / reg / "splits.txt"
        if sp.is_file():
            # splits.txt rarely names symbols, mostly section ranges, but check `symbol:` / quoted refs
            txt = sp.read_text(encoding="utf-8", errors="replace")
            protected.update(re.findall(r"\bsymbol:([A-Za-z_]\w*)", txt))
    return protected


def _is_premangled(name: str) -> bool:
    if name.startswith(_SPECIAL_MANGLE_PREFIXES):
        return True
    return FU.is_mangled_mwcc(name)


def _is_in_selector_table(raw_text: str, name: str) -> bool:
    """True if *name* is referenced in a VM plugin PluginFuncData / OCSelector table."""
    pat = re.compile(r"\{\s*\"[^\"]+\"\s*,\s*(?:\([^)]*\)\s*)?" + re.escape(name) + r"\b")
    return bool(pat.search(raw_text))


# ---------------------------------------------------------------------------
# Pure source patching primitives (testable on strings, no disk I/O)
# ---------------------------------------------------------------------------

def patch_remove_extern_c_from_file(
    lines: list[str],
    target_names: set[str],
    *,
    def_lines: Mapping[str, int] | None = None,
    decl_sites: Sequence[DeclSite] = (),
) -> tuple[list[str], int, list[str]]:
    """Remove ``extern "C"`` from *target_names* definitions & declarations in one file.

    Strategies:
      1. Inline ``extern "C" `` prefix -> stripped in place (line-neutral).
      2. Standalone ``extern "C"`` line immediately preceding -> blanked
         (line-neutral).
      3. ``extern "C" { ... }`` block:
         - If EVERY top-level item inside the block is being converted, blank
           the opening ``extern "C" {`` and closing ``}`` lines (line-neutral).
         - Otherwise (mixed block of converted declarations and kept data /
           guarded declarations): move the converted declaration lines to
           immediately after the block's closing ``}`` (no new ``extern "C"``
           blocks created; file-scope order preserved!).

    Returns ``(new_lines, edit_count, warnings)``.
    """
    if not target_names:
        return list(lines), 0, []

    new_lines = list(lines)
    clean_lines = strip_comments_keep_strings("\n".join(new_lines)).split("\n")
    blocks = find_extern_c_blocks(clean_lines)
    edits = 0
    warnings: list[str] = []

    # Track which blocks have converted items inside them.
    block_converted_ranges: dict[tuple[int, int], list[tuple[int, int, str]]] = collections.defaultdict(list)
    block_has_def_inside: set[tuple[int, int]] = set()

    # 1. Patch definitions
    for name, ln1 in (def_lines or {}).items():
        if name not in target_names:
            continue
        idx = ln1 - 1
        if idx < 0 or idx >= len(new_lines):
            continue
        blk = _block_for_line(blocks, idx)
        if _EXTC_INLINE_RE.search(clean_lines[idx]):
            updated = re.sub(r'\bextern\s+"C"\s+', "", new_lines[idx], count=1)
            if updated != new_lines[idx]:
                new_lines[idx] = updated
                edits += 1
        elif idx > 0 and clean_lines[idx - 1].strip() == 'extern "C"':
            new_lines[idx - 1] = ""
            edits += 1
        elif blk is not None:
            key = (blk.open_line, blk.close_line)
            block_has_def_inside.add(key)
            # Body span tracked for unwrap check
            block_converted_ranges[key].append((idx, idx, "def"))

    # 2. Patch declarations
    seen_decl_spans: set[tuple[int, int]] = set()
    for ds in decl_sites:
        s_idx = ds.start_line - 1
        e_idx = ds.end_line - 1
        if (s_idx, e_idx) in seen_decl_spans:
            continue
        seen_decl_spans.add((s_idx, e_idx))
        if ds.style == "plain_cpp":
            continue
        if ds.style == "inline":
            updated = re.sub(r'\bextern\s+"C"\s+', "", new_lines[s_idx], count=1)
            if updated != new_lines[s_idx]:
                new_lines[s_idx] = updated
                edits += 1
        elif ds.style == "standalone":
            if s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
                new_lines[s_idx - 1] = ""
                edits += 1
        elif ds.style == "block" and ds.block_open_line is not None and ds.block_close_line is not None:
            key = (ds.block_open_line, ds.block_close_line)
            block_converted_ranges[key].append((s_idx, e_idx, "decl"))

    # 3. Process touched extern "C" { ... } blocks bottom-up so line insertions don't shift earlier blocks.
    for blk in sorted(blocks, key=lambda b: b.open_line, reverse=True):
        key = (blk.open_line, blk.close_line)
        items = block_converted_ranges.get(key)
        if not items:
            continue
        # Determine if ANY unconverted top-level statements remain inside this block.
        # Collect all line indices covered by converted defs or decls.
        covered: set[int] = set()
        for s_idx, e_idx, kind in items:
            if kind == "decl":
                for k in range(s_idx, e_idx + 1):
                    covered.add(k)
            else:
                # Find body closing brace for this def
                open_br = None
                open_col = None
                for k in range(s_idx, min(s_idx + 8, blk.close_line)):
                    bpos = clean_lines[k].find("{")
                    if bpos != -1:
                        open_br = k
                        open_col = bpos
                        break
                if open_br is not None and open_col is not None:
                    bclose = _find_body_close(clean_lines, open_br, open_col)
                    if bclose is not None:
                        for k in range(s_idx, bclose + 1):
                            covered.add(k)
        guard_lines: set[int] = set()
        if blk.is_ifdef_cplusplus_guard:
            if blk.open_line + 1 < blk.close_line and re.search(r"#\s*endif\b", clean_lines[blk.open_line + 1]):
                guard_lines.add(blk.open_line + 1)
            if blk.close_line - 1 > blk.open_line and re.search(r"#\s*if(?:def)?\s+__cplusplus\b", clean_lines[blk.close_line - 1]):
                guard_lines.add(blk.close_line - 1)
        has_other_code = False
        for k in range(blk.open_line + 1, blk.close_line):
            if k in covered or k in guard_lines:
                continue
            if clean_lines[k].strip():
                has_other_code = True
                break

        if not has_other_code:
            # Whole block is converted! Unwrap cleanly (line-neutral).
            for s_idx, _e_idx, _kind in items:
                if _EXTC_INLINE_RE.search(clean_lines[s_idx]):
                    new_lines[s_idx] = re.sub(r'\bextern\s+"C"\s+', "", new_lines[s_idx], count=1)
                elif s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
                    new_lines[s_idx - 1] = ""
            if blk.is_ifdef_cplusplus_guard:
                # Remove #ifdef __cplusplus / extern "C" { / #endif around open & close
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
            edits += len(items)
        else:
            # Mixed block: hoist/sink converted declarations right after closing `}`.
            # (Mixed blocks with definitions inside should already be guarded.)
            if key in block_has_def_inside:
                warnings.append(f"mixed_extern_c_block_with_def:{blk.open_line + 1}")
                continue
            moved_lines: list[str] = []
            # Sort spans top-to-bottom for output order, blank inside block.
            for s_idx, e_idx, _kind in sorted(items, key=lambda x: x[0]):
                for k in range(s_idx, e_idx + 1):
                    moved = re.sub(r'\bextern\s+"C"\s+', "", new_lines[k].lstrip(), count=1)
                    moved_lines.append(moved)
                    new_lines[k] = ""
                if s_idx > 0 and clean_lines[s_idx - 1].strip() == 'extern "C"':
                    new_lines[s_idx - 1] = ""
                edits += 1
            insert_at = blk.close_line + 1
            if blk.is_ifdef_cplusplus_guard and insert_at < len(new_lines) and re.search(r"#\s*endif\b", new_lines[insert_at]):
                insert_at += 1
            new_lines[insert_at:insert_at] = moved_lines

    return new_lines, edits, warnings


# ---------------------------------------------------------------------------
# Compiler-based mangling resolution (NEVER hand-mangles)
# ---------------------------------------------------------------------------

def resolve_mangled_names_from_elf(
    before_funcs: Sequence[Any],
    after_funcs: Sequence[Any],
    converted_names: set[str],
) -> tuple[dict[str, str], list[str]]:
    """Match pre-edit ``extern "C"`` functions to post-edit MWCC mangled names by ELF offset.

    Each function is matched strictly by ``(section_name, value, size)`` in the
    compiled object (after ``.text`` byte-identity has already been verified).
    Returns ``(rename_map {old: new}, errors)``.
    """
    before_by_name: dict[str, list[Any]] = collections.defaultdict(list)
    for fn in before_funcs:
        before_by_name[fn.name].append(fn)

    after_by_loc: dict[tuple[str, int, int], list[Any]] = collections.defaultdict(list)
    for fn in after_funcs:
        after_by_loc[(fn.section_name, fn.value, fn.size)].append(fn)

    renames: dict[str, str] = {}
    errors: list[str] = []
    for old_name in sorted(converted_names):
        b_hits = before_by_name.get(old_name, [])
        if len(b_hits) != 1:
            errors.append(f"{old_name}: expected 1 symbol in pre-edit ELF, found {len(b_hits)}")
            continue
        bfn = b_hits[0]
        loc = (bfn.section_name, bfn.value, bfn.size)
        a_hits = after_by_loc.get(loc, [])
        if len(a_hits) != 1:
            errors.append(
                f"{old_name}: expected 1 symbol at {loc} in post-edit ELF, found {len(a_hits)} "
                f"({[x.name for x in a_hits]})"
            )
            continue
        new_name = a_hits[0].name
        if new_name == old_name:
            errors.append(f"{old_name}: symbol stayed unmangled after removing extern \"C\" (still declared extern \"C\" in an included header?)")
            continue
        if not (new_name.startswith(old_name + "__") or FU.is_mangled_mwcc(new_name)):
            errors.append(f"{old_name}: unexpected post-edit symbol name {new_name!r} at {loc}")
            continue
        renames[old_name] = new_name
    return renames, errors


# ---------------------------------------------------------------------------
# Planner (read-only; produces /tmp/xb/smells/unextern_plan.json)
# ---------------------------------------------------------------------------

def build_plan(
    root: Path,
    *,
    project: Project | None = None,
    region: str = "us",
    exclude_plugins: bool = False,
    units_filter: set[str] | None = None,
) -> dict[str, Any]:
    """Scan the repo and build a complete dry-run plan for extern "C" -> C++ conversion."""
    us_syms = FU.load_symbols_map(root / "config" / region / "symbols.txt")
    other_regions = {
        reg: FU.load_symbols_map(root / "config" / reg / "symbols.txt")
        for reg in ("us", "eu", "jp")
        if reg != region
    }
    protected_syms = load_config_protected_symbols(root)
    c_tokens, c_headers = collect_c_asm_refs_and_headers(root)

    # Map repo-relative source_path -> objdiff unit name
    src_to_unit: dict[str, str] = {}
    if project is not None:
        try:
            for u in project.load_objdiff_units():
                if u.source_path is not None:
                    try:
                        rel = str(u.source_path.relative_to(root))
                    except ValueError:
                        rel = str(u.source_path)
                    src_to_unit[rel] = u.name
        except Exception:
            pass

    # 1. Discover all extern "C" function definitions across game C++ TUs
    all_defs: list[DefSite] = []
    file_raw_cache: dict[str, str] = {}
    for def_root in GAME_DEF_ROOTS:
        base = root / def_root
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*.cpp")):
            if not p.is_file() or ".ctx." in p.name:
                continue
            rel = str(p.relative_to(root))
            unit = src_to_unit.get(rel, rel)
            if units_filter is not None and unit not in units_filter and rel not in units_filter:
                continue
            raw = p.read_text(encoding="utf-8", errors="replace")
            file_raw_cache[rel] = raw
            all_defs.extend(find_extern_c_defs_in_file(raw, unit=unit, rel_path=rel))

    # Count definitions per name
    defs_by_name: dict[str, list[DefSite]] = collections.defaultdict(list)
    for d in all_defs:
        defs_by_name[d.name].append(d)
    target_names = set(defs_by_name.keys())

    # 2. Scan ALL C++ sources and headers for declarations of target_names
    decls_by_name: dict[str, list[DeclSite]] = collections.defaultdict(list)
    if target_names:
        for scan_root in ALL_SCAN_ROOTS:
            base = root / scan_root
            if not base.is_dir():
                continue
            for p in base.rglob("*"):
                if not p.is_file() or ".ctx." in p.name:
                    continue
                suf = p.suffix.lower()
                if suf not in SOURCE_CPP_SUFFIXES and suf not in HEADER_SUFFIXES:
                    continue
                rel = str(p.relative_to(root))
                raw = file_raw_cache.get(rel)
                if raw is None:
                    try:
                        raw = p.read_text(encoding="utf-8", errors="replace")
                    except OSError:
                        continue
                per_file = find_decls_in_file(raw, rel_path=rel, target_names=target_names)
                for nm, ds_list in per_file.items():
                    decls_by_name[nm].extend(ds_list)

    # Pre-compute extern "C" block info for files that have block defs/decls
    block_info_cache: dict[str, list[ExternCBlock]] = {}

    def _get_blocks(rel: str) -> list[ExternCBlock]:
        if rel not in block_info_cache:
            raw = file_raw_cache.get(rel)
            if raw is None:
                raw = (root / rel).read_text(encoding="utf-8", errors="replace")
            clean = strip_comments_keep_strings(raw).split("\n")
            block_info_cache[rel] = find_extern_c_blocks(clean)
        return block_info_cache[rel]

    # Pre-check which block-def blocks contain non-function/other statements
    block_defs_by_key: dict[tuple[str, int, int], list[DefSite]] = collections.defaultdict(list)
    for d in all_defs:
        if d.style == "block" and d.block_open_line is not None and d.block_close_line is not None:
            block_defs_by_key[(d.path, d.block_open_line, d.block_close_line)].append(d)

    # 3. Evaluate guards for each candidate definition
    candidates: list[CandidatePlan] = []
    for d in all_defs:
        guards: list[str] = []
        details: dict[str, Any] = {}
        name = d.name
        in_plugin = FU._is_plugin_unit(d.unit) or d.path.startswith("src/kyoshin/plugin/")
        in_sel = _is_in_selector_table(file_raw_cache.get(d.path, ""), name) if in_plugin else False

        if FU._is_c_library_unit(d.unit):
            guards.append("c_library")
        if FU._is_cpp_library_unit(d.unit) or d.path.startswith("libs/nw4r/"):
            guards.append("cpp_middleware_nw4r")
        if exclude_plugins and in_plugin:
            guards.append("plugin_unit_excluded")
        if d.is_asm:
            guards.append("asm_function")
        if d.in_namespace:
            guards.append("in_namespace")
        if _is_premangled(name):
            guards.append("premangled_name")
        if _SINIT_RE.match(name):
            guards.append("sinit_placeholder")
        if not d.is_static and name in c_tokens:
            guards.append("c_or_asm_ref")
        if name in protected_syms:
            guards.append("config_or_unit_rules_ref")
        if len(defs_by_name[name]) > 1:
            guards.append("multiple_defs")
            details["def_files"] = sorted({x.path for x in defs_by_name[name]})

        # Symbols table checks (data vs function, presence, uniqueness across regions)
        us_entries = us_syms.get(name, [])
        if not us_entries:
            guards.append("missing_from_us_symbols")
        else:
            if any(not e.is_function or e.section != ".text" for e in us_entries):
                guards.append("data_symbol")
            if len(us_entries) > 1:
                guards.append("ambiguous_symbols_txt")
                details["us_count"] = len(us_entries)
        for reg, smap in other_regions.items():
            if name in smap and len(smap[name]) > 1:
                if "ambiguous_symbols_txt" not in guards:
                    guards.append("ambiguous_symbols_txt")
                details[f"{reg}_count"] = len(smap[name])

        # Check block-def preprocessor guard
        if d.style == "block" and d.block_open_line is not None and d.block_close_line is not None:
            for blk in _get_blocks(d.path):
                if blk.open_line == d.block_open_line and blk.has_preprocessor:
                    guards.append("preprocessor_in_block")
                    break

        # Declaration checks
        decls = decls_by_name.get(name, [])
        c_hdr_hits = sorted({ds.path for ds in decls if ds.path in c_headers})
        if c_hdr_hits:
            guards.append("c_included_header")
            details["c_headers"] = c_hdr_hits[:5]

        sig_mismatches: list[dict[str, Any]] = []
        multi_stmt_hits: list[str] = []
        pp_decl_blocks: list[str] = []
        for ds in decls:
            if ds.multi_stmt_line and ds.style != "plain_cpp":
                multi_stmt_hits.append(f"{ds.path}:{ds.start_line}")
            if d.param_sig is None or ds.param_sig is None or ds.param_sig != d.param_sig:
                sig_mismatches.append({
                    "file": ds.path,
                    "line": ds.start_line,
                    "def_sig": list(d.param_sig) if d.param_sig is not None else None,
                    "decl_sig": list(ds.param_sig) if ds.param_sig is not None else None,
                    "def_raw": d.raw_params,
                    "decl_raw": ds.raw_params,
                })
            if ds.style == "block" and ds.block_open_line is not None:
                for blk in _get_blocks(ds.path):
                    if blk.open_line == ds.block_open_line and blk.has_preprocessor:
                        pp_decl_blocks.append(f"{ds.path}:{ds.start_line}")
                        break

        if sig_mismatches:
            guards.append("decl_sig_mismatch")
            details["sig_mismatches"] = sig_mismatches[:5]
        if multi_stmt_hits:
            guards.append("multi_stmt_decl_line")
            details["multi_stmt_lines"] = multi_stmt_hits[:5]
        if pp_decl_blocks:
            if "preprocessor_in_block" not in guards:
                guards.append("preprocessor_in_block")
            details["pp_decl_blocks"] = pp_decl_blocks[:5]

        affected = sorted({d.path} | {ds.path for ds in decls if ds.style != "plain_cpp"})
        candidates.append(CandidatePlan(
            unit=d.unit,
            source_path=d.path,
            name=name,
            def_line=d.start_line,
            def_style=d.style,
            is_static=d.is_static,
            in_plugin_unit=in_plugin,
            in_selector_table=in_sel,
            status="guarded" if guards else "convertible",
            guards=guards,
            guard_details=details,
            decl_sites=[asdict(ds) for ds in decls],
            affected_files=affected,
        ))

    # Post-pass: if a block-def block contains ANY guarded/non-converted code, guard the other defs in that block
    # (so we never try to partially unwrap a mixed definition block).
    conv_by_block: dict[tuple[str, int, int], list[CandidatePlan]] = collections.defaultdict(list)
    def_by_key = {(d.path, d.name, d.start_line): d for d in all_defs}
    for c in candidates:
        d = def_by_key[(c.source_path, c.name, c.def_line)]
        if d.style == "block" and d.block_open_line is not None and d.block_close_line is not None:
            conv_by_block[(d.path, d.block_open_line, d.block_close_line)].append(c)

    for (path, bopen, bclose), cands in conv_by_block.items():
        if any(c.status != "convertible" for c in cands):
            for c in cands:
                if c.status == "convertible":
                    c.guards.append("mixed_extern_c_block_def")
                    c.status = "guarded"
        else:
            # Also check if any non-function-def code sits inside the block
            raw = file_raw_cache.get(path, "")
            clean_lines = strip_comments_keep_strings(raw).split("\n")
            covered: set[int] = set()
            for c in cands:
                d = def_by_key[(c.source_path, c.name, c.def_line)]
                for ln in range(d.start_line - 1, d.end_line):
                    covered.add(ln)
            has_other = any(
                clean_lines[k].strip() for k in range(bopen + 1, bclose) if k not in covered
            )
            if has_other:
                for c in cands:
                    c.guards.append("mixed_extern_c_block_def")
                    c.status = "guarded"

    # Summaries
    convertible = [c for c in candidates if c.status == "convertible"]
    guarded = [c for c in candidates if c.status == "guarded"]
    guard_counts = dict(collections.Counter(g for c in guarded for g in c.guards))
    primary_guard_counts = dict(collections.Counter(c.guards[0] for c in guarded if c.guards))
    by_lib = collections.defaultdict(lambda: {"total": 0, "convertible": 0, "guarded": 0, "decls_retired": 0})
    for c in candidates:
        lib = (
            "kyoshin/plugin" if c.in_plugin_unit
            else ("kyoshin" if c.source_path.startswith("src/kyoshin/")
                  else ("monolib" if c.source_path.startswith("libs/monolib/") else "nw4r"))
        )
        by_lib[lib]["total"] += 1
        by_lib[lib][c.status] += 1
        if c.status == "convertible":
            by_lib[lib]["decls_retired"] += sum(1 for ds in c.decl_sites if ds["style"] != "plain_cpp")

    by_unit: dict[str, list[dict[str, Any]]] = collections.defaultdict(list)
    for c in candidates:
        by_unit[c.unit].append(asdict(c))

    total_decls_retired = sum(
        sum(1 for ds in c.decl_sites if ds["style"] != "plain_cpp")
        for c in convertible
    )

    return {
        "region": region,
        "exclude_plugins": exclude_plugins,
        "summary": {
            "total_defs": len(candidates),
            "convertible_defs": len(convertible),
            "guarded_defs": len(guarded),
            "decls_retired": total_decls_retired,
            "units_with_convertible": len({c.unit for c in convertible}),
            "files_touched_by_convertible": len({f for c in convertible for f in c.affected_files}),
            "by_lib": dict(by_lib),
            "guard_counts_all": guard_counts,
            "guard_counts_primary": primary_guard_counts,
        },
        "units": dict(sorted(by_unit.items())),
    }


# ---------------------------------------------------------------------------
# Apply engine (per-unit, compiler-mangled, .text byte-identity & ✓ gated)
# ---------------------------------------------------------------------------

def find_header_includer_units(
    root: Path,
    edited_headers: set[Path],
    all_units: Sequence[Any],
    *,
    exclude_source: Path | None = None,
) -> list[Any]:
    """Return every objdiff unit whose source (directly or transitively) includes any edited header."""
    if not edited_headers:
        return []

    resolved_targets = {p.resolve() for p in edited_headers}
    hdr_by_tail: dict[str, list[Path]] = collections.defaultdict(list)
    reverse_inc: dict[Path, set[Path]] = collections.defaultdict(set)
    src_to_unit: dict[Path, Any] = {}
    for u in all_units:
        if u.source_path is not None:
            src_to_unit[u.source_path.resolve()] = u

    # Index all headers and record direct #include edges across scan roots + unit sources
    include_sources: list[tuple[Path, str]] = []
    seen_files: set[Path] = set()

    def _register_file(p: Path) -> None:
        rp = p.resolve()
        if rp in seen_files or not rp.is_file() or ".ctx." in rp.name:
            return
        seen_files.add(rp)
        suf = rp.suffix.lower()
        if suf in HEADER_SUFFIXES:
            try:
                rel = rp.relative_to(root.resolve())
            except ValueError:
                rel = rp
            parts = rel.parts
            for k in range(len(parts)):
                hdr_by_tail["/".join(parts[k:])].append(rp)
        if suf in HEADER_SUFFIXES or suf in SOURCE_CPP_SUFFIXES:
            try:
                include_sources.append((rp, rp.read_text(encoding="utf-8", errors="replace")))
            except OSError:
                pass

    for scan_root in ALL_SCAN_ROOTS:
        base = root / scan_root
        if base.is_dir():
            for p in base.rglob("*"):
                _register_file(p)
    for sp in src_to_unit:
        _register_file(sp)
    for hp in resolved_targets:
        _register_file(hp)

    for includer, raw in include_sources:
        for inc in _INCLUDE_RE.findall(raw):
            norm = inc.replace("\\", "/")
            for target_hdr in hdr_by_tail.get(norm, ()):
                reverse_inc[target_hdr].add(includer)

    # Reverse BFS from edited headers to every transitive includer
    visited: set[Path] = set(resolved_targets)
    queue: collections.deque[Path] = collections.deque(resolved_targets)
    includer_units: dict[str, Any] = {}
    excl_resolved = exclude_source.resolve() if exclude_source is not None else None
    while queue:
        cur = queue.popleft()
        for parent in reverse_inc.get(cur, ()):
            if parent in visited:
                continue
            visited.add(parent)
            queue.append(parent)
            if excl_resolved is not None and parent == excl_resolved:
                continue
            u = src_to_unit.get(parent)
            if u is not None and u.base_path is not None:
                includer_units[u.name] = u

    return [includer_units[k] for k in sorted(includer_units)]


def load_report_baseline(report_path: Path) -> dict[str, set[str]]:
    """Load ``{unit_name: {100%-matched symbol names}}`` from a checkpoints/report_last.json."""
    if not report_path.is_file():
        return {}
    data = json.loads(report_path.read_text(encoding="utf-8"))
    out: dict[str, set[str]] = {}
    for u in data.get("units", []):
        matched = {
            f["name"]
            for f in u.get("functions", [])
            if f.get("fuzzy_match_percent") == 100.0
        }
        if matched:
            out[u["name"]] = matched
    return out


def check_report_parity(
    unit_name: str,
    hexdiff_json: Mapping[str, Any],
    baseline_report: Mapping[str, set[str]],
    renames: Mapping[str, str] | None = None,
) -> list[str]:
    """Return baseline-100% symbols of *unit_name* that lost 100% match in *hexdiff_json*."""
    base_syms = baseline_report.get(unit_name)
    if not base_syms:
        return []
    rmap = renames or {}
    cur_map = {f.get("symbol"): f for f in hexdiff_json.get("functions", [])}
    lost: list[str] = []
    for sym in sorted({rmap.get(s, s) for s in base_syms}):
        f = cur_map.get(sym)
        if f is None:
            lost.append(f"{sym}(MISSING)")
        elif f.get("objdiff_percent") is not None and f.get("objdiff_percent") != 100.0:
            lost.append(f"{sym}({f.get('mark', '?')} {f.get('objdiff_percent')}%)")
        elif f.get("objdiff_percent") is None and f.get("mark") != "✓":
            lost.append(f"{sym}({f.get('mark', '?')})")
    return lost


def apply_unit(
    unit: str,
    candidates: Sequence[Mapping[str, Any]],
    *,
    project: Project,
    region: str = "us",
    run_hexdiff: Callable[..., tuple[int, dict[str, Any] | None, str]] = FU._run_hexdiff_json,
    list_elf_funcs: Callable[[Path], Sequence[Any]] = list_code_functions,
    apply_renames: Callable[[Path, list[tuple[str, str]]], dict[Path, bytes]] = FU._apply_symbol_renames,
    baseline_report: Mapping[str, set[str]] | None = None,
) -> dict[str, Any]:
    """Apply convertible ``extern "C" -> C++`` edits for one defining unit.

    Steps:
      1. Snapshot baseline ``.text`` bytes, ELF function locations, and ``✓``
         set on *unit* and every affected caller unit.
      2. Remove ``extern "C"`` from all convertible definitions in *unit* and
         all of their declarations across affected files.
      3. Rebuild *unit* via ``hexdiff.py`` (repo lock).  Verify byte-identical
         ``.text`` via ``objread.text_bytes``.
      4. Read the actual MWCC-mangled symbol names from the rebuilt ``.o`` by
         matching ``(section_name, st_value, st_size)``.
      5. Verify no collisions in ``config/{us,eu,jp}/symbols.txt``, then rename
         all 3 regions + ``tools/coop/targets.json`` via ``rename_syms.py``.
      6. Rebuild and verify ``.text`` identity + zero lost ``✓`` on *unit* and
         every modified caller TU; atomically restore all backups on failure.
    """
    root = project.root
    actionable = [c for c in candidates if c.get("status") == "convertible"]
    if not actionable:
        return {"unit": unit, "status": "no_convertible_rows"}

    unit_obj = project.resolve_unit(unit)
    src_path = unit_obj.source_path
    decomp_obj = unit_obj.base_path
    if src_path is None or decomp_obj is None or not src_path.is_file():
        return {"unit": unit, "status": "skipped", "reason": "missing source or base_path"}

    # Ensure baseline object exists
    if not decomp_obj.is_file():
        rc0, _, err0 = run_hexdiff(unit, root=root, build=True)
        if rc0 == 2 or not decomp_obj.is_file():
            return {"unit": unit, "status": "aborted", "reason": f"baseline build failed: {err0[-300:]}"}

    objread.require_elf(decomp_obj)
    before_text = objread.text_bytes(decomp_obj)
    if before_text is None:
        return {"unit": unit, "status": "aborted", "reason": "could not read baseline .text bytes"}
    before_text_sha = hashlib.sha256(before_text).hexdigest()
    before_funcs = list(list_elf_funcs(decomp_obj))
    _, before_hd, _ = run_hexdiff(unit, root=root, build=False)
    before_stats = FU._hexdiff_summary(before_hd)

    # Identify all files to edit and all caller units to verify
    files_to_edit: set[Path] = {src_path}
    decls_by_file: dict[Path, list[DeclSite]] = collections.defaultdict(list)
    def_lines_by_name: dict[str, int] = {}
    target_names: set[str] = set()
    for c in actionable:
        nm = str(c["name"])
        target_names.add(nm)
        def_lines_by_name[nm] = int(c["def_line"])
        for ds in c.get("decl_sites", []):
            if ds.get("style") == "plain_cpp":
                continue
            p = root / ds["path"]
            files_to_edit.add(p)
            decls_by_file[p].append(DeclSite(
                path=ds["path"],
                start_line=int(ds["start_line"]),
                end_line=int(ds["end_line"]),
                style=str(ds["style"]),
                param_sig=tuple(ds["param_sig"]) if ds.get("param_sig") is not None else None,
                raw_params=str(ds.get("raw_params", "")),
                multi_stmt_line=bool(ds.get("multi_stmt_line", False)),
                block_open_line=ds.get("block_open_line"),
                block_close_line=ds.get("block_close_line"),
            ))

    # Map touched caller .cpp files AND transitive header-includer TUs to their objdiff units
    all_units: list[Any] = []
    src_to_unit_obj: dict[Path, Any] = {}
    try:
        all_units = list(project.load_objdiff_units())
        for u in all_units:
            if u.source_path is not None:
                src_to_unit_obj[u.source_path.resolve()] = u
    except Exception:
        pass

    candidate_caller_units: dict[str, Any] = {}
    edited_headers: set[Path] = set()
    for fp in sorted(files_to_edit):
        if fp.resolve() == src_path.resolve():
            continue
        if fp.suffix.lower() in HEADER_SUFFIXES:
            edited_headers.add(fp)
        cu = src_to_unit_obj.get(fp.resolve())
        if cu is not None and cu.base_path is not None and cu.name != unit:
            candidate_caller_units[cu.name] = cu

    if edited_headers and all_units:
        for iu in find_header_includer_units(root, edited_headers, all_units, exclude_source=src_path):
            if iu.name != unit:
                candidate_caller_units[iu.name] = iu

    caller_units: list[Any] = []
    caller_baselines: dict[str, tuple[bytes, dict[str, Any]]] = {}
    for cu_name in sorted(candidate_caller_units):
        cu = candidate_caller_units[cu_name]
        if cu.base_path is not None:
            if not cu.base_path.is_file():
                run_hexdiff(cu.name, root=root, build=True)
            if cu.base_path.is_file():
                objread.require_elf(cu.base_path)
                ct = objread.text_bytes(cu.base_path)
                _, chd, _ = run_hexdiff(cu.name, root=root, build=False)
                if ct is not None:
                    caller_units.append(cu)
                    caller_baselines[cu.name] = (ct, FU._hexdiff_summary(chd))

    # Back up every file we will touch
    backups: dict[Path, bytes] = {}
    for fp in sorted(files_to_edit):
        if fp.is_file():
            backups[fp] = fp.read_bytes()

    def _rollback(reason: str) -> dict[str, Any]:
        FU._restore_backups(backups, root)
        run_hexdiff(unit, root=root, build=True)
        for cu in caller_units:
            run_hexdiff(cu.name, root=root, build=True)
        return {"unit": unit, "status": "reverted", "reason": reason}

    # Apply source/header edits
    total_edits = 0
    for fp in sorted(files_to_edit):
        if not fp.is_file():
            continue
        lines = fp.read_bytes().decode("latin-1").split("\n")
        d_lines = def_lines_by_name if fp.resolve() == src_path.resolve() else {}
        new_lines, n_edits, warnings = patch_remove_extern_c_from_file(
            lines, target_names, def_lines=d_lines, decl_sites=decls_by_file.get(fp, ()),
        )
        if warnings:
            return _rollback(f"patch warnings in {fp}: {warnings}")
        if n_edits:
            fp.write_bytes("\n".join(new_lines).encode("latin-1"))
            total_edits += n_edits

    if total_edits == 0:
        return {"unit": unit, "status": "skipped", "reason": "no source edits needed"}

    # Build defining unit via hexdiff (holds repo lock)
    rc, _, stderr = run_hexdiff(unit, root=root, build=True)
    if rc == 2:
        return _rollback(f"compile error on {unit}: {stderr.strip()[-400:]}")

    # Verify .text byte identity BEFORE reading symbols
    objread.require_elf(decomp_obj)
    after_text = objread.text_bytes(decomp_obj)
    if after_text != before_text:
        after_sha = hashlib.sha256(after_text).hexdigest()[:12] if after_text is not None else "None"
        return _rollback(f".text changed on {unit} ({before_text_sha[:12]} -> {after_sha})")

    # Resolve actual MWCC-mangled names from compiled ELF
    after_funcs = list(list_elf_funcs(decomp_obj))
    renames, resolve_errs = resolve_mangled_names_from_elf(before_funcs, after_funcs, target_names)
    if resolve_errs:
        return _rollback("ELF symbol resolution failed: " + "; ".join(resolve_errs[:5]))

    # Collision check across all 3 regions before renaming symbols.txt
    for reg in ("us", "eu", "jp"):
        smap = FU.load_symbols_map(root / "config" / reg / "symbols.txt")
        for old_nm, new_nm in renames.items():
            if new_nm in smap:
                return _rollback(f"mangled target {new_nm} already exists in config/{reg}/symbols.txt")

    # Apply symbols.txt (us/eu/jp) + targets.json renames under lock
    pairs = sorted(renames.items())
    try:
        sym_backups = apply_renames(root, pairs)
        backups.update(sym_backups)
    except Exception as exc:
        return _rollback(f"rename_syms failed: {exc}")

    # Verify defining unit ✓ parity after symbols.txt update
    rc2, after_hd, stderr2 = run_hexdiff(unit, root=root, build=True)
    if rc2 == 2 or after_hd is None:
        return _rollback(f"post-rename build error on {unit}: {stderr2.strip()[-400:]}")
    after_stats = FU._hexdiff_summary(after_hd)
    expected_checks = {renames.get(s, s) for s in before_stats["check_syms"]}
    lost_checks = sorted(expected_checks - after_stats["check_syms"])
    if lost_checks:
        return _rollback(f"lost ✓ on {unit}: {lost_checks}")
    if baseline_report:
        rep_lost = check_report_parity(unit, after_hd, baseline_report, renames)
        if rep_lost:
            return _rollback(f"report baseline regression on {unit}: {rep_lost[:5]}")

    # Rebuild & verify every modified caller TU and transitive header includer (.text + zero lost ✓)
    for cu in caller_units:
        crc, chd, cerr = run_hexdiff(cu.name, root=root, build=True)
        if crc == 2 or chd is None:
            return _rollback(f"caller compile error on {cu.name}: {cerr.strip()[-300:]}")
        objread.require_elf(cu.base_path)
        ct_after = objread.text_bytes(cu.base_path)
        ct_before, cstats_before = caller_baselines[cu.name]
        if ct_after != ct_before:
            return _rollback(f"caller .text changed on {cu.name}")
        cstats_after = FU._hexdiff_summary(chd)
        clost = sorted(cstats_before["check_syms"] - cstats_after["check_syms"])
        if clost:
            return _rollback(f"caller lost ✓ on {cu.name}: {clost}")
        if baseline_report:
            crep_lost = check_report_parity(cu.name, chd, baseline_report, renames)
            if crep_lost:
                return _rollback(f"caller report baseline regression on {cu.name}: {crep_lost[:5]}")

    return {
        "unit": unit,
        "status": "applied",
        "converted": len(renames),
        "renames": renames,
        "files_edited": sorted(str(p.relative_to(root)) if p.is_relative_to(root) else str(p) for p in files_to_edit),
        "callers_verified": [cu.name for cu in caller_units],
        "text_identical": True,
        "text_sha256": before_text_sha[:16],
        "checks_before": before_stats["check"],
        "checks_after": after_stats["check"],
    }


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------

def format_summary(plan: Mapping[str, Any]) -> str:
    s = plan["summary"]
    lines = [
        f"unextern_c plan (region={plan['region']}, exclude_plugins={plan['exclude_plugins']}):",
        f"  total extern \"C\" function defs : {s['total_defs']}",
        f"  convertible                    : {s['convertible_defs']} (retires {s['decls_retired']} extern \"C\" decls across {s['files_touched_by_convertible']} files in {s['units_with_convertible']} units)",
        f"  guarded                        : {s['guarded_defs']}",
        "\nBy library:",
    ]
    for lib, d in sorted(s["by_lib"].items()):
        lines.append(
            f"  {lib:15s}: total={d['total']:4d}  convertible={d['convertible']:4d}  "
            f"guarded={d['guarded']:4d}  decls_retired={d['decls_retired']:4d}"
        )
    lines.append("\nGuard counts (all / primary):")
    for g, cnt in sorted(s["guard_counts_all"].items(), key=lambda kv: (-kv[1], kv[0])):
        prim = s["guard_counts_primary"].get(g, 0)
        lines.append(f"  {g:28s}: {cnt:4d} (primary: {prim:4d})")
    return "\n".join(lines)


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--dry", action="store_true", help="Plan only; write JSON and exit (default)")
    mode.add_argument("--apply", action="store_true", help="Apply conversions for --units with compiler-mangled renames")
    ap.add_argument("--out", type=Path, default=DEFAULT_PLAN_OUT, help="Dry-run plan JSON path")
    ap.add_argument("--plan", type=Path, default=None, help="Existing plan JSON to consume in --apply mode")
    ap.add_argument("--units", type=str, default=None, help="Comma-separated unit names or source paths to process")
    ap.add_argument("--region", type=str, default="us", help="Primary region (default: us)")
    ap.add_argument("--exclude-plugins", action="store_true", help="Guard all kyoshin/plugin/* units")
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
            exclude_plugins=args.exclude_plugins,
            units_filter=units_filter,
        )
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(json.dumps(plan, indent=2) + "\n", encoding="utf-8")
        print(format_summary(plan))
        print(f"\nwrote {args.out}")
        return 0

    if not units_filter:
        ap.error("--apply requires --units <u1,u2,...>")

    if args.plan and args.plan.is_file():
        plan = json.loads(args.plan.read_text(encoding="utf-8"))
    else:
        plan = build_plan(
            ROOT,
            project=project,
            region=args.region,
            exclude_plugins=args.exclude_plugins,
            units_filter=units_filter,
        )

    baseline_path = ROOT / "build" / args.region / "checkpoints" / "report_last.json"
    baseline_report = load_report_baseline(baseline_path) if baseline_path.is_file() else None
    results = []
    for unit in sorted(units_filter):
        rows = plan["units"].get(unit, [])
        res = apply_unit(
            unit, rows, project=project, region=args.region, baseline_report=baseline_report
        )
        results.append(res)
        print(json.dumps(res))
    return 0 if all(r.get("status") in ("applied", "no_convertible_rows", "skipped") for r in results) else 1


if __name__ == "__main__":
    sys.exit(main())
