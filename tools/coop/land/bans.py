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
    # inline / function-level assembly (including compat.h ASM / ASM_VOLATILE macros)
    "asm": re.compile(r"\b(?:asm|__asm__|__asm|ASM|ASM_VOLATILE)\b\s*(?:[({]|volatile\b|[\w \t*:]+\()"),
    # any pragma other than include guards / plain push-pop bookkeeping
    "pragma": re.compile(r"^[ \t]*#[ \t]*pragma[ \t]+(?!once\b)\w+", re.M),
    "line_directive": re.compile(r"^[ \t]*#[ \t]*line\b", re.M),
    "uintptr": re.compile(r"\buintptr_t\b"),
    "const_cast": re.compile(r"\bconst_cast\s*<"),
    # inline strict-aliasing pointer-cast type-punning: `*(u32*)&f`, `*reinterpret_cast<u32*>(&x)`
    "ptr_pun_deref": re.compile(
        r"\*\s*(?:\(\s*(?:const\s+)?(?:volatile\s+)?(?:u8|s8|u16|s16|u32|s32|u64|s64|"
        r"f32|f64|float|double|int|unsigned(?:\s+int)?|short|long|char|void\s*\*)\s*\*\s*\)\s*&\s*[A-Za-z_]"
        r"|reinterpret_cast\s*<\s*(?:const\s+)?(?:volatile\s+)?(?:u8|s8|u16|s16|u32|s32|u64|s64|"
        r"f32|f64|float|double|int|unsigned(?:\s+int)?|short|long|char|void\s*\*)\s*\*\s*>\s*\(\s*&\s*[A-Za-z_])"),
    # manual vtable / indirect function-pointer call through a cast:
    # `((void* (*)(void*))(((void**)*(void**)p)[0x3c / 4]))(p)` or `((void (*)())*(u32*)&cb)()`
    "hand_vptr_call": re.compile(
        r"\(\s*\(\s*[A-Za-z_][^()\n]*\(\s*\*\s*\)\s*\([^()\n]*\)\s*\)\s*[^;\n]*(?:\[|\*\s*\()"),
    # `memset(this, ...)` / `std::memset(this, ...)` (vptr-clobbering / raw-memory init hazard)
    "memset_this": re.compile(r"\bmemset\s*\(\s*this\b"),
    # manual destructor call: `marker->~Pane()`
    "manual_dtor_call": re.compile(r"->\s*~[A-Za-z_]\w*\s*\("),
    # true self-assignment no-op at statement start (`step = step;`, not `p->x = x;`)
    "self_assign": re.compile(r"(?m)^[ \t]+([A-Za-z_]\w*)\s*=\s*\1\s*;"),
    # `delete (void*)p;` (undefined behavior in C++)
    "delete_void_ptr": re.compile(r"\bdelete\s*\(\s*void\s*\*\s*\)"),
    "intrinsic": re.compile(
        r"\b__(?:lwbrx|lhbrx|stwbrx|sthbrx|sync|isync|eieio|mftb|cntlzw|rlwinm|rlwimi|"
        r"fnabs|frsqrte|fres|fsel|dcbz|dcbf|dcbst|dcbi|dcbt|icbi|mfspr|mtspr|mfmsr|mtmsr)\s*\("),
    # hand-written vtable / RTTI object references
    "hand_vtable": re.compile(r"\b__vt__\w+|\b__RTTI__\w+|\w+_typestr\b|\w+_hierarchy\b"),
    # any pre-mangled C++ name used as an identifier (calls, externs, addresses)
    "premangled": re.compile(r"\b[A-Za-z_]\w*?__(?:Q\d|\d+[A-Za-z_])\w*?F[A-Za-z0-9_]+\b"),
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


# Byte-array blobs with brace initialisers: file-scope/section/label blobs and
# large arrays (> 8 bytes) are counted; tiny function-local lookup tables
# (<= 8 bytes, e.g. `u8 style[4] = {0x10, 0x12, 0x11, 0x13};`) are exempt.
# Named `static const` lookup tables that the code indexes by name
# (`static const u8 sPcSlot[11] = {...}; ... sPcSlot[id - 1]`) are exempt at
# any scope and size: internal linkage + a by-name subscript means semantic
# data, not a dumped byte range standing in for a type.
_BYTE_BLOB = re.compile(r"\b(?:u8|s8|char|unsigned\s+char)\s+([A-Za-z_]\w*)\s*\[([^\]]*)\]\s*=\s*\{")
_NON_LOCAL_BRACE = re.compile(r"\b(?:namespace|extern)\b")
_BLOB_ATTR = re.compile(r"\b(?:extern|__declspec|__attribute__)\b")
_BYTE_BLOB_LOCAL_MAX = 8
_STATIC_CONST = re.compile(r"\bstatic\b.*\bconst\b|\bconst\b.*\bstatic\b")


def _indexed_static_const_table(name: str, prefix: str, code: str, decl_at: int) -> bool:
    """`static const` byte table used by name on some other line: read by
    subscript (`name[i]`), or named whole as a record (`{ sIds, sCmd, 0 }`,
    `p = sTbl`), where the array decays to a pointer to its first byte.

    Address-of, cast and pointer-arithmetic forms (`&blob[0xC]`, `&blob`,
    `(u32)blob`, `blob + 0xC`) are offsets into or the base of a dumped range,
    so they never count as a by-name use.
    """
    if name.startswith("lbl_") or _BLOB_ATTR.search(prefix) or not _STATIC_CONST.search(prefix):
        return False
    decl_line = code.rfind("\n", 0, decl_at)
    use = re.compile(r"(?<![\w.>])" + re.escape(name) + r"(?!\w)(\s*\[)?")
    for u in use.finditer(code):
        if code.rfind("\n", 0, u.start()) == decl_line:
            continue
        if code[:u.start()].rstrip().endswith("&"):
            continue
        if not u.group(1):
            before = code[:u.start()].rstrip()
            after = code[u.end():].lstrip()
            # `sizeof(blob)`, `(u32)blob`, `blob + 0xC`: size or offset of a dumped range
            if before.endswith(("sizeof(", ")")) or after.startswith(("+", "-")):
                continue
        return True
    return False


def _byte_blob_size(dim: str, code: str, brace_end: int) -> int | None:
    d = dim.strip()
    if d:
        try:
            return int(d, 0)
        except ValueError:
            return None
    close = code.find("}", brace_end)
    if close == -1:
        return None
    inner = code[brace_end:close].strip()
    if "{" in inner:
        return None
    if not inner:
        return 0
    return len([e for e in inner.split(",") if e.strip()])


def _byte_blob(code: str) -> int:
    if "{" not in code:
        return 0
    matches = list(_BYTE_BLOB.finditer(code))
    if not matches:
        return 0
    hits = 0
    stack: list[str] = []
    pos = 0
    for m in matches:
        target = m.start()
        while pos < target:
            c = code[pos]
            if c == "{":
                lo = max(code.rfind(";", 0, pos), code.rfind("{", 0, pos), code.rfind("}", 0, pos)) + 1
                hdr = code[lo:pos]
                stack.append("ns" if _NON_LOCAL_BRACE.search(hdr) else "block")
            elif c == "}":
                if stack:
                    stack.pop()
            pos += 1
        is_local = "block" in stack
        name, dim = m.group(1), m.group(2)
        sz = _byte_blob_size(dim, code, m.end())
        ls = code.rfind("\n", 0, target) + 1
        prefix = code[ls:target]
        if (is_local and not _BLOB_ATTR.search(prefix) and not name.startswith("lbl_")
                and sz is not None and 0 <= sz <= _BYTE_BLOB_LOCAL_MAX):
            continue
        if _indexed_static_const_table(name, prefix, code, target):
            continue
        hits += 1
    return hits


# Scalar (integer/bool/null literal, integer cast, or integer-typed local/param/field)
# cast to a class pointer and used as `this` for a member call:
#   `((CfGameManager*)1)->resetGameFlags();`
#   `((mpfsys::UnkClass_80471EC8*)billboard->texMap)->setFogIndex();`
#   `((CLibCri*)slot->handle)->stopStream();`
# Pointer-to-pointer casts (`((Pane*)parent)->PrependChild()`, `((T*)((u8*)p + 8))->m()`)
# are not counted.
_SCALAR_TY = (
    r"(?:const\s+|volatile\s+|static\s+|extern\s+|register\s+)*"
    r"(?:(?:unsigned|signed)\s+(?:char|short|int|long(?:\s+long)?)|"
    r"u8|s8|u16|s16|u32|s32|u64|s64|int|unsigned|signed|short|long|char|bool|BOOL|size_t|ptrdiff_t)"
    r"(?:\s+const)?"
)
_SCALAR_DECL = re.compile(
    r"(?:^|[;{},(\n])\s*" + _SCALAR_TY + r"\s+([A-Za-z_]\w*)\s*(?=[;=,)\n])")
_PTR_DECL = re.compile(
    r"(?:^|[;{},(\n])\s*(?:const\s+|volatile\s+|static\s+|extern\s+)*"
    r"[A-Za-z_][\w:<>]*\s*\*+\s*(?:const\s+)?([A-Za-z_]\w*)\s*(?=[;=,)\n\[])")
_CAST_THIS_CALL = re.compile(
    r"(?:\(\s*\(\s*(?:const\s+)?[A-Za-z_][\w:]*\s*\*\s*\)\s*(?P<e1>[^;{}\n]+?)\s*\)"
    r"|\breinterpret_cast\s*<\s*(?:const\s+)?[A-Za-z_][\w:]*\s*\*\s*>\s*\(\s*(?P<e2>[^;{}\n]+?)\s*\))"
    r"\s*->\s*~?[A-Za-z_]\w*\s*\(")
_INT_OR_NULL_LIT = re.compile(r"^[+-]?\s*(?:0[xX][0-9A-Fa-f]+|[0-9]+)[uUlL]*$|^(?:true|false|NULL|nullptr)$")
_SCALAR_CAST = re.compile(r"^\(\s*" + _SCALAR_TY + r"\s*\)|^static_cast\s*<\s*" + _SCALAR_TY + r"\s*>")
_IDENT_OR_MEMBER = re.compile(r"^[A-Za-z_]\w*(?:\s*(?:->|\.)\s*[A-Za-z_]\w*)*$")
_PTR_ARITH_BASE = re.compile(r"\(\s*(?:const\s+)?(?:u8|s8|char|unsigned\s+char|void)\s*\*")
_CONTROL_HDR = re.compile(r"^\s*(?:if|for|while|switch|catch|else|do|try)\b")
_CONTAINER_HDR = re.compile(r"\b(?:namespace|extern|class|struct|union)\b")


def _strip_outer_parens(s: str) -> str:
    s = s.strip()
    while s.startswith("(") and s.endswith(")"):
        depth = 0
        matched = True
        for i, c in enumerate(s):
            if c == "(":
                depth += 1
            elif c == ")":
                depth -= 1
                if depth == 0 and i != len(s) - 1:
                    matched = False
                    break
        if matched and depth == 0:
            s = s[1:-1].strip()
        else:
            break
    return s


def _enclosing_fn_start(code: str, pos: int) -> int:
    """Start of the enclosing function signature containing *pos* (C++98: no nested functions)."""
    depth = 0
    i = pos
    while i > 0:
        ob = code.rfind("{", 0, i)
        cb = code.rfind("}", 0, i)
        if ob < 0 and cb < 0:
            return 0
        if cb > ob:
            depth += 1
            i = cb
            continue
        if depth > 0:
            depth -= 1
            i = ob
            continue
        lo = max(code.rfind(";", 0, ob), code.rfind("{", 0, ob), code.rfind("}", 0, ob)) + 1
        hdr = code[lo:ob]
        if _CONTAINER_HDR.search(hdr):
            return lo
        if ")" in hdr and not _CONTROL_HDR.match(hdr):
            return lo
        i = ob
    return 0


def _scalar_this_cast(code: str) -> int:
    if "->" not in code:
        return 0
    matches = list(_CAST_THIS_CALL.finditer(code))
    if not matches:
        return 0
    scalar_decls = [(m.start(), m.group(1)) for m in _SCALAR_DECL.finditer(code)]
    ptr_decls = [(m.start(), m.group(1)) for m in _PTR_DECL.finditer(code)]
    scalar_names = {nm for _, nm in scalar_decls}
    ptr_names = {nm for _, nm in ptr_decls}
    hits = 0
    for m in matches:
        expr = _strip_outer_parens(m.group("e1") or m.group("e2") or "")
        if not expr or _PTR_ARITH_BASE.search(expr):
            continue
        if _INT_OR_NULL_LIT.match(expr) or _SCALAR_CAST.match(expr):
            hits += 1
            continue
        if _IDENT_OR_MEMBER.match(expr):
            leaf = re.split(r"->|\.", expr)[-1].strip()
            if "->" not in expr and "." not in expr:
                m_start = m.start()
                fn_lo = _enclosing_fn_start(code, m_start)
                loc_sc = {nm for pos, nm in scalar_decls if fn_lo <= pos < m_start}
                loc_pt = {nm for pos, nm in ptr_decls if fn_lo <= pos < m_start}
                if leaf in loc_sc and leaf not in loc_pt:
                    hits += 1
                elif leaf not in loc_pt and leaf in scalar_names and leaf not in ptr_names:
                    hits += 1
            else:
                if leaf in scalar_names and leaf not in ptr_names:
                    hits += 1
    return hits


# pseudo_member: a member function written as a C-style free function,
# ``void CPartyStateWin_StateOpen(CPartyStateWin* win) {…}`` instead of
# ``void CPartyStateWin::StateOpen() {…}``.  The existing ``self`` smell only
# sees the parameter *name*; this keys on the owner prefix + owner-typed first
# parameter, so renaming ``self`` to ``win`` does not hide it.
#
# Definition head at line start: optional storage/qualifier words, a return
# type, then ``Prefix_name(`` and a first parameter ``[const] T [const] *``.
# The rest of the parameter list may span lines; it must close and open a body.
_PSEUDO_MEMBER_DEF = re.compile(
    r"(?m)^[ \t]*"
    r"(?:(?:static|inline|extern|const|volatile|unsigned|signed|struct|class|enum|"
    r"__declspec\s*\([^()]*\)|__attribute__\s*\(\([^()]*\)\))\s+)*"
    r"(?!(?:return|else|new|delete|goto|case|throw|typedef|using|do)\b)"
    r"[A-Za-z_][\w:]*(?:\s*<[^<>;{}()]*>)?[\s*&]+"
    r"(?<![:\w])(?P<name>(?P<prefix>[A-Za-z][A-Za-z0-9]*)_(?P<rest>[A-Za-z]\w*))\s*\(\s*"
    r"(?:const\s+|volatile\s+|struct\s+|class\s+)*(?P<ptype>[A-Za-z_][\w:]*)\s*(?:const\s*)?\*"
    r"[^;{}]*?\)\s*(?:const\s*)?\{")
_ADDR_SUFFIX = re.compile(r"_[89][0-9A-Fa-f]{7}\b")
_TYPE_USE = re.compile(r"\b((?:[A-Za-z_]\w*::)*[A-Z]\w*)\s*(?:\*|&|::)")
_TYPE_DECL = re.compile(r"\b(?:class|struct)\s+([A-Za-z_]\w*)")


_CAMEL_TOKEN = re.compile(r"[A-Z]+(?![a-z])|[A-Z]?[a-z]+|\d+")


def _owns(prefix: str, type_name: str) -> bool:
    """Does class *type_name* plausibly own methods spelled ``prefix_*``?

    ``Prefix`` / ``CPrefix`` (case-insensitive), a leading abbreviation of the
    type (``CBattleMan`` for ``CBattleManager``), or the prefix spelling whole
    CamelCase words of the type (``MakeCrystal`` in ``CModelDispMakeCrystal``,
    ``cfCam`` in ``CfCamFollow``).  An all-lowercase prefix (``obj_``,
    ``list_``) only matches exactly: as a word it is generic, not an owner.
    """
    t_raw = type_name.rsplit("::", 1)[-1]
    t, p = t_raw.lower(), prefix.lower()
    if t in (p, "c" + p):
        return True
    if len(p) < 3 or prefix == p:
        return False
    if t.startswith((p, "c" + p)):
        return True  # leading abbreviation: ``CBattleMan`` -> ``CBattleManager``
    starts, ends = set(), set()
    for m in _CAMEL_TOKEN.finditer(t_raw):
        starts.add(m.start())
        ends.add(m.end())
    i = t.find(p)
    while i >= 0:
        if i in starts and i + len(p) in ends:
            return True
        i = t.find(p, i + 1)
    return False


_CLASS_HEAD = re.compile(r"\b(?:class|struct|union)\b(?:[^;(){}]|\([^(){};]*\))*$")  # allows __declspec(...)


def _class_bodies(code: str) -> list[tuple[int, int]]:
    """``(open, close)`` brace offsets of every class/struct/union body in masked *code*."""
    out: list[tuple[int, int]] = []
    stack: list[tuple[int, bool]] = []
    prev = 0  # end of the previous `;`/`{`/`}` token: the head of a `{` starts here
    for m in _BRACE_SEMI.finditer(code):
        c, i = m.group(), m.start()
        if c == "{":
            stack.append((i, bool(_CLASS_HEAD.search(code, prev, i))))
        elif c == "}" and stack:
            lo, is_class = stack.pop()
            if is_class:
                out.append((lo, i))
        prev = i + 1
    return out


def _pseudo_member(code: str) -> int:
    """Count free-function definitions shaped like a member written as a C function.

    ``void CPartyStateWin_StateOpen(CPartyStateWin* win) {`` and
    ``static void KyoshinHeap_Free38(void* p) {`` (when the file names a
    ``KyoshinHeap`` type) are counted; ``CFoo::Bar_Baz(...)`` member
    definitions, declarations, calls, address-suffixed names
    (faithful ``addr_func``) and hand-mangled names (``premangled``) are not.
    *code* must already be masked (comments/strings blanked).
    """
    types: set[str] | None = None
    bodies: list[tuple[int, int]] | None = None
    n = 0
    for m in _PSEUDO_MEMBER_DEF.finditer(code):
        name, prefix, ptype = m.group("name"), m.group("prefix"), m.group("ptype")
        if "__" in name or _ADDR_SUFFIX.search(name):
            continue
        if bodies is None:
            bodies = _class_bodies(code)
        if any(lo < m.start() < hi for lo, hi in bodies):
            continue  # defined inside a class body: already a member (odd name only)
        if ptype == "void":
            if types is None:
                types = {t.rsplit("::", 1)[-1] for t in _TYPE_USE.findall(code)}
                types |= set(_TYPE_DECL.findall(code))
            if not any(_owns(prefix, t) for t in types if t != name):
                continue
        elif not _owns(prefix, ptype):
            continue
        n += 1
    return n


def pseudo_member_count(text: str) -> int:
    """``pseudo_member`` hits in raw *text* (masks comments/strings itself; no path scoping)."""
    return _pseudo_member(mask(text))


# Path scope of ``pseudo_member``: project C++ only.  ``Prefix_name(T* p)`` is the
# real spelling in C translation units and in the vendored C/C++ trees (CriWare,
# RVL SDK, nw4r, MSL/Runtime), and generated ``*.ctx.c`` context files are not source.
_PM_PROJECT_ROOTS = ("src/", "include/", "libs/monolib/")
_PM_CXX_SUFFIXES = (".cpp", ".hpp", ".h", ".inc")


def pseudo_member_applies(path: str | None) -> bool:
    """Is ``pseudo_member`` counted for *path*?  ``None`` (bare text) counts."""
    if path is None:
        return True
    p = str(path).replace("\\", "/")
    return p.startswith(_PM_PROJECT_ROOTS) and p.endswith(_PM_CXX_SUFFIXES) and not p.endswith(".ctx.c")


# Pre-#include `#define` in a `.cpp` file (e.g. `#define IWORK_EVENT_INLINE_DTOR`)
# that mutates shared-header semantics per TU (ODR hazard).
_FIRST_INCLUDE = re.compile(r"(?m)^[ \t]*#[ \t]*include\b")
_DEFINE_LINE = re.compile(r"(?m)^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)")
_IFNDEF_GUARD = re.compile(r"(?m)^[ \t]*#[ \t]*ifndef[ \t]+([A-Za-z_]\w*)[ \t]*\r?\n[ \t]*#[ \t]*define[ \t]+\1\b")


def pre_include_define_applies(path: str | None) -> bool:
    """Applies to C++ source TUs (not headers, which have include guards)."""
    if path is None:
        return True
    p = str(path).replace("\\", "/")
    return p.endswith((".cpp", ".cc", ".cp")) and not p.endswith(".ctx.c")


def _pre_include_define(code: str) -> int:
    m_inc = _FIRST_INCLUDE.search(code)
    if not m_inc:
        return 0
    head = code[:m_inc.start()]
    guards = {m.group(1) for m in _IFNDEF_GUARD.finditer(head)}
    return sum(1 for m in _DEFINE_LINE.finditer(head) if m.group(1) not in guards)


def pre_include_define_count(text: str) -> int:
    """``pre_include_define`` hits in raw *text* (masks comments/strings itself)."""
    return _pre_include_define(mask(text))


# Pointer-to-integer casts using `u32`/`s32`/`int`/`long` (bypassing the `uintptr_t` ban):
#   `(u32)&ColiBuildXformTranslate`, `reinterpret_cast<u32>(ptr)`, `(u32)table` (when `table` is a pointer).
_INT_CAST_TY = r"(?:u32|s32|int|unsigned(?:\s+int)?|long|unsigned\s+long)"
_ADDR_TO_INT_CAST = re.compile(r"\(\s*" + _INT_CAST_TY + r"\s*\)\s*&\s*[A-Za-z_]")
_REINT_TO_INT_CAST = re.compile(r"\breinterpret_cast\s*<\s*" + _INT_CAST_TY + r"\s*>\s*\(")
_IDENT_TO_INT_CAST = re.compile(r"\(\s*" + _INT_CAST_TY + r"\s*\)\s*([A-Za-z_]\w*)\b(?!\s*(?:\(|->|\.|\[))")


# Float locals are scalars too (`(s32)rate` with `f32 rate`): a float->int conversion is
# not a pointer cast, even when a same-named `f32* rate` parameter exists elsewhere.
_FLOAT_DECL = re.compile(
    r"(?:^|[;{},(\n])\s*(?:const\s+|volatile\s+|static\s+|register\s+)*"
    r"(?:f32|f64|float|double)\s+([A-Za-z_]\w*)\s*(?=[;=,)\n])")


def _ptr_to_int_cast(code: str) -> int:
    hits = len(_ADDR_TO_INT_CAST.findall(code)) + len(_REINT_TO_INT_CAST.findall(code))
    cands = list(_IDENT_TO_INT_CAST.finditer(code))
    if not cands:
        return hits
    scalar_names = {m.group(1) for m in _SCALAR_DECL.finditer(code)}
    scalar_names |= {m.group(1) for m in _FLOAT_DECL.finditer(code)}
    ptr_names = {m.group(1) for m in _PTR_DECL.finditer(code)}
    for m in cands:
        nm = m.group(1)
        if nm in ptr_names and nm not in scalar_names:
            hits += 1
    return hits


def ptr_to_int_cast_count(text: str) -> int:
    """``ptr_to_int_cast`` hits in raw *text* (masks comments/strings itself)."""
    return _ptr_to_int_cast(mask(text))


# Comment-stripped (strings-intact) counters:
_CHAR_LITERAL_CAST = re.compile(r'\(\s*char\s*\*\s*\)\s*"')
_CPP_UNDEF = re.compile(r"(?m)^[ \t]*#[ \t]*undef[ \t]+\w+")
_HAND_LIBC_EXTERN = re.compile(
    r'(?m)^[ \t]*extern[ \t]+"C"[ \t]+[^\n;]*\b(?:sprintf|snprintf|vsprintf|vsnprintf|'
    r'strcpy|strncpy|strcat|strncat|strcmp|strncmp|strlen|memcpy|memset|memmove|memcmp|'
    r'printf|wcslen|wcscpy|swprintf)\s*\(')
_RAW_HEX_ESCAPE_STR = re.compile(r'"(?:\\.|[^"\\\n])*\\x[89A-Fa-f][0-9A-Fa-f](?:\\.|[^"\\\n])*"')


def char_literal_cast_count(text: str) -> int:
    """`(char*)"..."` casts stripping const from string literals."""
    return len(_CHAR_LITERAL_CAST.findall(_COMMENT.sub(_blank, text)))


def cpp_undef_count(text: str) -> int:
    """`#undef` macro-shim directives inside `.cpp` files."""
    return len(_CPP_UNDEF.findall(mask(text)))


def hand_libc_extern_count(text: str) -> int:
    """Hand-declared `extern "C"` libc prototypes instead of standard headers."""
    return len(_HAND_LIBC_EXTERN.findall(_COMMENT.sub(_blank, text)))


def raw_hex_escape_str_count(text: str) -> int:
    """String literals containing raw non-ASCII `\\x80`–`\\xFF` hex escapes."""
    return len(_RAW_HEX_ESCAPE_STR.findall(_COMMENT.sub(_blank, text)))


def mask(text: str) -> str:
    """Blank comments and string/char literals, preserving offsets and newlines."""
    def blank(m: re.Match[str]) -> str:
        return "".join("\n" if c == "\n" else " " for c in m.group(0))
    return _STRING.sub(blank, _COMMENT.sub(blank, text))


def _blank(m: re.Match[str]) -> str:
    return "".join("\n" if c == "\n" else " " for c in m.group(0))


def count(text: str, path: str | None = None) -> dict[str, int]:
    """Ban counts for one file's *text*.  *path* (repo-relative) scopes the
    path-dependent counters (``pseudo_member``); ``None`` counts them all."""
    code = mask(text)
    out = {name: len(p.findall(code)) for name, p in BANS.items()}
    out["byte_blob"] = _byte_blob(code)
    out["single_use_inline"] = _single_use_static_inline(code)
    out["lib_template_respecialize"] = _lib_template_respecialize(code)
    out["hand_vptr_store"] = _hand_vptr_store(code)
    out["scalar_this_cast"] = _scalar_this_cast(code)
    no_comments = _COMMENT.sub(_blank, text)
    out["premangled_c_decl"] = _premangled_c_decl(no_comments)
    out["pseudo_member"] = _pseudo_member(code) if pseudo_member_applies(path) else 0
    out["pre_include_define"] = _pre_include_define(code) if pre_include_define_applies(path) else 0
    out["ptr_to_int_cast"] = _ptr_to_int_cast(code)
    out["char_literal_cast"] = len(_CHAR_LITERAL_CAST.findall(no_comments))
    out["cpp_undef"] = len(_CPP_UNDEF.findall(code)) if pre_include_define_applies(path) else 0
    out["hand_libc_extern"] = len(_HAND_LIBC_EXTERN.findall(no_comments))
    out["raw_hex_escape_str"] = len(_RAW_HEX_ESCAPE_STR.findall(no_comments))
    return out


# Snapshot stamp: a baseline measured with a different counter set must be
# re-measured, otherwise every pre-existing hit of a new counter reads as a rise.
KEYS = tuple(sorted([*BANS, "byte_blob", "single_use_inline", "premangled_c_decl",
                     "lib_template_respecialize", "hand_vptr_store", "scalar_this_cast",
                     "pseudo_member", "pre_include_define", "ptr_to_int_cast",
                     "char_literal_cast", "cpp_undef", "hand_libc_extern",
                     "raw_hex_escape_str"]))
