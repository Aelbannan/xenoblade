"""Banned-construct counters that faithful's HARD categories do not cover.

Counted per file after masking comments and string literals.  The land gate
ratchets these per unit (no rise), so pre-existing legitimate uses (e.g. SDK
asm that retail really has) are tolerated while new ones are rejected.
"""
from __future__ import annotations

import re

_COMMENT = re.compile(r"//[^\n]*|/\*.*?\*/", re.S)
_STRING = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')

BANS: dict[str, re.Pattern[str]] = {
    # inline / function-level assembly
    "asm": re.compile(r"\b(?:asm|__asm__|__asm)\b\s*(?:[({]|volatile\b|[\w \t*:]+\()"),
    # any pragma other than include guards / plain push-pop bookkeeping
    "pragma": re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+(?!once\b)\w+", re.M),
    "line_directive": re.compile(r"^[ \t]*#[ \t]*line\b", re.M),
    "uintptr": re.compile(r"\buintptr_t\b"),
    "intrinsic": re.compile(
        r"\b__(?:lwbrx|lhbrx|stwbrx|sthbrx|sync|isync|eieio|mftb|cntlzw|rlwinm|rlwimi|"
        r"fnabs|frsqrte|fres|fsel|dcbz|dcbf|dcbst|dcbi|dcbt|icbi|mfspr|mtspr|mfmsr|mtmsr)\s*\("),
    # hand-written vtable / RTTI object references
    "hand_vtable": re.compile(r"\b__vt__\w+|\b__RTTI__\w+|\w+_typestr\b|\w+_hierarchy\b"),
    # any pre-mangled C++ name used as an identifier (calls, externs, addresses)
    "premangled": re.compile(r"\b[A-Za-z_]\w*?__(?:Q\d|\d+[A-Za-z_])\w*?F[A-Za-z0-9_]+\b"),
    # byte-array blobs with brace initialisers
    "byte_blob": re.compile(r"\b(?:u8|s8|char|unsigned\s+char)\s+\w+\s*\[[^\]]*\]\s*=\s*\{"),
    # local pointer bound to the address of one scalar member/local, used to
    # re-read the same object through a "view" (forces a reload / changes
    # register allocation): `const u32* pFlags = &self->flags;`.  Indexed
    # element addresses (`&a[i]`) and struct-typed members are not counted.
    "scalar_ptr_alias": re.compile(
        r"(?m)^[ \t]*(?:const\s+)?(?:u8|s8|u16|s16|u32|s32|u64|s64|int|unsigned(?:\s+int)?|"
        r"short|long|f32|f64|float|double|bool|BOOL)\s*(?:const\s+)?\*\s*\w+\s*=\s*"
        r"&\s*[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*\s*;"),
    # local pointer bound to a *cast* address of a plain object:
    # `Vec* pMag = (Vec*)&magIn;` (the same object seen through another type).
    "cast_addr_alias": re.compile(
        r"(?m)^[ \t]*(?:const\s+)?[A-Za-z_][\w:]*\s*\*\s*\w+\s*=\s*"
        r"\(\s*(?:const\s+)?[A-Za-z_][\w:]*\s*\*\s*\)\s*&\s*[A-Za-z_]\w*\s*;"),
    # extern data declared under an address-suffixed name instead of its real
    # name (`extern const GXColorS10 DefaultBlackColor_8066B550;`).
    "addr_extern": re.compile(
        r"\bextern\b[^;(){}\n]*?\b(?!lbl_)[A-Za-z_]\w*_[89][0-9A-Fa-f]{7}\s*(?:\[[^\]]*\]\s*)*;"),
    # a named function called through a cast to another function-pointer type,
    # to drop/retype arguments or change linkage at one call site:
    # `((void (*)(T*))fn)(this);`, `((void (*)(void*))(void (*)())fn)(p);`,
    # `reinterpret_cast<void (*)(T*)>(fn)(p);`.  Calls through vtable slots or
    # member pointers (`((F)self->cb)(x)`, `((void(*)(int))tbl[i])(x)`) and
    # typedef'd casts are not counted.
    "callcast_view": re.compile(
        r"\(\s*(?:\(\s*[A-Za-z_][^()]*\(\s*\*\s*\)\s*\([^()]*\)\s*\)\s*)+[A-Za-z_][\w:]*\s*\)\s*\("
        r"|\b(?:reinterpret_cast|static_cast)\s*<[^<>;]*\(\s*\*\s*\)\s*\([^<>;]*>\s*"
        r"\(\s*[A-Za-z_][\w:]*\s*\)\s*\("),
    # an existing inline/library helper hand-expanded at a call site.  Only the
    # compiler-shaped expansions that original source never spells out are
    # counted:
    #  - the EH rethrow wrapper MWCC emits around a placement-new construct
    #    (`try { *ptr = v; } catch (...) { throw; }`: reslist::push_back and
    #    friends open-coded);
    #  - a null-guarded *cast* pointer adjust (`if (b != nullptr) s =
    #    ((T*)b) + 1; else s = nullptr;`: a null-checked base/slot lookup
    #    helper open-coded).  Uncast `if (h) t = h->next; else t = NULL;` (SDK C)
    #    is not counted;
    #  - an XOR of two relational results (`(a >= 0.0f) ^ (b >= 0.0f)`:
    #    CPlane::isDifferentSide-style sign test open-coded).
    "open_coded_inline": re.compile(
        r"\bcatch\s*\(\s*\.\.\.\s*\)\s*\{\s*throw\s*;\s*\}"
        r"|\bif\s*\(\s*(?P<oci_b>[A-Za-z_]\w*)\s*(?:!=\s*(?:nullptr|NULL|0)\s*)?\)\s*"
        r"(?P<oci_s>[A-Za-z_]\w*)\s*=\s*\(*\s*\(\s*(?:const\s+)?[A-Za-z_][\w:]*\s*\*\s*\)\s*"
        r"(?P=oci_b)\b[^;{}]*;\s*else\s+(?P=oci_s)\s*=\s*(?:nullptr|NULL|0)\s*;"
        r"|\(\s*[\w.\->\[\]]+\s*(?:>=|<=|<|>)\s*[\w.\-]+f?\s*\)\s*\^\s*"
        r"\(\s*[\w.\->\[\]]+\s*(?:>=|<=|<|>)\s*[\w.\-]+f?\s*\)"),
}

# file-local `static inline` helper with exactly one call site: the typical
# shape of an invented helper whose only purpose is to perturb inlining /
# register allocation (or to relocate a banned construct out of sight).
_STATIC_INLINE = re.compile(
    r"\bstatic\s+(?:inline|__inline)\b[^;{}()]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*(?:const\s*)?\{")


def _single_use_static_inline(code: str) -> int:
    hits = 0
    for name in set(_STATIC_INLINE.findall(code)):
        if len(re.findall(rf"\b{re.escape(name)}\s*\(", code)) == 2:  # definition + one call
            hits += 1
    return hits


# Per-TU re-specialization of a shared monolib container template (reslist
# family, resvector, fixed_vector) instead of using the library header:
#  - an explicit class specialization `template<> class __declspec(novtable)
#    _reslist_base<T> {...};` re-declaring its layout / vtable handling;
#  - an out-of-line member body for one concrete instantiation,
#    `template <> _reslist_base<T>::~_reslist_base() {...}` or (inside a class
#    specialization) `reslist<T>::~reslist() {...}`.
# The library's own generic definitions (`template <typename T>
# reslist<T>::...`), explicit instantiations (`template class reslist<T>;`),
# ordinary uses, and specializations of other templates (PtrSingleton statics,
# CTTask, ...) are not counted.
_LIB_TMPL = r"(?:_reslist_base|reslist|_reslist_node|_reslist_node_item|_reslist_iterator|resvector|fixed_vector)"
_LIB_TMPL_CLASS = re.compile(
    r"\btemplate\s*<\s*>\s*(?:class|struct)\s+(?:__declspec\s*\([^()]*\)\s*)?(?:mtl\s*::\s*)?"
    + _LIB_TMPL + r"\s*<")
# member body: `<prefix on the same line> NAME<args>::member(params) [const] {`
_LIB_TMPL_MEMBER = re.compile(
    r"\b" + _LIB_TMPL + r"\s*<[^;{}()\n]*?>\s*::\s*~?[A-Za-z_]\w*\s*\([^;{}]*\)\s*(?:const\s*)?\{")
_LIB_TMPL_MEMBER_PREFIX = re.compile(
    r"[ \t]*(?:template\s*<\s*>\s*)?(?:(?:inline|static|virtual)\s+)*"
    r"(?:(?!template\b)[A-Za-z_][\w:<>*&, \t]*?[ \t*&]+)?(?:mtl\s*::\s*)?")
_GENERIC_TMPL_HEAD = re.compile(r"\btemplate\s*<[^<>]*\w[^<>]*>\s*$")


def _lib_template_respecialize(code: str) -> int:
    if "reslist" not in code and "resvector" not in code and "fixed_vector" not in code:
        return 0
    hits = len(_LIB_TMPL_CLASS.findall(code))
    for m in _LIB_TMPL_MEMBER.finditer(code):
        line_start = code.rfind("\n", 0, m.start()) + 1
        if not _LIB_TMPL_MEMBER_PREFIX.fullmatch(code, line_start, m.start()):
            continue
        if not _GENERIC_TMPL_HEAD.search(code[max(0, line_start - 200):line_start]):
            hits += 1
    return hits


# `extern "C"` function declaration/definition whose name is a hand-written
# C++-mangled symbol (`extern "C" void __ct__13CPcKizunagramFv(T* self);`),
# either on one line or inside an `extern "C" { ... }` block: the reloc name is
# matched without declaring or calling the real member/ctor/dtor.  Counted on
# comment-masked text (string masking would blank the `"C"`).
_PREMANGLED_NAME = re.compile(r"[A-Za-z_]\w*?__(?:Q\d|\d+[A-Za-z_])\w*?F[A-Za-z0-9_]+")
_EXTERN_C = re.compile(r'\bextern\s*"C"\s*')
_FN_NAME = re.compile(r"\b([A-Za-z_]\w*)\s*\(")


_BRACE_SEMI = re.compile(r"[{};]")
_STMT_END = re.compile(r"[;{]")
_SKIP_NAMES = {"__declspec", "__attribute__", "__attribute", "decltype", "alignas"}


def _decl_name_is_premangled(stmt: str) -> bool:
    for n in _FN_NAME.finditer(stmt):
        if n.group(1) not in _SKIP_NAMES:
            return bool(_PREMANGLED_NAME.fullmatch(n.group(1)))
    return False


def _premangled_c_decl(code: str) -> int:
    hits = 0
    for m in _EXTERN_C.finditer(code):
        i = m.end()
        if not code.startswith("{", i):  # one-line form
            e = _STMT_END.search(code, i)
            hits += _decl_name_is_premangled(code[i:e.start() if e else len(code)])
            continue
        # extern "C" { ... } block: each top-level declarator (bodies skipped)
        depth, start = 0, i + 1
        for t in _BRACE_SEMI.finditer(code, i):
            c = t.group(0)
            if c == "{":
                if depth == 1:
                    hits += _decl_name_is_premangled(code[start:t.start()])
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    break
            elif depth == 1:
                hits += _decl_name_is_premangled(code[start:t.start()])
            if depth == 1:
                start = t.end()
    return hits


# A vtable stored into an object by hand through a cast l-value instead of a
# real ctor/dtor installing the vptr:
#   `*(void**)item = __vt__12CScnItemAnim;`, `*(void**)p = (void*)CScnItemIdVtable;`,
#   `reinterpret_cast<u32*>(p)[0x15] = (u32)__vt__Q22cf11CTaskREvent + 0x24;`,
#   `((u32*)p)[0] = (u32)vtable;`, `*(void**)self = lbl_eu_805375F0;`.
# L-value: `*(T*)x`, `*reinterpret_cast<T*>(x)`, `((T*)x)[n]`,
# `reinterpret_cast<T*>(x)[n]`; r-value (after casts): a `__vt__` symbol or a
# name containing vtable/vtbl (compiler-emitted or invented extern), or a
# retail `lbl_` label.  Weighted: a compiler/invented vtable store counts 3, a
# retail-label store 1 (the tolerated legacy novtable spelling), so renaming
# label stores to compiler vtables, or respelling a named vptr member store
# (`self->mVtable = lbl_…`) as a cast store, both read as a rise.  Comparisons,
# member stores and reads are not counted.
_VPTR_T = r"(?:const\s+)?(?!(?:f32|f64|float|double)\b)[\w:]+\s*\*+"  # not a float-pool store
_VPTR_LHS = (
    r"(?:\*\s*\(\s*" + _VPTR_T + r"\s*\)\s*\(?\s*[A-Za-z_][\w.\->]*\s*\)?"
    r"|\*\s*reinterpret_cast\s*<\s*" + _VPTR_T + r"\s*>\s*\(\s*[A-Za-z_][\w.\->]*\s*\)"
    r"|\(\s*\(\s*" + _VPTR_T + r"\s*\)\s*[A-Za-z_][\w.\->]*\s*\)\s*\[[^\];]*\]"
    r"|reinterpret_cast\s*<\s*" + _VPTR_T + r"\s*>\s*\(\s*[A-Za-z_][\w.\->]*\s*\)\s*\[[^\];]*\])"
    r"\s*=(?!=)\s*"
    r"(?:\(\s*(?:const\s+)?[\w:]+\s*\**\s*\)\s*|reinterpret_cast\s*<[^<>;]*>\s*\(\s*)*\(?\s*")
_VPTR_NAMED = re.compile(_VPTR_LHS + r"(?:__vt__\w+|\w*(?:[Vv]table|[Vv]tbl|VTable|VTBL)\w*)\b")
_VPTR_LABEL = re.compile(_VPTR_LHS + r"lbl_\w+\b")


def _hand_vptr_store(code: str) -> int:
    if "=" not in code:
        return 0
    return 3 * len(_VPTR_NAMED.findall(code)) + len(_VPTR_LABEL.findall(code))


def mask(text: str) -> str:
    """Blank comments and string/char literals, preserving offsets and newlines."""
    def blank(m: re.Match[str]) -> str:
        return "".join("\n" if c == "\n" else " " for c in m.group(0))
    return _STRING.sub(blank, _COMMENT.sub(blank, text))


def _blank(m: re.Match[str]) -> str:
    return "".join("\n" if c == "\n" else " " for c in m.group(0))


def count(text: str) -> dict[str, int]:
    code = mask(text)
    out = {name: len(p.findall(code)) for name, p in BANS.items()}
    out["single_use_inline"] = _single_use_static_inline(code)
    out["lib_template_respecialize"] = _lib_template_respecialize(code)
    out["hand_vptr_store"] = _hand_vptr_store(code)
    out["premangled_c_decl"] = _premangled_c_decl(_COMMENT.sub(_blank, text))
    return out


# Snapshot stamp: a baseline measured with a different counter set must be
# re-measured, otherwise every pre-existing hit of a new counter reads as a rise.
KEYS = tuple(sorted([*BANS, "single_use_inline", "premangled_c_decl", "lib_template_respecialize",
                     "hand_vptr_store"]))
