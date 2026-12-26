"""CodeWarrior / MWCC PPC (Wii/GC) C++ symbol demangler.

Parses MWCC mangled identifiers into structured :class:`DemangledSymbol` objects
covering classes, namespaces (``Q``), ``const``/``volatile`` methods (``CF``),
pointers, references, arrays, function pointers, pointer-to-member, templates,
operators, constructors, destructors, conversion operators, and variadic ``e``.

Rejects non-function symbols (``__vt__``, ``__RTTI__``, ``__ti__``,
``__sinit_``, MI thunks) and hex-suffixed placeholders (``__ct__800FBF08``)
that naive regexes misclassify as premangled member calls.
"""

from __future__ import annotations

from dataclasses import dataclass
import re

__all__ = [
    "MType",
    "DemangledSymbol",
    "DemangleError",
    "demangle",
    "is_special_non_function",
    "OPERATOR_NAMES",
]

# MWCC operator mangling table (without surrounding `__`).
OPERATOR_NAMES: dict[str, str] = {
    "as": "=",
    "vc": "[]",
    "cl": "()",
    "nw": " new",
    "nwa": " new[]",
    "dl": " delete",
    "dla": " delete[]",
    "pl": "+",
    "mi": "-",
    "ml": "*",
    "dv": "/",
    "md": "%",
    "er": "^",
    "ad": "&",
    "or": "|",
    "co": "~",
    "nt": "!",
    "lt": "<",
    "gt": ">",
    "eq": "==",
    "ne": "!=",
    "le": "<=",
    "ge": ">=",
    "ls": "<<",
    "rs": ">>",
    "aa": "&&",
    "oo": "||",
    "pp": "++",
    "mm": "--",
    "cm": ",",
    "rf": "->",
    "rm": "->*",
    "apl": "+=",
    "ami": "-=",
    "amu": "*=",
    "adv": "/=",
    "amd": "%=",
    "aer": "^=",
    "aad": "&=",
    "aor": "|=",
    "als": "<<=",
    "ars": ">>=",
}

_NON_FUNC_PREFIXES = (
    "__vt__",
    "__RTTI__",
    "__ti__",
    "__sinit_",
    "__arraydtor",
    "__ptmf_",
    "__init_cpp_exceptions",
    "__destroy_global_chain",
    "__register_global_object",
)

_BUILTINS: dict[str, str] = {
    "v": "void",
    "b": "bool",
    "c": "char",
    "s": "short",
    "i": "int",
    "l": "long",
    "x": "long long",
    "f": "float",
    "d": "double",
    "r": "long double",
    "w": "wchar_t",
    "e": "...",
}

_UNSIGNED_BUILTINS: dict[str, str] = {
    "c": "unsigned char",
    "s": "unsigned short",
    "i": "unsigned int",
    "l": "unsigned long",
    "x": "unsigned long long",
}

_SIGNED_BUILTINS: dict[str, str] = {
    "c": "signed char",
    "s": "short",
    "i": "int",
    "l": "long",
    "x": "long long",
}

_INT_LIT_RE = re.compile(r"^-?\d+[uUlL]*$")


class DemangleError(ValueError):
    """Raised internally when a candidate string is not a valid MWCC mangling."""


@dataclass(frozen=True)
class MType:
    """Structured representation of a demangled MWCC C++ type."""

    canonical: str
    kind: str  # "builtin" | "named" | "pointer" | "reference" | "array" | "func" | "memptr" | "ellipsis"
    is_const: bool = False
    is_volatile: bool = False
    pointee: MType | None = None
    qual_parts: tuple[str, ...] = ()
    array_dims: tuple[int, ...] = ()
    func_params: tuple[MType, ...] = ()
    func_return: MType | None = None
    member_class: str | None = None

    def to_cpp(self) -> str:
        """Render a canonical C++ type string matching ``unextern_c`` conventions."""
        return self.canonical


@dataclass(frozen=True)
class DemangledSymbol:
    """Parsed MWCC C++ function or member-function symbol."""

    mangled: str
    kind: str  # "method" | "ctor" | "dtor" | "operator" | "conv_op" | "free"
    name: str  # bare method/function name (e.g. "getFontInfo", "operator=", "~CProcess")
    scope: tuple[str, ...]  # e.g. ("cf", "CfGameManager") or ("CDeviceFont",) or ()
    is_const: bool
    is_volatile: bool
    params: tuple[MType, ...]
    return_type: MType | None = None
    is_variadic: bool = False
    op_symbol: str | None = None
    func_template_args: tuple[str, ...] = ()

    @property
    def qual_scope(self) -> str:
        return "::".join(self.scope)

    @property
    def owner_name(self) -> str | None:
        return self.scope[-1] if self.scope else None

    @property
    def namespace_parts(self) -> tuple[str, ...]:
        return self.scope[:-1] if len(self.scope) > 1 else ()

    @property
    def qualified_name(self) -> str:
        if self.scope:
            return f"{self.qual_scope}::{self.name}"
        return self.name

    @property
    def param_canonical_sig(self) -> tuple[str, ...]:
        return tuple(p.canonical for p in self.params)

    def display_signature(self) -> str:
        args = ", ".join(p.canonical for p in self.params)
        cv = ""
        if self.is_const:
            cv += " const"
        if self.is_volatile:
            cv += " volatile"
        targs = f"<{', '.join(self.func_template_args)}>" if self.func_template_args else ""
        ret = f"{self.return_type.canonical} " if self.return_type is not None else ""
        return f"{ret}{self.qualified_name}{targs}({args}){cv}"


def is_special_non_function(name: str) -> bool:
    """True for known MWCC non-function metadata/thunk symbols."""
    if not name:
        return True
    if name.startswith("@"):
        return True
    return name.startswith(_NON_FUNC_PREFIXES)


class _Parser:
    """Recursive-descent parser over an MWCC mangled suffix."""

    def __init__(self, text: str, pos: int = 0) -> None:
        self.text = text
        self.pos = pos
        self.n = len(text)

    def eof(self) -> bool:
        return self.pos >= self.n

    def peek(self, offset: int = 0) -> str:
        idx = self.pos + offset
        return self.text[idx] if 0 <= idx < self.n else ""

    def consume(self, ch: str) -> None:
        if self.peek() != ch:
            raise DemangleError(f"expected {ch!r} at {self.pos}, got {self.peek()!r}")
        self.pos += 1

    def read_uint(self) -> int:
        start = self.pos
        while self.pos < self.n and self.text[self.pos].isdigit():
            self.pos += 1
        if self.pos == start:
            raise DemangleError(f"expected integer at {start}")
        return int(self.text[start : self.pos])

    def read_len_ident(self) -> str:
        """Read ``<length><chars>`` and validate it looks like a C++ identifier/template-id."""
        if not self.peek().isdigit():
            raise DemangleError(f"expected length prefix at {self.pos}")
        saved = self.pos
        # Standard greedy decimal length; validate that remaining length is sufficient.
        # Note: in MWCC, an identifier never begins with a digit, so reading all
        # leading digits is unambiguous!
        length = self.read_uint()
        if length <= 0 or self.pos + length > self.n:
            self.pos = saved
            raise DemangleError(f"invalid length {length} at {saved}")
        raw = self.text[self.pos : self.pos + length]
        if not (raw[0].isalpha() or raw[0] in "_@"):
            self.pos = saved
            raise DemangleError(f"invalid identifier start {raw[0]!r} at {self.pos}")
        self.pos += length
        return _format_template_name(raw)

    def read_qualified_name(self) -> tuple[str, ...]:
        """Parse either ``Q<n><part1>...<partN>`` or a single ``<len><name>``."""
        if self.peek() == "Q":
            self.pos += 1
            if self.peek() == "_":
                self.pos += 1
                count = self.read_uint()
                self.consume("_")
            elif self.peek().isdigit():
                count = int(self.peek())
                self.pos += 1
            else:
                raise DemangleError(f"expected Q count at {self.pos}")
            if count <= 0:
                raise DemangleError(f"invalid Q count {count}")
            parts = tuple(self.read_len_ident() for _ in range(count))
            return parts
        if self.peek().isdigit():
            return (self.read_len_ident(),)
        raise DemangleError(f"expected scope at {self.pos}")

    def parse_type(self, *, top_level_param: bool = False) -> MType:
        """Parse one MWCC mangled type."""
        is_const = False
        is_volatile = False
        while True:
            ch = self.peek()
            if ch == "C":
                is_const = True
                self.pos += 1
            elif ch == "V":
                is_volatile = True
                self.pos += 1
            else:
                break

        ch = self.peek()
        if not ch:
            raise DemangleError(f"unexpected EOF in type at {self.pos}")

        # Unsigned / signed builtin
        if ch == "U":
            self.pos += 1
            nxt = self.peek()
            if nxt not in _UNSIGNED_BUILTINS:
                raise DemangleError(f"unknown unsigned type U{nxt!r} at {self.pos}")
            self.pos += 1
            base = _UNSIGNED_BUILTINS[nxt]
            return self._wrap_cv_builtin(base, is_const, is_volatile, top_level_param)

        if ch == "S":
            self.pos += 1
            nxt = self.peek()
            if nxt not in _SIGNED_BUILTINS:
                raise DemangleError(f"unknown signed type S{nxt!r} at {self.pos}")
            self.pos += 1
            base = _SIGNED_BUILTINS[nxt]
            return self._wrap_cv_builtin(base, is_const, is_volatile, top_level_param)

        # Pointer or Reference
        if ch in ("P", "R"):
            self.pos += 1
            sigil = "*" if ch == "P" else "&"
            inner = self.parse_type(top_level_param=False)
            return self._make_ptr_or_ref(inner, sigil, is_const, is_volatile, top_level_param)

        # Array: A<dim>_<elem>
        if ch == "A":
            dims: list[int] = []
            while self.peek() == "A":
                self.pos += 1
                dims.append(self.read_uint())
                self.consume("_")
            elem = self.parse_type(top_level_param=False)
            dim_str = "".join(f"[{d}]" for d in dims)
            canon = f"{elem.canonical}{dim_str}"
            if is_const and not elem.is_const:
                canon = f"const {canon}"
            return MType(
                canonical=canon,
                kind="array",
                is_const=is_const or elem.is_const,
                is_volatile=is_volatile or elem.is_volatile,
                pointee=elem,
                array_dims=tuple(dims),
            )

        # Function type: F<params>[_<ret>]
        if ch == "F":
            self.pos += 1
            params, ret, _is_var = self.parse_func_sig(require_return=True)
            p_str = ", ".join(p.canonical for p in params)
            ret_str = ret.canonical if ret is not None else "void"
            return MType(
                canonical=f"{ret_str} ({p_str})",
                kind="func",
                is_const=is_const,
                is_volatile=is_volatile,
                func_params=params,
                func_return=ret,
            )

        # Pointer to member: M<class><member_type>
        if ch == "M":
            self.pos += 1
            cls_parts = self.read_qualified_name()
            cls_name = "::".join(cls_parts)
            # Member function pointer may have C/V before F
            m_const = False
            m_vol = False
            while self.peek() in ("C", "V"):
                if self.peek() == "C":
                    m_const = True
                else:
                    m_vol = True
                self.pos += 1
            if self.peek() == "F":
                self.pos += 1
                params, ret, _is_var = self.parse_func_sig(require_return=True)
                p_str = ", ".join(p.canonical for p in params)
                ret_str = ret.canonical if ret is not None else "void"
                cv = (" const" if m_const else "") + (" volatile" if m_vol else "")
                return MType(
                    canonical=f"{ret_str} ({cls_name}::*)({p_str}){cv}",
                    kind="memptr",
                    is_const=is_const,
                    is_volatile=is_volatile,
                    func_params=params,
                    func_return=ret,
                    member_class=cls_name,
                )
            member_ty = self.parse_type(top_level_param=False)
            return MType(
                canonical=f"{member_ty.canonical} {cls_name}::*",
                kind="memptr",
                is_const=is_const,
                is_volatile=is_volatile,
                pointee=member_ty,
                member_class=cls_name,
            )

        # Builtins
        if ch in _BUILTINS:
            self.pos += 1
            base = _BUILTINS[ch]
            if ch == "e":
                return MType(canonical="...", kind="ellipsis")
            return self._wrap_cv_builtin(base, is_const, is_volatile, top_level_param)

        # Named / qualified class, struct, or enum
        if ch == "Q" or ch.isdigit():
            parts = self.read_qualified_name()
            qual = "::".join(parts)
            prefix = ""
            if not top_level_param:
                if is_const:
                    prefix += "const "
                if is_volatile:
                    prefix += "volatile "
            return MType(
                canonical=f"{prefix}{qual}",
                kind="named",
                is_const=is_const and not top_level_param,
                is_volatile=is_volatile and not top_level_param,
                qual_parts=parts,
            )

        raise DemangleError(f"unexpected type code {ch!r} at {self.pos} in {self.text!r}")

    def _wrap_cv_builtin(
        self, base: str, is_const: bool, is_volatile: bool, top_level_param: bool
    ) -> MType:
        # C++ drops top-level cv-qualifiers on by-value parameter types.
        prefix = ""
        if not top_level_param:
            if is_const:
                prefix += "const "
            if is_volatile:
                prefix += "volatile "
        return MType(
            canonical=f"{prefix}{base}",
            kind="builtin",
            is_const=is_const and not top_level_param,
            is_volatile=is_volatile and not top_level_param,
        )

    def _make_ptr_or_ref(
        self,
        inner: MType,
        sigil: str,
        is_const: bool,
        is_volatile: bool,
        top_level_param: bool,
    ) -> MType:
        kind = "pointer" if sigil == "*" else "reference"
        if inner.kind == "func":
            p_str = ", ".join(p.canonical for p in inner.func_params)
            ret_str = inner.func_return.canonical if inner.func_return is not None else "void"
            canon = f"{ret_str} ({sigil})({p_str})"
            return MType(
                canonical=canon,
                kind=kind,
                is_const=is_const and not top_level_param,
                is_volatile=is_volatile and not top_level_param,
                pointee=inner,
                func_params=inner.func_params,
                func_return=inner.func_return,
            )
        if inner.kind == "array" and inner.pointee is not None:
            dim_str = "".join(f"[{d}]" for d in inner.array_dims)
            base_c = inner.pointee.canonical
            if inner.is_const and not inner.pointee.is_const:
                base_c = f"const {base_c}"
            canon = f"{base_c} ({sigil}){dim_str}"
            return MType(
                canonical=canon,
                kind=kind,
                is_const=is_const and not top_level_param,
                is_volatile=is_volatile and not top_level_param,
                pointee=inner,
            )
        suffix = sigil
        if not top_level_param and sigil == "*":
            if is_const:
                suffix += " const"
            if is_volatile:
                suffix += " volatile"
        canon = f"{inner.canonical}{suffix}"
        return MType(
            canonical=canon,
            kind=kind,
            is_const=is_const and not top_level_param,
            is_volatile=is_volatile and not top_level_param,
            pointee=inner,
        )

    def parse_func_sig(
        self, *, require_return: bool = False
    ) -> tuple[tuple[MType, ...], MType | None, bool]:
        """Parse ``<param_types>[_<return_type>]`` right after ``F``."""
        params: list[MType] = []
        is_variadic = False
        while not self.eof():
            ch = self.peek()
            if ch == "_":
                self.pos += 1
                ret = self.parse_type(top_level_param=False)
                return self._finalize_params(params, is_variadic), ret, is_variadic
            # Handle cfront/MWCC parameter back-reference T<n> / N<c><n>
            if ch == "T":
                self.pos += 1
                idx = self._read_backref_idx()
                if idx < 1 or idx > len(params):
                    raise DemangleError(f"invalid T backref {idx}")
                params.append(params[idx - 1])
                continue
            if ch == "N":
                self.pos += 1
                if not self.peek().isdigit():
                    raise DemangleError(f"invalid N repeat count at {self.pos}")
                cnt = int(self.peek())
                self.pos += 1
                idx = self._read_backref_idx()
                if idx < 1 or idx > len(params):
                    raise DemangleError(f"invalid N backref {idx}")
                for _ in range(cnt):
                    params.append(params[idx - 1])
                continue
            ty = self.parse_type(top_level_param=True)
            if ty.kind == "ellipsis":
                is_variadic = True
            params.append(ty)
        if require_return:
            raise DemangleError("missing '_' return type in function pointer/member signature")
        return self._finalize_params(params, is_variadic), None, is_variadic

    def _read_backref_idx(self) -> int:
        if self.peek() == "_":
            self.pos += 1
            val = self.read_uint()
            self.consume("_")
            return val
        if self.peek().isdigit():
            val = int(self.peek())
            self.pos += 1
            return val
        raise DemangleError(f"expected backref digit at {self.pos}")

    @staticmethod
    def _finalize_params(params: list[MType], is_variadic: bool) -> tuple[MType, ...]:
        if not params:
            raise DemangleError("empty parameter list after F")
        if len(params) == 1 and params[0].canonical == "void":
            return ()
        return tuple(params)


def _split_top_level_commas(text: str) -> list[str]:
    parts: list[str] = []
    cur: list[str] = []
    depth = 0
    for ch in text:
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth = max(0, depth - 1)
        if ch == "," and depth == 0:
            parts.append("".join(cur))
            cur = []
        else:
            cur.append(ch)
    parts.append("".join(cur))
    return parts


def _decode_template_arg(arg: str) -> str:
    """Decode one MWCC template argument (either mangled type or integer constant)."""
    s = arg.strip()
    if not s:
        return s
    if _INT_LIT_RE.match(s):
        return s
    try:
        p = _Parser(s)
        ty = p.parse_type(top_level_param=False)
        if p.eof():
            return ty.canonical
    except DemangleError:
        pass
    return s


def _format_template_name(raw: str) -> str:
    """Demangle template arguments inside an MWCC length-prefixed name like ``FixStr<64>``."""
    lt = raw.find("<")
    if lt == -1 or not raw.endswith(">"):
        return raw
    base = raw[:lt]
    inner = raw[lt + 1 : -1]
    decoded = [_decode_template_arg(a) for a in _split_top_level_commas(inner)]
    return f"{base}<{', '.join(decoded)}>"


def _parse_tail(
    tail: str,
    *,
    require_scope: bool = False,
) -> tuple[tuple[str, ...], bool, bool, tuple[MType, ...], MType | None, bool]:
    """Parse ``<scope><cv>F<params>[_<ret>]`` strictly to EOF."""
    p = _Parser(tail)
    scope: tuple[str, ...] = ()
    if p.peek() == "Q" or p.peek().isdigit():
        scope = p.read_qualified_name()
    elif require_scope:
        raise DemangleError("missing scope")

    is_const = False
    is_volatile = False
    while p.peek() in ("C", "V"):
        if p.peek() == "C":
            is_const = True
        else:
            is_volatile = True
        p.pos += 1

    if p.peek() != "F":
        raise DemangleError(f"expected 'F' after scope/cv at {p.pos}")
    p.pos += 1

    params, ret, is_var = p.parse_func_sig(require_return=False)
    if not p.eof():
        raise DemangleError(f"trailing characters at {p.pos}: {tail[p.pos:]!r}")
    return scope, is_const, is_volatile, params, ret, is_var


def _parse_func_name_templates(raw_name: str) -> tuple[str, tuple[str, ...]]:
    lt = raw_name.find("<")
    if lt == -1 or not raw_name.endswith(">"):
        return raw_name, ()
    base = raw_name[:lt]
    inner = raw_name[lt + 1 : -1]
    args = tuple(_decode_template_arg(a) for a in _split_top_level_commas(inner))
    return base, args


def demangle(symbol: str) -> DemangledSymbol | None:
    """Demangle one MWCC C++ function symbol, or return ``None`` if invalid/non-function."""
    if not symbol or is_special_non_function(symbol):
        return None

    # 1. Constructors & destructors
    if symbol.startswith("__ct__"):
        try:
            scope, is_c, is_v, params, ret, is_var = _parse_tail(symbol[6:], require_scope=True)
        except DemangleError:
            return None
        owner = scope[-1]
        base_owner = owner.split("<", 1)[0]
        return DemangledSymbol(
            mangled=symbol,
            kind="ctor",
            name=base_owner,
            scope=scope,
            is_const=is_c,
            is_volatile=is_v,
            params=params,
            return_type=ret,
            is_variadic=is_var,
        )

    if symbol.startswith("__dt__"):
        try:
            scope, is_c, is_v, params, ret, is_var = _parse_tail(symbol[6:], require_scope=True)
        except DemangleError:
            return None
        owner = scope[-1]
        base_owner = owner.split("<", 1)[0]
        return DemangledSymbol(
            mangled=symbol,
            kind="dtor",
            name=f"~{base_owner}",
            scope=scope,
            is_const=is_c,
            is_volatile=is_v,
            params=params,
            return_type=ret,
            is_variadic=is_var,
        )

    # 2. Conversion operator: __op<type>__<scope>[CV]Fv
    if symbol.startswith("__op"):
        p = _Parser(symbol, 4)
        try:
            conv_ty = p.parse_type(top_level_param=False)
            if symbol[p.pos : p.pos + 2] != "__":
                return None
            tail = symbol[p.pos + 2 :]
            scope, is_c, is_v, params, ret, is_var = _parse_tail(tail, require_scope=True)
        except DemangleError:
            return None
        return DemangledSymbol(
            mangled=symbol,
            kind="conv_op",
            name=f"operator {conv_ty.canonical}",
            scope=scope,
            is_const=is_c,
            is_volatile=is_v,
            params=params,
            return_type=ret or conv_ty,
            is_variadic=is_var,
            op_symbol=conv_ty.canonical,
        )

    # 3. Overloaded operator: __<op>__<tail>
    if symbol.startswith("__"):
        sep = symbol.find("__", 2)
        if sep > 2:
            op_code = symbol[2:sep]
            if op_code in OPERATOR_NAMES:
                op_sym = OPERATOR_NAMES[op_code]
                tail = symbol[sep + 2 :]
                try:
                    scope, is_c, is_v, params, ret, is_var = _parse_tail(tail, require_scope=False)
                except DemangleError:
                    return None
                return DemangledSymbol(
                    mangled=symbol,
                    kind="operator",
                    name=f"operator{op_sym}",
                    scope=scope,
                    is_const=is_c,
                    is_volatile=is_v,
                    params=params,
                    return_type=ret,
                    is_variadic=is_var,
                    op_symbol=op_sym.strip(),
                )

    # 4. Regular member or free function: <name>__<tail>
    # Try every `__` split (from index 1 onwards; preferring rightmost valid split
    # so names containing internal `__` parse cleanly).
    splits: list[int] = []
    search_from = 1
    while True:
        idx = symbol.find("__", search_from)
        if idx == -1:
            break
        splits.append(idx)
        search_from = idx + 1

    for idx in reversed(splits):
        raw_fn = symbol[:idx]
        tail = symbol[idx + 2 :]
        if not raw_fn or not tail:
            continue
        # Reject leading-underscore-only or invalid fn names
        if not (raw_fn[0].isalpha() or raw_fn[0] == "_"):
            continue
        try:
            scope, is_c, is_v, params, ret, is_var = _parse_tail(tail, require_scope=False)
        except DemangleError:
            continue
        fn_name, targs = _parse_func_name_templates(raw_fn)
        kind = "method" if scope else "free"
        return DemangledSymbol(
            mangled=symbol,
            kind=kind,
            name=fn_name,
            scope=scope,
            is_const=is_c,
            is_volatile=is_v,
            params=params,
            return_type=ret,
            is_variadic=is_var,
            func_template_args=targs,
        )

    return None


def function_label(symbol):
    """The readable `function` label of a symbol: "cf::A::f(int) const"; C names, thunks and
    `__sinit_` symbols are their own label."""
    d = demangle(symbol)
    if d is None:
        return symbol
    args = ', '.join(p.canonical for p in d.params)
    template = f"<{', '.join(d.func_template_args)}>" if d.func_template_args else ''
    return f"{d.qualified_name}{template}({args})" + (' const' if d.is_const else '')
