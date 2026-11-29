#!/usr/bin/env python3
"""Prototype mechanical swap-candidate generator for regalloc near-misses.

Dry-run only: reads ``docs/evidence/regalloc/regalloc_plan.json`` (or a single
function via library API), scans the target function in its TU source for a
side-effect-free commutative operand swap or local declaration/initialization
reorder matching the required register-allocator inversion, and emits unified
diff patches without touching the working tree.

Validation against MWCC/hexdiff happens later on a quiet tree.

Usage:
    .venv/bin/python3 tools/coop/regalloc_swap.py \
        --plan docs/evidence/regalloc/regalloc_plan.json \
        --out /tmp/xb/regalloc/swap_candidates.json \
        --copy-to docs/evidence/regalloc/swap_candidates.json
"""
from __future__ import annotations

import argparse
import difflib
import json
import re
import shutil
import sys
from collections import Counter
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Mapping, Sequence

REPO_ROOT = Path(__file__).resolve().parents[2]
if str(REPO_ROOT) not in sys.path:
    sys.path.insert(0, str(REPO_ROOT))

from tools.coop.regalloc_plan import (  # noqa: E402
    MECHANICAL_ROOT_CAUSES,
    _strip_comments_keep_lines,
    find_function_span,
)

DEFAULT_PLAN = REPO_ROOT / "docs" / "evidence" / "regalloc" / "regalloc_plan.json"
DEFAULT_OUT = Path("/tmp/xb/regalloc/swap_candidates.json")
DEFAULT_COPY_TO = REPO_ROOT / "docs" / "evidence" / "regalloc" / "swap_candidates.json"

# Keywords / tokens that must never appear in a pure side-effect-free expression.
_IMPURE_KEYWORDS = frozenset({
    "new", "delete", "throw", "volatile", "asm", "__asm", "register",
    "sizeof", "return", "goto", "break", "continue", "if", "else",
    "for", "while", "do", "switch", "case", "default",
})

# Statement starters that are not simple local declarations/initializations.
_NON_DECL_STARTERS = frozenset({
    "if", "else", "for", "while", "do", "switch", "case", "default",
    "return", "goto", "break", "continue", "typedef", "struct", "class",
    "enum", "union", "namespace", "using", "extern", "pragma", "public",
    "private", "protected", "try", "catch",
})

_IDENT_RE = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")
_CALL_RE = re.compile(r"\b([A-Za-z_][A-Za-z0-9_]*)\s*\(")
_C_TYPE_WORDS = frozenset({
    "void", "bool", "char", "short", "int", "long", "float", "double",
    "signed", "unsigned", "const", "static", "inline", "struct", "class",
    "enum", "union", "u8", "u16", "u32", "u64", "s8", "s16", "s32", "s64",
    "f32", "f64", "size_t", "ptrdiff_t", "uintptr_t", "intptr_t", "wchar_t",
    "BOOL", "Vec", "VEC3", "CVec3",
})

# Commutative binary operators in C/C++, grouped by precedence (lower index = looser).
_COMM_OP_GROUPS: tuple[tuple[str, ...], ...] = (
    ("==", "!="),
    ("|",),
    ("^",),
    ("&",),
    ("+",),
    ("*",),
)
# Sibling operators at the same precedence level that prevent naive operand swap.
_SIBLING_NONCOMM: dict[str, frozenset[str]] = {
    "+": frozenset({"-"}),
    "*": frozenset({"/", "%"}),
    "==": frozenset(),
    "!=": frozenset(),
    "|": frozenset(),
    "^": frozenset(),
    "&": frozenset(),
}

# All multi-char operators we need to recognize during tokenization so we don't
# confuse `+=`, `==`, `!=`, `&&`, `||`, `<<`, `>>`, `->`, `::`, `++`, `--`.
_MULTI_OPS = (
    ">>=", "<<=", "->*", "...",
    "==", "!=", "<=", ">=", "&&", "||", "<<", ">>",
    "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
    "++", "--", "->", "::",
)


@dataclass
class SwapCandidate:
    strategy: str  # "init_order_swap" | "decl_order_swap" | "commutative_expr_swap"
    score: int
    line: int
    rationale: str
    before_snippet: str
    after_snippet: str
    new_source: str


# --------------------------------------------------------------------------- C/C++ expression helpers


def _tokenize(expr: str) -> list[tuple[str, int, int]]:
    """Tokenize *expr* into ``(token, start, end)`` preserving exact offsets."""
    tokens: list[tuple[str, int, int]] = []
    n = len(expr)
    i = 0
    while i < n:
        ch = expr[i]
        if ch.isspace():
            i += 1
            continue
        if ch in ('"', "'"):
            q = ch
            j = i + 1
            while j < n:
                if expr[j] == "\\" and j + 1 < n:
                    j += 2
                    continue
                if expr[j] == q:
                    j += 1
                    break
                j += 1
            tokens.append((expr[i:j], i, j))
            i = j
            continue
        if ch == "/" and i + 1 < n and expr[i + 1] == "/":
            j = expr.find("\n", i)
            i = n if j == -1 else j + 1
            continue
        if ch == "/" and i + 1 < n and expr[i + 1] == "*":
            j = expr.find("*/", i + 2)
            i = n if j == -1 else j + 2
            continue
        # Number literal (including hex, float, scientific, suffixes like f/u/ul)
        if ch.isdigit() or (ch == "." and i + 1 < n and expr[i + 1].isdigit()):
            j = i + 1
            while j < n and (expr[j].isalnum() or expr[j] in "._"):
                if expr[j] in "eEpP" and j + 1 < n and expr[j + 1] in "+-":
                    j += 2
                    continue
                j += 1
            tokens.append((expr[i:j], i, j))
            i = j
            continue
        # Identifier
        if ch.isalpha() or ch == "_":
            j = i + 1
            while j < n and (expr[j].isalnum() or expr[j] == "_"):
                j += 1
            tokens.append((expr[i:j], i, j))
            i = j
            continue
        # Multi-character operators
        matched_op = None
        for op in _MULTI_OPS:
            if expr.startswith(op, i):
                matched_op = op
                break
        if matched_op:
            tokens.append((matched_op, i, i + len(matched_op)))
            i += len(matched_op)
            continue
        tokens.append((ch, i, i + 1))
        i += 1
    return tokens


def _is_cast_paren(tokens: Sequence[tuple[str, int, int]], open_idx: int, close_idx: int) -> bool:
    """Heuristic: True if ``tokens[open_idx:close_idx+1]`` looks like a C-style cast ``(T)``."""
    inner = [t[0] for t in tokens[open_idx + 1 : close_idx]]
    if not inner:
        return False
    # Reject anything with operators other than `*`, `&`, `::`, `<`, `>`, `[`, `]`, `const`
    allowed_punct = {"*", "&", "::", "<", ">", "[", "]"}
    has_type_like = False
    for tok in inner:
        if tok in allowed_punct:
            continue
        if tok in _C_TYPE_WORDS or (tok[0].isalpha() or tok[0] == "_"):
            has_type_like = True
            continue
        return False
    if not has_type_like:
        return False
    # Must be followed by an expression starter (not `,`, `;`, `)`, binary op)
    if close_idx + 1 >= len(tokens):
        return False
    nxt = tokens[close_idx + 1][0]
    if nxt in (",", ";", ")", "]", "}", "?", ":", "==", "!=", "<=", ">=", "&&", "||", "+", "/", "%", "|", "^", "<<", ">>"):
        return False
    # If inner is a single non-builtin identifier like `(foo)` followed by `*`, it's ambiguous;
    # treat `(u32)`, `(f32)`, `(s32)`, `(float)`, `(const Foo*)`, etc. as casts.
    if len(inner) == 1 and inner[0] not in _C_TYPE_WORDS and not inner[0].endswith("_t"):
        return False
    return True


def _is_expr_pure(expr: str) -> bool:
    """Return True iff *expr* is side-effect-free (no calls, writes, ++/--, comma, asm)."""
    s = expr.strip()
    if not s:
        return False
    toks = _tokenize(s)
    if not toks:
        return False
    depth = 0
    for idx, (tok, _, _) in enumerate(toks):
        if tok in ("(", "["):
            depth += 1
        elif tok in (")", "]"):
            depth -= 1
            if depth < 0:
                return False
        elif tok in ("{", "}", ";"):
            return False
        elif tok in ("++", "--", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="):
            return False
        elif tok == "," and depth == 0:
            return False
        elif tok in _IMPURE_KEYWORDS:
            return False
        # Detect function calls: `ident(` that is NOT a C++ cast keyword like static_cast<...>(...)
        if tok == "(" and idx > 0:
            prev = toks[idx - 1][0]
            if prev == ">":
                # Could be static_cast<T>(x) / reinterpret_cast<T>(x) vs template call foo<T>(x).
                # Allow only standard C++ casts.
                cast_ok = False
                for back in range(idx - 2, -1, -1):
                    if toks[back][0] in ("static_cast", "const_cast", "reinterpret_cast"):
                        cast_ok = True
                        break
                    if toks[back][0] in (";", "{", "}", "("):
                        break
                if not cast_ok:
                    return False
            elif (prev[0].isalpha() or prev[0] == "_") and prev not in _C_TYPE_WORDS:
                return False
    return depth == 0


def _looks_like_string_or_ptr_offset_add(lhs: str, rhs: str) -> bool:
    """Avoid unnatural `0x10 + p` or `0x10 + "str"` swaps for `+`."""
    ls, rs = lhs.strip(), rhs.strip()
    if ls.startswith('"') or rs.startswith('"'):
        return True
    is_int_lit = bool(re.match(r"^(?:0x[0-9a-fA-F]+|\d+)[uUlL]*$", rs))
    if is_int_lit:
        # `lbl_eu_8050D868 + 0x7f`, `p + 0xA8BC`, `(u8*)self + 0xA828`
        if re.search(r"\b(?:lbl_\w*|str\w*|buf\w*|ptr\w*|self|this|p|q|s|d|dst|src|base|head|node|cur|end)$", ls, re.I):
            return True
        if re.search(r"\*\s*\)", ls):
            return True
        if rs.startswith(("0x", "0X")):
            return True
    return False


def _is_noop_int_imm_swap(op: str, lhs: str, rhs: str) -> bool:
    """True when swapping an integer immediate operand cannot change PPC instruction encoding."""
    if op not in ("==", "!=", "&", "|", "^"):
        return False
    int_lit = re.compile(r"^(?:-?(?:0x[0-9a-fA-F]+|\d+)[uUlL]*|NULL|nullptr|true|false)$")
    ls, rs = lhs.strip(), rhs.strip()
    return bool(int_lit.match(ls) or int_lit.match(rs))


def _is_binary_op_at(tokens: Sequence[tuple[str, int, int]], idx: int) -> bool:
    """Distinguish binary `+`/`*`/`&` from unary `+`/`*`/`&` (and pointer types in casts)."""
    if idx <= 0 or idx >= len(tokens) - 1:
        return False
    prev = tokens[idx - 1][0]
    # A binary operator follows a value: identifier, number, string, `)`, `]`.
    if prev in (")", "]"):
        # Check if `)` closed a C-style cast like `(u32)*p` or `(const u8*)&x`!
        if prev == ")":
            depth = 0
            open_idx = -1
            for k in range(idx - 1, -1, -1):
                if tokens[k][0] == ")":
                    depth += 1
                elif tokens[k][0] == "(":
                    depth -= 1
                    if depth == 0:
                        open_idx = k
                        break
            if open_idx != -1 and _is_cast_paren(tokens, open_idx, idx - 1):
                return False
        return True
    if prev[0].isalnum() or prev[0] in ("_", '"', "'", "."):
        # Exclude type keywords like `const *` or `u32 *`
        if prev in _C_TYPE_WORDS:
            return False
        return True
    return False


def _find_pure_commutative_swaps_in_expr(
    expr: str,
    base_offset: int,
) -> list[tuple[int, int, str, str, str]]:
    """Recursively find pure ``LHS op RHS`` spans in *expr*.

    Returns list of ``(abs_start, abs_end, op, lhs, rhs)``.
    """
    results: list[tuple[int, int, str, str, str]] = []
    s = expr.strip()
    if not s:
        return results
    lead_ws = len(expr) - len(expr.lstrip())
    cur_base = base_offset + lead_ws
    tokens = _tokenize(s)
    if len(tokens) < 3:
        return results

    # Strip wrapping outer parens if they enclose the entire expression.
    if tokens[0][0] == "(" and tokens[-1][0] == ")":
        depth = 0
        wraps_all = True
        for k, (tok, _, _) in enumerate(tokens[:-1]):
            if tok == "(":
                depth += 1
            elif tok == ")":
                depth -= 1
                if depth == 0:
                    wraps_all = False
                    break
        if wraps_all:
            inner = s[tokens[0][2] : tokens[-1][1]]
            return _find_pure_commutative_swaps_in_expr(inner, cur_base + tokens[0][2])

    # Collect top-level operators and their positions.
    depth = 0
    top_ops: list[tuple[int, str, int, int]] = []
    paren_spans: list[tuple[int, int]] = []
    paren_stack: list[int] = []
    for idx, (tok, st, en) in enumerate(tokens):
        if tok == "(":
            if depth == 0:
                paren_stack.append(en)
            depth += 1
        elif tok == ")":
            depth -= 1
            if depth == 0 and paren_stack:
                p_start = paren_stack.pop()
                paren_spans.append((p_start, st))
        elif tok == "[":
            depth += 1
        elif tok == "]":
            depth -= 1
        elif depth == 0 and _is_binary_op_at(tokens, idx):
            top_ops.append((idx, tok, st, en))

    # Check if top-level has looser non-commutative ops (`?`, `:`, `&&`, `||`, `=`, `,`, `<`, `>`, `<=`, `>=`, `<<`, `>>`).
    # Split at the loosest top-level binary operator first to recurse into subexpressions cleanly!
    prec_table: list[frozenset[str]] = [
        frozenset({",", "=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="}),
        frozenset({"?", ":"}),
        frozenset({"||"}),
        frozenset({"&&"}),
        frozenset({"|"}),
        frozenset({"^"}),
        frozenset({"&"}),
        frozenset({"==", "!="}),
        frozenset({"<", ">", "<=", ">="}),
        frozenset({"<<", ">>"}),
        frozenset({"+", "-"}),
        frozenset({"*", "/", "%"}),
    ]
    matched_level = None
    matched_ops: list[tuple[int, str, int, int]] = []
    for level_ops in prec_table:
        found = [o for o in top_ops if o[1] in level_ops]
        if found:
            matched_level = level_ops
            matched_ops = found
            break

    if matched_level is not None:
        # Assignment level: NEVER recurse into the LHS (e.g. `Type* p = rhs` would misparse `Type * p`).
        assign_ops = frozenset({"=", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=", "<<=", ">>="})
        if matched_level & assign_ops:
            # Split commas at depth 0, and for any assignment only inspect the RHS after the rightmost `=`.
            non_comma_assigns = [o for o in matched_ops if o[1] in assign_ops]
            if non_comma_assigns:
                _, _, _, op_en = non_comma_assigns[-1]
                results.extend(_find_pure_commutative_swaps_in_expr(s[op_en:], cur_base + op_en))
                return results
            # Comma-only (no `=`): recurse into each comma-separated part
            prev_pos = 0
            for _, _, op_st, op_en in matched_ops:
                results.extend(_find_pure_commutative_swaps_in_expr(s[prev_pos:op_st], cur_base + prev_pos))
                prev_pos = op_en
            results.extend(_find_pure_commutative_swaps_in_expr(s[prev_pos:], cur_base + prev_pos))
            return results

        # Check if this loosest level is a single clean commutative binary op (no sibling `-`/`/`/`%` at same level)
        if len(matched_ops) == 1:
            _, op, op_st, op_en = matched_ops[0]
            is_comm = any(op in grp for grp in _COMM_OP_GROUPS)
            if is_comm:
                lhs = s[:op_st].strip()
                rhs = s[op_en:].strip()
                if (
                    lhs
                    and rhs
                    and lhs != rhs
                    and _is_expr_pure(lhs)
                    and _is_expr_pure(rhs)
                    and not (op == "+" and _looks_like_string_or_ptr_offset_add(lhs, rhs))
                    and not _is_noop_int_imm_swap(op, lhs, rhs)
                ):
                    results.append((cur_base, cur_base + len(s), op, lhs, rhs))
        elif all(any(o[1] in grp for grp in _COMM_OP_GROUPS) for o in matched_ops):
            # Chain of purely the same commutative op like `a + b + c` or `a * b * c`:
            # Only swap the leftmost pair `(a op b)` (preserving left-to-right associativity!).
            # That's 100% safe even for floating point (exact same evaluation tree, just LHS<->RHS of inner op).
            first_op = matched_ops[0]
            second_op = matched_ops[1]
            if first_op[1] == second_op[1]:
                op = first_op[1]
                lhs = s[: first_op[2]].strip()
                rhs = s[first_op[3] : second_op[2]].strip()
                if (
                    lhs
                    and rhs
                    and lhs != rhs
                    and _is_expr_pure(lhs)
                    and _is_expr_pure(rhs)
                    and not (op == "+" and _looks_like_string_or_ptr_offset_add(lhs, rhs))
                    and not _is_noop_int_imm_swap(op, lhs, rhs)
                ):
                    sub_end = second_op[2]
                    # Trim trailing whitespace before second_op
                    while sub_end > 0 and s[sub_end - 1].isspace():
                        sub_end -= 1
                    results.append((cur_base, cur_base + sub_end, op, lhs, rhs))

        # Recurse into operand slices split by matched_ops
        prev_pos = 0
        for _, _, op_st, op_en in matched_ops:
            part = s[prev_pos:op_st]
            results.extend(_find_pure_commutative_swaps_in_expr(part, cur_base + prev_pos))
            prev_pos = op_en
        tail = s[prev_pos:]
        results.extend(_find_pure_commutative_swaps_in_expr(tail, cur_base + prev_pos))
        return results

    # No top-level binary operators: recurse into parenthesized subexpressions (e.g. call args)
    for p_start, p_end in paren_spans:
        inner = s[p_start:p_end]
        # Split top-level commas (e.g. function call arguments)
        d = 0
        arg_start = 0
        for ci, ch in enumerate(inner):
            if ch in "([":
                d += 1
            elif ch in ")]":
                d -= 1
            elif ch == "," and d == 0:
                results.extend(_find_pure_commutative_swaps_in_expr(inner[arg_start:ci], cur_base + p_start + arg_start))
                arg_start = ci + 1
        results.extend(_find_pure_commutative_swaps_in_expr(inner[arg_start:], cur_base + p_start + arg_start))
    return results


# --------------------------------------------------------------------------- Local decl/init swap helpers


@dataclass
class _StmtLine:
    line_idx: int          # 0-based index within full source lines
    raw_line: str
    indent: str
    code: str              # comment-stripped trimmed line
    kind: str              # "decl_only" | "decl_init" | "assign" | "other"
    var_name: str | None
    rhs: str
    reads: frozenset[str]
    is_pure: bool
    field_write: tuple[str, str] | None  # (base_var, field_name) if `base->field = pure_rhs;`


_DECL_ONLY_RE = re.compile(
    r"^(?:const\s+|unsigned\s+|signed\s+|struct\s+|class\s+)*"
    r"[A-Za-z_][\w:<>,\s\*&]*?\s+"
    r"([A-Za-z_]\w*)\s*;$"
)
_DECL_INIT_RE = re.compile(
    r"^(?:const\s+|unsigned\s+|signed\s+|struct\s+|class\s+)*"
    r"[A-Za-z_][\w:<>,\s\*&]*?\s+"
    r"([A-Za-z_]\w*)\s*=\s*(.+);$"
)
_SIMPLE_ASSIGN_RE = re.compile(r"^([A-Za-z_]\w*)\s*=\s*(.+);$")
_FIELD_WRITE_RE = re.compile(r"^([A-Za-z_]\w*)\s*->\s*([A-Za-z_]\w*)\s*=\s*(.+);$")


def _parse_stmt_line(line_idx: int, raw_line: str, clean_line: str) -> _StmtLine:
    indent = raw_line[: len(raw_line) - len(raw_line.lstrip(" \t"))]
    code = clean_line.strip()
    if not code or code.startswith("#") or "{" in code or "}" in code:
        return _StmtLine(line_idx, raw_line, indent, code, "other", None, "", frozenset(), False, None)
    first_word_m = re.match(r"^([A-Za-z_]\w*)", code)
    first_word = first_word_m.group(1) if first_word_m else ""
    if first_word in _NON_DECL_STARTERS:
        return _StmtLine(line_idx, raw_line, indent, code, "other", None, "", frozenset(), False, None)

    # Check `base->field = pure_rhs;` (used to detect non-aliasing intervening field writes)
    fw = _FIELD_WRITE_RE.match(code)
    if fw:
        rhs = fw.group(3).strip()
        reads = frozenset(_IDENT_RE.findall(rhs))
        return _StmtLine(
            line_idx, raw_line, indent, code, "other", None, rhs, reads,
            _is_expr_pure(rhs), (fw.group(1), fw.group(2)),
        )

    # Check `T var = rhs;`
    m_di = _DECL_INIT_RE.match(code)
    if m_di and not re.match(r"^[A-Za-z_]\w*\s*=", code):
        # Ensure we didn't match a statement with multiple declarations separated by `,` at depth 0
        lhs_prefix = code[: m_di.start(1)].strip()
        if "," not in lhs_prefix and "(" not in lhs_prefix and "[" not in lhs_prefix:
            var = m_di.group(1)
            rhs = m_di.group(2).strip()
            reads = frozenset(_IDENT_RE.findall(rhs))
            return _StmtLine(
                line_idx, raw_line, indent, code, "decl_init", var, rhs, reads,
                _is_expr_pure(rhs), None,
            )

    # Check `var = rhs;`
    m_as = _SIMPLE_ASSIGN_RE.match(code)
    if m_as:
        var = m_as.group(1)
        rhs = m_as.group(2).strip()
        reads = frozenset(_IDENT_RE.findall(rhs))
        return _StmtLine(
            line_idx, raw_line, indent, code, "assign", var, rhs, reads,
            _is_expr_pure(rhs), None,
        )

    # Check `T var;`
    m_do = _DECL_ONLY_RE.match(code)
    if m_do:
        lhs_prefix = code[: m_do.start(1)].strip()
        if "," not in lhs_prefix and "(" not in lhs_prefix and "[" not in lhs_prefix and "=" not in lhs_prefix:
            var = m_do.group(1)
            return _StmtLine(
                line_idx, raw_line, indent, code, "decl_only", var, "", frozenset(), True, None
            )

    return _StmtLine(line_idx, raw_line, indent, code, "other", None, "", frozenset(), False, None)


def _same_block_no_brace_between(clean_lines: Sequence[str], lo: int, hi: int) -> bool:
    for i in range(lo, hi + 1):
        c = clean_lines[i]
        if "{" in c or "}" in c:
            return False
    return True


def _extract_field_read(rhs: str) -> tuple[str, str] | None:
    m = re.match(r"^(?:\([^)]+\)\s*)?([A-Za-z_]\w*)\s*->\s*([A-Za-z_]\w*)$", rhs.strip())
    return (m.group(1), m.group(2)) if m else None


def _can_move_stmt_over(moving: _StmtLine, other: _StmtLine, *, moving_up: bool) -> bool:
    """True iff moving *moving* past *other* preserves exact semantics (no alias/data hazard)."""
    if not moving.is_pure or moving.var_name is None:
        return False
    if moving.indent != other.indent:
        return False
    if other.kind in ("decl_only", "decl_init", "assign") and other.is_pure and other.var_name:
        if other.var_name == moving.var_name:
            return False
        # Data dependency checks: neither may read what the other writes.
        if other.var_name in moving.reads:
            return False
        if moving.var_name in other.reads:
            return False
        # Avoid moving a `decl_init` past an `assign` to the same variable or anything using it (already checked above).
        return True
    # Allow moving a pure field read `T v = self->fieldA;` across a pure write `self->fieldB = expr;`
    # to a DIFFERENT named field of the same base pointer when `v` is not read by `expr` and `fieldA != fieldB`.
    if other.field_write is not None and other.is_pure and moving.kind == "decl_init":
        rd = _extract_field_read(moving.rhs)
        if rd is not None:
            r_base, r_field = rd
            w_base, w_field = other.field_write
            if r_base == w_base and r_field != w_field and moving.var_name not in other.reads:
                return True
    # Allow moving a constant-only init `T count = 0;` past a pure non-call statement that doesn't mention `count`
    if (
        moving.kind == "decl_init"
        and re.match(r"^(?:0x[0-9a-fA-F]+|\d+|nullptr|NULL|true|false|0\.0f?)[uUlL]*$", moving.rhs)
        and other.is_pure
        and moving.var_name not in other.reads
        and other.var_name != moving.var_name
    ):
        return True
    _ = moving_up
    return False


def _find_local_order_swap(
    src_lines: Sequence[str],
    clean_lines: Sequence[str],
    fn_start_idx: int,
    fn_end_idx: int,
    required_inversions: Sequence[Mapping[str, Any]],
) -> list[SwapCandidate]:
    """Find side-effect-free declaration or initialization reorders for named local pairs."""
    parsed = [
        _parse_stmt_line(i, src_lines[i], clean_lines[i])
        for i in range(fn_start_idx, fn_end_idx + 1)
    ]
    by_var: dict[str, list[_StmtLine]] = {}
    for st in parsed:
        if st.var_name and st.kind in ("decl_only", "decl_init", "assign"):
            by_var.setdefault(st.var_name, []).append(st)

    candidates: list[SwapCandidate] = []
    seen_pairs: set[tuple[int, int, str]] = set()

    for inv_idx, inv in enumerate(required_inversions):
        inv_bonus = 20 if inv_idx == 0 else 0
        obj_a = inv.get("before_object")
        obj_b = inv.get("after_object")
        if not obj_a or not obj_b:
            continue
        if str(obj_a).startswith("@") or str(obj_b).startswith("@"):
            continue
        stmts_a = by_var.get(str(obj_a)) or []
        stmts_b = by_var.get(str(obj_b)) or []
        if not stmts_a or not stmts_b:
            continue

        for sa in stmts_a:
            for sb in stmts_b:
                if sa.line_idx == sb.line_idx or sa.indent != sb.indent:
                    continue
                lo, hi = (sa, sb) if sa.line_idx < sb.line_idx else (sb, sa)
                if hi.line_idx - lo.line_idx > 6:
                    continue
                if not _same_block_no_brace_between(clean_lines, lo.line_idx, hi.line_idx):
                    continue
                if not (lo.is_pure and hi.is_pure):
                    continue

                between = [
                    parsed[k - fn_start_idx]
                    for k in range(lo.line_idx + 1, hi.line_idx)
                    if clean_lines[k].strip()
                ]

                # Strategy 1: direct swap if adjacent (no non-empty intervening lines)
                if not between and _can_move_stmt_over(hi, lo, moving_up=True):
                    key = (lo.line_idx, hi.line_idx, "swap")
                    if key in seen_pairs:
                        continue
                    seen_pairs.add(key)
                    new_lines = list(src_lines)
                    new_lines[lo.line_idx], new_lines[hi.line_idx] = (
                        new_lines[hi.line_idx],
                        new_lines[lo.line_idx],
                    )
                    strat = "decl_order_swap" if (lo.kind == "decl_only" and hi.kind == "decl_only") else "init_order_swap"
                    score = (100 if strat == "init_order_swap" else 90) + inv_bonus
                    candidates.append(
                        SwapCandidate(
                            strategy=strat,
                            score=score,
                            line=lo.line_idx + 1,
                            rationale=(
                                f"Swap adjacent side-effect-free {strat.replace('_', ' ')} of "
                                f"`{lo.var_name}` (line {lo.line_idx + 1}) and `{hi.var_name}` "
                                f"(line {hi.line_idx + 1}) to invert `{obj_a}` vs `{obj_b}`."
                            ),
                            before_snippet=f"{lo.raw_line}\n{hi.raw_line}",
                            after_snippet=f"{hi.raw_line}\n{lo.raw_line}",
                            new_source="\n".join(new_lines) + ("\n" if src_lines else ""),
                        )
                    )
                    continue

                # Strategy 2: move `hi` immediately before `lo` (if `hi` commutes over `lo` and all `between`)
                if all(_can_move_stmt_over(hi, mid, moving_up=True) for mid in [lo, *between]):
                    key = (lo.line_idx, hi.line_idx, "move_hi_up")
                    if key not in seen_pairs:
                        seen_pairs.add(key)
                        new_lines = list(src_lines)
                        moved = new_lines.pop(hi.line_idx)
                        new_lines.insert(lo.line_idx, moved)
                        strat = "decl_order_swap" if hi.kind == "decl_only" else "init_order_swap"
                        candidates.append(
                            SwapCandidate(
                                strategy=strat,
                                score=85 + inv_bonus,
                                line=lo.line_idx + 1,
                                rationale=(
                                    f"Move side-effect-free `{hi.var_name}` (line {hi.line_idx + 1}) "
                                    f"ahead of `{lo.var_name}` (line {lo.line_idx + 1}) to invert `{obj_a}` vs `{obj_b}`."
                                ),
                                before_snippet="\n".join(src_lines[lo.line_idx : hi.line_idx + 1]),
                                after_snippet="\n".join(new_lines[lo.line_idx : hi.line_idx + 1]),
                                new_source="\n".join(new_lines) + ("\n" if src_lines else ""),
                            )
                        )
                        continue

                # Strategy 3: move `lo` immediately after `hi` (e.g. `u32 count = 0;` moved after `node = head->mNext;`)
                if all(_can_move_stmt_over(lo, mid, moving_up=False) for mid in [*between, hi]):
                    key = (lo.line_idx, hi.line_idx, "move_lo_down")
                    if key not in seen_pairs:
                        seen_pairs.add(key)
                        new_lines = list(src_lines)
                        moved = new_lines.pop(lo.line_idx)
                        new_lines.insert(hi.line_idx, moved)
                        strat = "decl_order_swap" if lo.kind == "decl_only" else "init_order_swap"
                        candidates.append(
                            SwapCandidate(
                                strategy=strat,
                                score=82 + inv_bonus,
                                line=lo.line_idx + 1,
                                rationale=(
                                    f"Move side-effect-free `{lo.var_name}` (line {lo.line_idx + 1}) "
                                    f"after `{hi.var_name}` (line {hi.line_idx + 1}) to invert `{obj_a}` vs `{obj_b}`."
                                ),
                                before_snippet="\n".join(src_lines[lo.line_idx : hi.line_idx + 1]),
                                after_snippet="\n".join(new_lines[lo.line_idx : hi.line_idx + 1]),
                                new_source="\n".join(new_lines) + ("\n" if src_lines else ""),
                            )
                        )
    return candidates


# --------------------------------------------------------------------------- Commutative expr scoring


def _collect_inversion_clues(
    required_inversions: Sequence[Mapping[str, Any]],
    root_cause: str,
) -> dict[str, Any]:
    names: set[str] = set()
    asm_syms: set[str] = set()
    offsets: set[int] = set()
    ops_hint: set[str] = set()
    wants_const = False
    wants_fp = root_cause in ("fpr_volatile_eval_order", "fpr_saved_birth_order")

    for inv in required_inversions:
        for side in ("before", "after"):
            obj = inv.get(f"{side}_object")
            if obj and not str(obj).startswith("@"):
                names.add(str(obj))
            role = str(inv.get(f"{side}_role") or "")
            if role == "const_temp":
                wants_const = True
            for asm in inv.get(f"{side}_def_asms") or ():
                s = str(asm)
                op = s.split()[0].rstrip(".") if s.split() else ""
                if op in ("fmuls", "fmul", "mullw", "mulli", "ps_mul"):
                    ops_hint.add("*")
                elif op in ("fadds", "fadd", "add", "addi", "addc", "adde", "ps_add"):
                    ops_hint.add("+")
                elif op in ("and", "andi", "andis"):
                    ops_hint.add("&")
                elif op in ("or", "ori", "oris"):
                    ops_hint.add("|")
                elif op in ("xor", "xori", "xoris"):
                    ops_hint.add("^")
                if op in ("lfs", "lfd", "fadds", "fmuls", "fsubs", "fmr", "frsp", "ps_mul", "ps_madd"):
                    wants_fp = True
                for m in re.finditer(r"\[([A-Za-z_][A-Za-z0-9_]*)\]", s):
                    sym = m.group(1)
                    if sym != "stringBase0":
                        asm_syms.add(sym)
                        stem = sym.split("__", 1)[0]
                        if len(stem) >= 3:
                            asm_syms.add(stem)
                for om in re.finditer(r"\b(\d+)\(r\d+\)", s):
                    off = int(om.group(1))
                    if off >= 4:
                        offsets.add(off)
    return {
        "names": names,
        "asm_syms": asm_syms,
        "offsets": offsets,
        "ops_hint": ops_hint,
        "wants_const": wants_const,
        "wants_fp": wants_fp,
    }


def _score_commutative_swap(
    op: str,
    lhs: str,
    rhs: str,
    clues: Mapping[str, Any],
    root_cause: str,
) -> tuple[int, list[str]]:
    both = f"{lhs} {rhs}"
    score = 0
    reasons: list[str] = []

    # Base preference by operator (arithmetic/bitwise > equality)
    if op in ("*", "+", "&", "|", "^"):
        score += 20
    else:
        score += 10

    if op in clues["ops_hint"]:
        score += 25
        reasons.append(f"matches asm op `{op}`")

    # Symbol / variable matches
    lhs_ids = set(_IDENT_RE.findall(lhs))
    rhs_ids = set(_IDENT_RE.findall(rhs))
    all_ids = lhs_ids | rhs_ids
    matched_names = sorted(all_ids & clues["names"])
    if matched_names:
        score += 35 * len(matched_names)
        reasons.append(f"mentions local(s) {', '.join(matched_names)}")

    matched_syms = sorted(all_ids & clues["asm_syms"])
    if matched_syms:
        score += 45 * len(matched_syms)
        reasons.append(f"mentions symbol(s) {', '.join(matched_syms)}")

    # Struct offset clues (e.g. `field_18` for offset 24)
    matched_offset = False
    for off in clues["offsets"]:
        hx = f"{off:x}"
        if re.search(rf"(?:0x0*{hx}\b|field_?(?:0x)?0*{hx}\b|unk_?(?:0x)?0*{hx}\b)", both, re.I):
            score += 30
            reasons.append(f"matches offset 0x{hx}")
            matched_offset = True
            break

    # Float / constant clues
    has_float_lit = bool(re.search(r"\b\d+\.\d+f?\b", both))
    has_num_lit = bool(re.search(r"\b(?:0x[0-9a-fA-F]+|\d+(?:\.\d+)?f?)\b", both))
    fp_signal = has_float_lit or any(
        tok in both for tok in ("f32", "f64", "float", "double", "deg2rad", "rad", "mag", "pos", "rot", "scale", "radius", ".x", ".y", ".z", "vol", "Vol")
    )
    if clues["wants_fp"]:
        if op in ("*", "+") and (fp_signal or matched_names or matched_syms or matched_offset):
            score += 20
            reasons.append("floating-point expression")
        else:
            return 0, []  # skip non-FP expressions for FPR patterns
    if clues["wants_const"] and has_num_lit:
        score += 20
        reasons.append("involves constant operand")

    # For R1 commutative-only, non-trivial two-operand arithmetic/bitwise expressions are prime targets
    if root_cause == "r1_commutative_only":
        if op in ("+", "*", "&", "|", "^"):
            # Slightly prefer non-literal-both expressions (two register operands)
            lhs_is_lit = bool(re.fullmatch(r"(?:0x[0-9a-fA-F]+|\d+(?:\.\d+)?f?)[uUlL]*", lhs.strip()))
            rhs_is_lit = bool(re.fullmatch(r"(?:0x[0-9a-fA-F]+|\d+(?:\.\d+)?f?)[uUlL]*", rhs.strip()))
            if not lhs_is_lit and not rhs_is_lit:
                score += 25
                reasons.append("two non-literal operands (R1 reg-reg candidate)")

    return score, reasons


def _find_commutative_expr_swaps(
    src: str,
    clean_src: str,
    fn_start_off: int,
    fn_end_off: int,
    root_cause: str,
    required_inversions: Sequence[Mapping[str, Any]],
) -> list[SwapCandidate]:
    clues = _collect_inversion_clues(required_inversions, root_cause)
    body_clean = clean_src[fn_start_off:fn_end_off]
    # Locate the opening `{` of the function body
    brace_rel = body_clean.find("{")
    if brace_rel == -1:
        return []
    scan_start = fn_start_off + brace_rel + 1
    scan_end = fn_end_off - 1
    segment = clean_src[scan_start:scan_end]

    # Split into statement-like chunks by `;` and `{`/`}` and `for(...)` / `if(...)` headers
    raw_hits: list[tuple[int, int, str, str, str]] = []
    chunk_start = 0
    for idx, ch in enumerate(segment):
        if ch in (";", "{", "}"):
            chunk = segment[chunk_start:idx]
            stripped_chunk = chunk.strip()
            if stripped_chunk and not _DECL_ONLY_RE.match(stripped_chunk + ";"):
                # Strip leading control keywords like `if`, `while`, `return`, `else`
                m_kw = re.match(r"^(\s*(?:else\s+)?(?:if|while|switch|return)\b)", chunk)
                adj = m_kw.end() if m_kw else 0
                raw_hits.extend(
                    _find_pure_commutative_swaps_in_expr(chunk[adj:], scan_start + chunk_start + adj)
                )
            chunk_start = idx + 1

    # Deduplicate by (abs_start, abs_end)
    seen_spans: set[tuple[int, int]] = set()
    candidates: list[SwapCandidate] = []
    min_score = 20 if root_cause == "r1_commutative_only" else 35

    for abs_start, abs_end, op, lhs, rhs in raw_hits:
        if (abs_start, abs_end) in seen_spans:
            continue
        seen_spans.add((abs_start, abs_end))
        orig_slice = src[abs_start:abs_end]
        # Skip if original slice spans multiple lines with comments inside
        if "//" in orig_slice or "/*" in orig_slice:
            continue
        score, reasons = _score_commutative_swap(op, lhs, rhs, clues, root_cause)
        if score < min_score:
            continue
        swapped_expr = f"{rhs} {op} {lhs}"
        if swapped_expr == orig_slice.strip():
            continue
        new_src = src[:abs_start] + swapped_expr + src[abs_end:]
        line_no = src.count("\n", 0, abs_start) + 1
        line_start = src.rfind("\n", 0, abs_start) + 1
        line_end = src.find("\n", abs_end)
        if line_end == -1:
            line_end = len(src)
        new_line_end = new_src.find("\n", line_start)
        if new_line_end == -1:
            new_line_end = len(new_src)
        reason_tail = f" ({'; '.join(reasons)})" if reasons else ""
        candidates.append(
            SwapCandidate(
                strategy="commutative_expr_swap",
                score=score,
                line=line_no,
                rationale=(
                    f"Swap side-effect-free commutative `{op}` operands on line {line_no}: "
                    f"`{lhs} {op} {rhs}` -> `{swapped_expr}`{reason_tail}."
                ),
                before_snippet=src[line_start:line_end],
                after_snippet=new_src[line_start:new_line_end],
                new_source=new_src,
            )
        )
    return candidates


def _make_unified_diff(orig: str, new: str, path_label: str) -> str:
    return "".join(
        difflib.unified_diff(
            orig.splitlines(keepends=True),
            new.splitlines(keepends=True),
            fromfile=path_label,
            tofile=path_label,
        )
    )


def find_swap_candidates_in_source(
    src: str,
    symbol: str,
    root_cause: str,
    *,
    required_inversions: Sequence[Mapping[str, Any]] = (),
    source_path: str = "source.cpp",
    max_candidates: int = 3,
) -> list[dict[str, Any]]:
    """Find ranked, side-effect-free swap candidate patches for one function (dry-run)."""
    span = find_function_span(src, symbol)
    if span is None:
        return []
    fn_start_off, fn_end_off, fn_start_line, fn_end_line = span
    clean_src = _strip_comments_keep_lines(src)
    src_lines = src.splitlines()
    clean_lines = clean_src.splitlines()

    cands: list[SwapCandidate] = []
    # 1. Local declaration / initialization reorder (when named locals are in required_inversions)
    if required_inversions:
        cands.extend(
            _find_local_order_swap(
                src_lines,
                clean_lines,
                fn_start_line - 1,
                min(fn_end_line - 1, len(src_lines) - 1),
                required_inversions,
            )
        )

    # 2. Commutative expression operand swaps
    if root_cause in (
        "r1_commutative_only",
        "fpr_volatile_eval_order",
        "volatile_eval_order_temp_vs_temp",
        "volatile_named_locals_order",
    ):
        cands.extend(
            _find_commutative_expr_swaps(
                src,
                clean_src,
                fn_start_off,
                fn_end_off,
                root_cause,
                required_inversions,
            )
        )

    # Rank highest score first, deterministic tie-break by line & snippet
    cands.sort(key=lambda c: (-c.score, c.line, c.after_snippet))

    out: list[dict[str, Any]] = []
    seen_patches: set[str] = set()
    for c in cands:
        patch = _make_unified_diff(src, c.new_source, source_path)
        if not patch or patch in seen_patches:
            continue
        seen_patches.add(patch)
        out.append({
            "strategy": c.strategy,
            "score": c.score,
            "line": c.line,
            "rationale": c.rationale,
            "before_snippet": c.before_snippet,
            "after_snippet": c.after_snippet,
            "patch": patch,
        })
        if len(out) >= max_candidates:
            break
    return out


def generate_swap_candidates(
    plan_data: Mapping[str, Any],
    *,
    root: Path = REPO_ROOT,
    plan_path: str | Path | None = None,
) -> dict[str, Any]:
    """Run dry-run mechanical swap discovery across all mechanical entries in *plan_data*."""
    src_cache: dict[Path, str] = {}
    results: list[dict[str, Any]] = []
    by_rc_total: Counter[str] = Counter()
    by_rc_found: Counter[str] = Counter()

    mechanical_entries = [
        f for f in plan_data.get("functions", [])
        if f.get("mechanical") or f.get("root_cause") in MECHANICAL_ROOT_CAUSES
    ]

    for entry in mechanical_entries:
        unit = str(entry.get("unit") or "")
        sym = str(entry.get("symbol") or "")
        rc = str(entry.get("root_cause") or "")
        src_rel = str(entry.get("source_path") or "")
        src_file = root / src_rel
        by_rc_total[rc] += 1

        if not src_file.is_file():
            results.append({
                "unit": unit,
                "source_path": src_rel,
                "symbol": sym,
                "root_cause": rc,
                "status": "source_missing",
                "strategy": None,
                "rationale": f"Source file not found: {src_rel}",
                "line": None,
                "before_snippet": None,
                "after_snippet": None,
                "patch": None,
                "patch_count": 0,
            })
            continue

        if src_file not in src_cache:
            src_cache[src_file] = src_file.read_text(encoding="utf-8", errors="replace")
        src_text = src_cache[src_file]

        patches = find_swap_candidates_in_source(
            src_text,
            sym,
            rc,
            required_inversions=entry.get("required_inversions") or (),
            source_path=src_rel,
        )
        if patches:
            by_rc_found[rc] += 1
            top = patches[0]
            results.append({
                "unit": unit,
                "source_path": src_rel,
                "symbol": sym,
                "root_cause": rc,
                "status": "candidate_found",
                "strategy": top["strategy"],
                "score": top["score"],
                "rationale": top["rationale"],
                "line": top["line"],
                "before_snippet": top["before_snippet"],
                "after_snippet": top["after_snippet"],
                "patch": top["patch"],
                "patch_count": len(patches),
                "alternate_patches": patches[1:],
            })
        else:
            results.append({
                "unit": unit,
                "source_path": src_rel,
                "symbol": sym,
                "root_cause": rc,
                "status": "no_safe_swap",
                "strategy": None,
                "score": 0,
                "rationale": "No side-effect-free commutative or init-order swap matched the required inversion.",
                "line": None,
                "before_snippet": None,
                "after_snippet": None,
                "patch": None,
                "patch_count": 0,
            })

    total = len(mechanical_entries)
    found = sum(by_rc_found.values())
    by_root_cause = {
        rc: {
            "total": by_rc_total[rc],
            "with_patch": by_rc_found[rc],
            "without_patch": by_rc_total[rc] - by_rc_found[rc],
        }
        for rc in sorted(by_rc_total)
    }
    return {
        "schema_version": 1,
        "generated_from": str(plan_path or DEFAULT_PLAN),
        "mode": "dry-run",
        "total_mechanical": total,
        "with_candidate_patch": found,
        "without_candidate_patch": total - found,
        "by_root_cause": by_root_cause,
        "candidates": results,
    }


def main(argv: Sequence[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description="Dry-run mechanical regalloc swap candidate generator")
    ap.add_argument("--plan", type=Path, default=DEFAULT_PLAN, help="Input regalloc_plan.json path")
    ap.add_argument("--out", type=Path, default=DEFAULT_OUT, help="Primary output swap_candidates.json path")
    ap.add_argument(
        "--copy-to",
        type=Path,
        default=DEFAULT_COPY_TO,
        help="Optional second destination (e.g. docs/evidence/regalloc/swap_candidates.json)",
    )
    args = ap.parse_args(argv)

    plan_data = json.loads(args.plan.read_text(encoding="utf-8"))
    report = generate_swap_candidates(plan_data, root=REPO_ROOT, plan_path=args.plan)

    payload = json.dumps(report, indent=2, ensure_ascii=False) + "\n"
    args.out.parent.mkdir(parents=True, exist_ok=True)
    args.out.write_text(payload, encoding="utf-8")
    if args.copy_to is not None and args.copy_to.resolve() != args.out.resolve():
        args.copy_to.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(args.out, args.copy_to)

    print(
        f"regalloc_swap (dry-run): {report['with_candidate_patch']}/{report['total_mechanical']} "
        f"mechanical functions got a candidate patch -> {args.out}"
    )
    for rc, counts in report["by_root_cause"].items():
        print(f"  {rc}: {counts['with_patch']}/{counts['total']}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
