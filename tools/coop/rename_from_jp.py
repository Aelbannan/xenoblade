#!/usr/bin/env python3
"""Map unambiguous US/EU ``lbl_*`` data symbols to real JP names.

Reads ``config/{us,eu,jp}/symbols.txt`` and ``config/{us,jp}/splits.txt``,
correlates each ``(unit, section)`` slice across US and JP, and keeps only
unambiguous matches (same unit/split, same section, same size, consistent
neighbour ordering) whose JP name is a real identifier that does not collide
with any existing US symbol or another mapped US symbol.

Every candidate is classified into:

  (a) ``c_ident``     — unmangled C data identifier (safe for direct rename)
  (b) ``mangled_cpp`` — mangled C++ names (vtables, RTTI, hierarchy tables,
                        class statics/members, local statics/guards); needs a
                        C++ declaration change, reported as agent-task
                        candidates grouped by unit
  (c) ``string_pool`` — string/pool entries (``data:string``, ``data:string_table``,
                        ``@STRING@``, ``*_typestr``)

Only class (a) is mechanical.  Default mode is DRY-RUN (writes nothing unless
``--json`` or ``--rename-out`` is passed).  ``--apply`` rewrites
``config/us/symbols.txt``, ``config/eu/symbols.txt``, and source references in
``src/``, ``include/``, and ``libs/`` for applicable class (a) renames only,
holding the repo-wide symbols lock and using atomic writes.
"""
from __future__ import annotations

import argparse
import bisect
import json
import re
import sys
from collections import Counter, defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[2]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop import faithful  # noqa: E402
from tools.coop.land import bans  # noqa: E402
from tools.coop.lib.atomic_write import atomic_write_text  # noqa: E402
from tools.coop.lib.mwcc_demangle import demangle as mwcc_demangle  # noqa: E402
from tools.coop.lib.symbols_lock import symbols_edit_lock  # noqa: E402

SYM_LINE_RE = re.compile(
    r"^(?P<name>\S+)\s*=\s*(?P<section>\S+):0x(?P<addr>[0-9A-Fa-f]+);(?P<rest>.*)$"
)
SIZE_RE = re.compile(r"\bsize:0x([0-9A-Fa-f]+)")
SCOPE_RE = re.compile(r"\bscope:(\S+)")
SPLIT_RANGE_RE = re.compile(
    r"^\s+(?P<section>\S+)\s+start:0x(?P<start>[0-9A-Fa-f]+)\s+end:0x(?P<end>[0-9A-Fa-f]+)"
)

# US/EU anonymous label names targeted for recovery.
US_LBL_RE = re.compile(r"^lbl_(?:(?:eu|us|jp)_)?[0-9A-Fa-f]{8}$")

# Generated / placeholder JP names that are NOT real identifiers.
NON_REAL_JP_RE = re.compile(
    r"^(?:"
    r"lbl_|func_|fn_|sinit_|code_|"
    r"float_|double_|string_|jumptable_|switch_|gap_|pad_|"
    r"Unk|unk_|UNK_|"
    r"@\d+$|@stringBase\d*$|@et[bi]_"
    r")"
)
ADDR_SUFFIX_RE = re.compile(r"_[89][0-9A-Fa-f]{7}$")

# Plain C identifier and MWCC C++ mangling patterns.
C_IDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
MWCC_MANGLED_SCOPE_RE = re.compile(r"__(?:Q\d|\d+[A-Za-z_])")

# C / C++ keywords that cannot be used as bare C identifiers.
CPP_KEYWORDS = frozenset(
    {
        "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor",
        "bool", "break", "case", "catch", "char", "class", "compl", "const",
        "const_cast", "constexpr", "continue", "default", "delete", "do",
        "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern",
        "false", "float", "for", "friend", "goto", "if", "inline", "int", "long",
        "mutable", "namespace", "new", "not", "not_eq", "nullptr", "operator",
        "or", "or_eq", "private", "protected", "public", "register",
        "reinterpret_cast", "return", "short", "signed", "sizeof", "static",
        "static_assert", "static_cast", "struct", "switch", "template", "this",
        "throw", "true", "try", "typedef", "typeid", "typename", "union",
        "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "while",
        "xor", "xor_eq",
    }
)

SOURCE_ROOTS = ("src", "include", "libs")
SOURCE_EXT = (".c", ".cc", ".cpp", ".cp", ".h", ".hpp", ".inl")
GUARD_FILES = ("tools/postprocess_reloc_names.py", "configure.py")


@dataclass(frozen=True)
class SymbolEntry:
    name: str
    section: str
    addr: int
    size: int | None
    flags: str
    line_no: int

    @property
    def scope(self) -> str | None:
        m = SCOPE_RE.search(self.flags)
        return m.group(1) if m else None

    @property
    def is_string(self) -> bool:
        return (
            "data:string" in self.flags
            or self.name.startswith("@STRING@")
            or self.name.endswith("_typestr")
        )


@dataclass
class SourceFileRef:
    file: str
    count: int
    lines: list[int] = field(default_factory=list)


@dataclass
class RenameCandidate:
    old_name: str
    new_name: str
    classification: str  # "a" | "b" | "c"
    kind: str
    unit: str
    section: str
    size: int
    us_addr: int
    eu_addr: int | None
    jp_addr: int
    in_eu: bool
    eu_collision: bool
    method: str
    jp_scope: str | None
    faithful_label_hits: int = 0
    faithful_units: dict[str, int] = field(default_factory=dict)
    source_ref_count: int = 0
    source_refs: list[SourceFileRef] = field(default_factory=list)
    blocked_reason: str | None = None

    @property
    def applicable(self) -> bool:
        return self.classification == "a" and self.blocked_reason is None


# --------------------------------------------------------------------------- parsing
def parse_symbols(path: Path) -> list[SymbolEntry]:
    """Parse a dtk ``symbols.txt`` file into structured entries."""
    out: list[SymbolEntry] = []
    if not path.is_file():
        return out
    for lineno, line in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
        m = SYM_LINE_RE.match(line)
        if not m:
            continue
        rest = m.group("rest").strip()
        sz_m = SIZE_RE.search(rest)
        size = int(sz_m.group(1), 16) if sz_m else None
        out.append(
            SymbolEntry(
                name=m.group("name"),
                section=m.group("section"),
                addr=int(m.group("addr"), 16),
                size=size,
                flags=rest,
                line_no=lineno,
            )
        )
    return out


def parse_splits(path: Path) -> dict[str, dict[str, list[tuple[int, int]]]]:
    """Parse a dtk ``splits.txt`` into ``{unit: {section: [(start, end), ...]}}``."""
    units: dict[str, dict[str, list[tuple[int, int]]]] = defaultdict(lambda: defaultdict(list))
    if not path.is_file():
        return {}
    cur: str | None = None
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        if line and not line[0].isspace() and line.endswith(":"):
            cur = line[:-1]
            continue
        if not cur or cur == "Sections":
            continue
        m = SPLIT_RANGE_RE.match(line)
        if m:
            units[cur][m.group("section")].append(
                (int(m.group("start"), 16), int(m.group("end"), 16))
            )
    return {u: dict(secs) for u, secs in units.items()}


def map_symbols_to_splits(
    syms: list[SymbolEntry],
    splits: dict[str, dict[str, list[tuple[int, int]]]],
) -> dict[tuple[str, str], list[SymbolEntry]]:
    """Assign each symbol to its ``(unit, section)`` split, sorted by address."""
    sec_intervals: dict[str, list[tuple[int, int, str]]] = defaultdict(list)
    for unit, secs in splits.items():
        for sec, rngs in secs.items():
            for lo, hi in rngs:
                sec_intervals[sec].append((lo, hi, unit))
    for ivs in sec_intervals.values():
        ivs.sort()
    sec_starts = {sec: [x[0] for x in ivs] for sec, ivs in sec_intervals.items()}

    grouped: dict[tuple[str, str], list[SymbolEntry]] = defaultdict(list)
    for sym in syms:
        ivs = sec_intervals.get(sym.section)
        if not ivs:
            continue
        idx = bisect.bisect_right(sec_starts[sym.section], sym.addr) - 1
        if idx >= 0 and ivs[idx][0] <= sym.addr < ivs[idx][1]:
            grouped[(ivs[idx][2], sym.section)].append(sym)
    for entries in grouped.values():
        entries.sort(key=lambda s: s.addr)
    return dict(grouped)


# --------------------------------------------------------------------------- filtering & classification
def is_us_placeholder(name: str) -> bool:
    """True for ``lbl_XXXXXXXX`` or ``lbl_{eu,us,jp}_XXXXXXXX``."""
    return bool(US_LBL_RE.match(name))


def is_real_jp_name(name: str) -> bool:
    """True when *name* is a real JP identifier, not a generated/address label."""
    if not name:
        return False
    if NON_REAL_JP_RE.match(name):
        return False
    if ADDR_SUFFIX_RE.search(name):
        return False
    return True


def classify_jp_symbol(sym: SymbolEntry, us_sym: SymbolEntry | None = None) -> tuple[str, str]:
    """Classify a real JP symbol into ``(class, kind)``.

    Classes:
      * ``"c"``: strings/pool entries (``data:string``, ``data:string_table``,
        ``@STRING@``, ``*_typestr``)
      * ``"b"``: mangled C++ names (vtables, RTTI, hierarchy tables, class/ns
        statics & members, function-local statics & guards, non-C identifiers)
      * ``"a"``: unmangled C identifier suitable for a mechanical direct rename
    """
    name = sym.name

    # (c) Strings and pool entries
    if name.endswith("_typestr"):
        return "c", "rtti_typestr"
    if (
        "data:string" in sym.flags
        or (us_sym is not None and "data:string" in us_sym.flags)
        or name.startswith("@STRING@")
    ):
        return "c", "string_pool"

    # (b) Vtables, RTTI, hierarchy tables
    if name.startswith("__vt__"):
        return "b", "vtable"
    if name.startswith(("__RTTI__", "__ti__")):
        return "b", "rtti"
    if name.endswith("_hierarchy"):
        return "b", "rtti_hierarchy"

    # (b) Compiler-generated local statics, guards, unnamed namespaces, templates
    if name.startswith(("@GUARD@", "@LOCAL@")) or "$" in name:
        return "b", "local_static"
    if any(ch in name for ch in ("@", "<", ">", "\\", ",")):
        return "b", "mangled_cpp_data"

    # (b) MWCC mangled C++ class/namespace members or functions
    if (
        name.startswith(("__sinit_", "__ptmf_", "__arraydtor"))
        or MWCC_MANGLED_SCOPE_RE.search(name)
        or mwcc_demangle(name) is not None
    ):
        return "b", "mangled_cpp_data"

    # (b) Non-C identifier or C/C++ keyword or triggers any land-gate ban/hard regex
    if not C_IDENT_RE.match(name) or name in CPP_KEYWORDS:
        return "b", "other_cpp"
    if (
        bans.BANS["hand_vtable"].search(name)
        or bans.BANS["premangled"].search(name)
        or faithful.HARD["label"].search(name)
    ):
        return "b", "other_cpp"

    # (a) Unmangled C identifier
    return "a", "c_ident"


# --------------------------------------------------------------------------- slice alignment
def _sizes_compatible(u: SymbolEntry, j: SymbolEntry) -> bool:
    if u.size is None or j.size is None:
        return False
    if u.size == j.size:
        return True
    # Localized/alignment-padded strings in .rodata may differ in size without
    # disturbing the ordering of adjacent symbols in the same slice.
    return u.is_string and j.is_string


def align_slice(
    us_list: list[SymbolEntry],
    jp_list: list[SymbolEntry],
    us_range: tuple[int, int],
    jp_range: tuple[int, int],
) -> list[tuple[SymbolEntry, SymbolEntry, str]]:
    """Return unambiguous ``(us_sym, jp_sym, method)`` pairs within one ``(unit, section)``.

    Guarantees for every returned pair:
      * same unit and same section (enforced by caller);
      * same non-None size (``u.size == j.size``);
      * consistent neighbour ordering:
        - ``same_len``: identical symbol counts, all unique shared-name anchors
          at identical indices, and all positions have matching sizes (or
          string-size diffs on neighbours only); single-symbol slices must also
          match relative offset from split start;
        - ``anchor_between`` / ``anchor_prefix`` / ``anchor_suffix`` /
          ``anchor_adjacent_prefix`` / ``anchor_adjacent_suffix``: pinned by
          strictly monotonic shared-name anchors with matching counts/sizes and
          exact address deltas to the anchor;
        - ``unique_subslice_{u_in_j,j_in_u}``: when no shared-name anchors
          exist and counts differ, the entire shorter sequence (length >= 2)
          matches a *unique* contiguous sub-slice of the longer sequence in
          both exact sizes and exact consecutive address deltas, anchored at
          either the start or end boundary of the slice.
    """
    m, n = len(us_list), len(jp_list)
    if m == 0 or n == 0:
        return []
    u_start, _u_end = us_range
    j_start, _j_end = jp_range

    # Unique shared-name anchors within this (unit, section) slice.
    u_counts = Counter(s.name for s in us_list)
    j_counts = Counter(s.name for s in jp_list)
    u_idx = {s.name: i for i, s in enumerate(us_list) if u_counts[s.name] == 1}
    j_idx = {s.name: k for k, s in enumerate(jp_list) if j_counts[s.name] == 1}
    anchors = sorted((u_idx[nm], j_idx[nm]) for nm in set(u_idx) & set(j_idx))

    # Any ordering inversion among shared names makes the slice ambiguous.
    for a, b in zip(anchors, anchors[1:]):
        if not (a[0] < b[0] and a[1] < b[1]):
            return []

    # Strategy 1: exact 1-to-1 slice.
    if m == n and all(i == k for i, k in anchors):
        if m == 1:
            u0, j0 = us_list[0], jp_list[0]
            if (
                u0.size is not None
                and u0.size == j0.size
                and (u0.addr - u_start) == (j0.addr - j_start)
            ):
                return [(u0, j0, "same_len")]
            return []
        if all(_sizes_compatible(u, j) for u, j in zip(us_list, jp_list)):
            return [
                (u, j, "same_len")
                for u, j in zip(us_list, jp_list)
                if u.size is not None and u.size == j.size
            ]
        # Fall through to anchor-bounded matching if a non-string entry differed in size.

    # Strategy 2: anchor-bounded intervals and anchor-adjacent prefixes/suffixes.
    if anchors:
        out: list[tuple[SymbolEntry, SymbolEntry, str]] = []
        # Strictly between consecutive anchors.
        for (ia, ka), (ib, kb) in zip(anchors, anchors[1:]):
            du, dj = ib - ia - 1, kb - ka - 1
            if du > 0 and du == dj:
                if all(_sizes_compatible(us_list[ia + t], jp_list[ka + t]) for t in range(1, du + 1)):
                    for t in range(1, du + 1):
                        u, j = us_list[ia + t], jp_list[ka + t]
                        if u.size is not None and u.size == j.size:
                            out.append((u, j, "anchor_between"))

        # Prefix before first anchor.
        i0, k0 = anchors[0]
        if i0 > 0 and k0 > 0:
            ln = min(i0, k0)
            if all(
                us_list[i0 - t].size is not None
                and us_list[i0 - t].size == jp_list[k0 - t].size
                and (us_list[i0].addr - us_list[i0 - t].addr)
                == (jp_list[k0].addr - jp_list[k0 - t].addr)
                for t in range(1, ln + 1)
            ):
                meth = "anchor_prefix" if i0 == k0 else "anchor_adjacent_prefix"
                for t in range(ln, 0, -1):
                    out.append((us_list[i0 - t], jp_list[k0 - t], meth))

        # Suffix after last anchor.
        il, kl = anchors[-1]
        ru, rj = m - 1 - il, n - 1 - kl
        if ru > 0 and rj > 0:
            ln = min(ru, rj)
            if all(
                us_list[il + t].size is not None
                and us_list[il + t].size == jp_list[kl + t].size
                and (us_list[il + t].addr - us_list[il].addr)
                == (jp_list[kl + t].addr - jp_list[kl].addr)
                for t in range(1, ln + 1)
            ):
                meth = "anchor_suffix" if ru == rj else "anchor_adjacent_suffix"
                for t in range(1, ln + 1):
                    out.append((us_list[il + t], jp_list[kl + t], meth))

        out.sort(key=lambda item: item[0].addr)
        return out

    # Strategy 3: no shared anchors, differing counts, unique boundary-anchored sub-slice.
    if m != n and min(m, n) >= 2:
        if m < n:
            u_sizes = [u.size for u in us_list]
            if all(sz is not None for sz in u_sizes):
                u_deltas = [us_list[t + 1].addr - us_list[t].addr for t in range(m - 1)]
                shifts = [
                    s
                    for s in range(n - m + 1)
                    if [jp_list[s + t].size for t in range(m)] == u_sizes
                    and [jp_list[s + t + 1].addr - jp_list[s + t].addr for t in range(m - 1)]
                    == u_deltas
                ]
                if len(shifts) == 1 and shifts[0] in (0, n - m):
                    s = shifts[0]
                    return [(us_list[t], jp_list[s + t], "unique_subslice_u_in_j") for t in range(m)]
        else:
            j_sizes = [j.size for j in jp_list]
            if all(sz is not None for sz in j_sizes):
                j_deltas = [jp_list[t + 1].addr - jp_list[t].addr for t in range(n - 1)]
                shifts = [
                    s
                    for s in range(m - n + 1)
                    if [us_list[s + t].size for t in range(n)] == j_sizes
                    and [us_list[s + t + 1].addr - us_list[s + t].addr for t in range(n - 1)]
                    == j_deltas
                ]
                if len(shifts) == 1 and shifts[0] in (0, m - n):
                    s = shifts[0]
                    return [(us_list[s + t], jp_list[t], "unique_subslice_j_in_u") for t in range(n)]

    return []


# --------------------------------------------------------------------------- C/C++ code token scanner & replacer
def scan_code_tokens(text: str):
    """Yield ``(token, start, end, lineno)`` for C/C++ identifiers outside comments & literals."""
    i = 0
    n = len(text)
    line = 1
    while i < n:
        ch = text[i]
        if ch == "\n":
            line += 1
            i += 1
            continue
        if ch == "/" and i + 1 < n and text[i + 1] == "/":
            nl = text.find("\n", i + 2)
            i = n if nl < 0 else nl
            continue
        if ch == "/" and i + 1 < n and text[i + 1] == "*":
            end = text.find("*/", i + 2)
            j = n if end < 0 else end + 2
            line += text.count("\n", i, j)
            i = j
            continue
        if ch in ('"', "'"):
            quote = ch
            i += 1
            while i < n:
                c = text[i]
                if c == "\\":
                    if i + 1 < n and text[i + 1] == "\n":
                        line += 1
                    i += 2
                elif c == quote:
                    i += 1
                    break
                elif c == "\n":
                    line += 1
                    i += 1
                    break
                else:
                    i += 1
            continue
        if ch.isalpha() or ch == "_":
            start = i
            i += 1
            while i < n and (text[i].isalnum() or text[i] == "_"):
                i += 1
            yield text[start:i], start, i, line
            continue
        i += 1


def replace_identifiers_in_code(text: str, mapping: dict[str, str]) -> tuple[str, int]:
    """Replace whole identifier tokens outside comments and string/char literals."""
    if not mapping:
        return text, 0
    parts: list[str] = []
    last = 0
    count = 0
    for tok, start, end, _lineno in scan_code_tokens(text):
        new = mapping.get(tok)
        if new is not None:
            parts.append(text[last:start])
            parts.append(new)
            last = end
            count += 1
    if count == 0:
        return text, 0
    parts.append(text[last:])
    return "".join(parts), count


# --------------------------------------------------------------------------- source & faithful reference scanning
def _collect_faithful_file_map(root: Path) -> dict[str, list[str]]:
    """Map repo-relative file path -> list of faithful unit / ``hdr/`` keys.

    Matches ``tools/coop/faithful.py`` (``measure`` + ``measure_unpaired_headers``)
    and ``tools/coop/land/snapshot.py`` (``measure_hard``) without running ELF
    scans or pad-overlay parsing.
    """
    file_to_units: dict[str, list[str]] = defaultdict(list)
    objdiff_path = root / "objdiff.json"
    paired_headers: set[str] = set()
    if objdiff_path.is_file():
        idx = faithful.header_index(root=root)
        data = json.loads(objdiff_path.read_text(encoding="utf-8"))
        for u in data.get("units", []):
            sp = (u.get("metadata") or {}).get("source_path")
            if not sp or sp.endswith(".ctx.c"):
                continue
            src = root / sp
            if not src.is_file():
                continue
            file_to_units[sp].append(u["name"])
            hdr = faithful.pick_header(src, idx)
            if hdr is not None:
                rel_hdr = hdr.relative_to(root).as_posix()
                paired_headers.add(rel_hdr)
                file_to_units[rel_hdr].append(u["name"])

    # Unpaired headers under faithful.HEADER_ROOTS.
    for hdr_root in faithful.HEADER_ROOTS:
        base = root / hdr_root
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in faithful.HEADER_EXT or not path.is_file():
                continue
            if path.name.endswith(".ctx.c"):
                continue
            rel = path.relative_to(root).as_posix()
            if rel in paired_headers:
                continue
            file_to_units[rel].append(faithful.HEADER_PSEUDO_PREFIX + rel)

    return dict(file_to_units)


def _iter_source_files(root: Path) -> list[Path]:
    out: list[Path] = []
    for src_root in SOURCE_ROOTS:
        base = root / src_root
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if p.suffix in SOURCE_EXT and p.is_file() and ".ctx." not in p.name:
                out.append(p)
    return out


def _scan_guard_files(root: Path, names: set[str]) -> dict[str, list[str]]:
    """Return ``{sym_name: [guard_file, ...]}`` for names mentioned in guard/config files."""
    if not names:
        return {}
    hits: dict[str, list[str]] = defaultdict(list)
    check_paths = [root / rel for rel in GUARD_FILES] + [
        root / "config" / reg / "splits.txt" for reg in ("us", "eu")
    ]
    for path in check_paths:
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        rel = path.relative_to(root).as_posix()
        for nm in names:
            if re.search(rf"\b{re.escape(nm)}\b", text):
                hits[nm].append(rel)
    return dict(hits)


# --------------------------------------------------------------------------- planning
def build_plan(root: Path = ROOT, *, top_n: int = 20) -> dict[str, Any]:
    """Compute the full US/EU -> JP rename plan without modifying any files."""
    root = Path(root).resolve()
    us_syms = parse_symbols(root / "config" / "us" / "symbols.txt")
    eu_syms = parse_symbols(root / "config" / "eu" / "symbols.txt")
    jp_syms = parse_symbols(root / "config" / "jp" / "symbols.txt")

    us_splits = parse_splits(root / "config" / "us" / "splits.txt")
    jp_splits = parse_splits(root / "config" / "jp" / "splits.txt")

    us_grouped = map_symbols_to_splits(us_syms, us_splits)
    jp_grouped = map_symbols_to_splits(jp_syms, jp_splits)

    us_names = {s.name for s in us_syms}
    eu_names = {s.name for s in eu_syms}
    eu_by_name: dict[str, list[SymbolEntry]] = defaultdict(list)
    for s in eu_syms:
        eu_by_name[s.name].append(s)

    raw_matches: list[tuple[str, str, SymbolEntry, SymbolEntry, str]] = []
    for key in sorted(us_grouped):
        unit, sec = key
        jp_list = jp_grouped.get(key)
        if not jp_list:
            continue
        us_rngs = us_splits.get(unit, {}).get(sec, [])
        jp_rngs = jp_splits.get(unit, {}).get(sec, [])
        # Require a single contiguous split range in both regions.
        if len(us_rngs) != 1 or len(jp_rngs) != 1:
            continue
        for u_sym, j_sym, method in align_slice(
            us_grouped[key], jp_list, us_rngs[0], jp_rngs[0]
        ):
            if is_us_placeholder(u_sym.name) and is_real_jp_name(j_sym.name):
                raw_matches.append((unit, sec, u_sym, j_sym, method))

    # Deduplicate by US symbol identity (should already be unique) and detect collisions.
    jp_target_counts = Counter(j_sym.name for _, _, _, j_sym, _ in raw_matches)
    rejected: list[dict[str, Any]] = []
    candidates: list[RenameCandidate] = []

    for unit, sec, u_sym, j_sym, method in raw_matches:
        if j_sym.name in us_names:
            rejected.append(
                {
                    "old_name": u_sym.name,
                    "new_name": j_sym.name,
                    "unit": unit,
                    "section": sec,
                    "reason": "already_in_us",
                }
            )
            continue
        if jp_target_counts[j_sym.name] > 1:
            rejected.append(
                {
                    "old_name": u_sym.name,
                    "new_name": j_sym.name,
                    "unit": unit,
                    "section": sec,
                    "reason": "duplicate_jp_target",
                }
            )
            continue

        eu_entries = [
            e for e in eu_by_name.get(u_sym.name, [])
            if e.section == u_sym.section and e.addr == u_sym.addr
        ]
        in_eu = len(eu_entries) == 1
        eu_addr = eu_entries[0].addr if in_eu else None
        eu_collision = in_eu and (j_sym.name in eu_names)

        cls, kind = classify_jp_symbol(j_sym, u_sym)
        candidates.append(
            RenameCandidate(
                old_name=u_sym.name,
                new_name=j_sym.name,
                classification=cls,
                kind=kind,
                unit=unit,
                section=sec,
                size=u_sym.size or 0,
                us_addr=u_sym.addr,
                eu_addr=eu_addr,
                jp_addr=j_sym.addr,
                in_eu=in_eu,
                eu_collision=eu_collision,
                method=method,
                jp_scope=j_sym.scope,
            )
        )

    # Scan source files once for (1) exact faithful.py label hits and (2) code references & collisions.
    cand_by_old = {c.old_name: c for c in candidates}
    class_a_new_by_old = {c.old_name: c.new_name for c in candidates if c.classification == "a"}
    class_a_new_set = set(class_a_new_by_old.values())

    faithful_files = _collect_faithful_file_map(root)
    faithful_label_baseline = 0
    seen_faithful_files: set[str] = set()

    # Track per-file code identifiers for class (a) collision checks.
    class_a_collisions: dict[str, list[str]] = defaultdict(list)

    for path in _iter_source_files(root):
        rel = path.relative_to(root).as_posix()
        text = path.read_text(encoding="utf-8", errors="replace")

        # Exact faithful.py label accounting (comments stripped, matching HARD["label"]).
        f_units = faithful_files.get(rel)
        if f_units:
            seen_faithful_files.add(rel)
            stripped = faithful.strip_comments(text)
            for m in faithful.HARD["label"].finditer(stripped):
                lbl = m.group(0)
                faithful_label_baseline += len(f_units)
                cand = cand_by_old.get(lbl)
                if cand is not None:
                    cand.faithful_label_hits += len(f_units)
                    for fu in f_units:
                        cand.faithful_units[fu] = cand.faithful_units.get(fu, 0) + 1

        # Exact code-token occurrences (outside comments and string/char literals).
        file_old_lines: dict[str, list[int]] = defaultdict(list)
        file_new_hits: set[str] = set()
        for tok, _s, _e, lineno in scan_code_tokens(text):
            if tok in cand_by_old:
                file_old_lines[tok].append(lineno)
            if tok in class_a_new_set:
                file_new_hits.add(tok)

        for old_name, lines in file_old_lines.items():
            cand = cand_by_old[old_name]
            cand.source_ref_count += len(lines)
            cand.source_refs.append(SourceFileRef(file=rel, count=len(lines), lines=lines))
            if cand.classification == "a" and cand.new_name in file_new_hits:
                class_a_collisions[old_name].append(rel)

    # Check any faithful file outside _iter_source_files (defensive; normally empty).
    for rel, f_units in faithful_files.items():
        if rel in seen_faithful_files:
            continue
        p = root / rel
        if not p.is_file():
            continue
        stripped = faithful.strip_comments(p.read_text(encoding="utf-8", errors="replace"))
        for m in faithful.HARD["label"].finditer(stripped):
            lbl = m.group(0)
            faithful_label_baseline += len(f_units)
            cand = cand_by_old.get(lbl)
            if cand is not None:
                cand.faithful_label_hits += len(f_units)
                for fu in f_units:
                    cand.faithful_units[fu] = cand.faithful_units.get(fu, 0) + 1

    # Guard-file checks for class (a) candidates.
    guard_hits = _scan_guard_files(root, set(class_a_new_by_old))
    for cand in candidates:
        if cand.classification != "a":
            continue
        reasons: list[str] = []
        if cand.old_name in class_a_collisions:
            reasons.append(
                f"identifier {cand.new_name!r} already used in code in "
                + ", ".join(sorted(class_a_collisions[cand.old_name]))
            )
        if cand.old_name in guard_hits:
            reasons.append(
                f"referenced in guard file(s): {', '.join(sorted(guard_hits[cand.old_name]))}"
            )
        if reasons:
            cand.blocked_reason = "; ".join(reasons)

    # Summaries.
    by_class = Counter(c.classification for c in candidates)
    by_kind = Counter(c.kind for c in candidates)
    by_section = Counter(c.section for c in candidates)
    by_method = Counter(c.method for c in candidates)
    faithful_by_class: dict[str, int] = {"a": 0, "b": 0, "c": 0}
    src_refs_by_class: dict[str, int] = {"a": 0, "b": 0, "c": 0}
    unit_totals: dict[str, dict[str, int]] = defaultdict(lambda: {"a": 0, "b": 0, "c": 0})
    unit_class_a_syms: dict[str, list[str]] = defaultdict(list)

    for c in candidates:
        faithful_by_class[c.classification] += c.faithful_label_hits
        src_refs_by_class[c.classification] += c.source_ref_count
        for fu, cnt in c.faithful_units.items():
            unit_totals[fu][c.classification] += cnt
            if c.applicable:
                unit_class_a_syms[fu].append(f"{c.old_name}={c.new_name}")

    top_units = sorted(
        (
            {
                "unit": u,
                "total_label_refs": sum(counts.values()),
                "by_class": dict(counts),
            }
            for u, counts in unit_totals.items()
            if sum(counts.values()) > 0
        ),
        key=lambda r: (-r["total_label_refs"], r["unit"]),
    )

    top_units_a = sorted(
        (
            {
                "unit": u,
                "label_refs": counts["a"],
                "symbols": sorted(set(unit_class_a_syms[u])),
            }
            for u, counts in unit_totals.items()
            if counts["a"] > 0
        ),
        key=lambda r: (-r["label_refs"], r["unit"]),
    )

    # Class (b) agent-task candidates grouped by owning split unit.
    agent_tasks: dict[str, dict[str, Any]] = {}
    b_by_unit: dict[str, list[RenameCandidate]] = defaultdict(list)
    for c in candidates:
        if c.classification == "b":
            b_by_unit[c.unit].append(c)
    for unit in sorted(
        b_by_unit,
        key=lambda u: (-sum(x.faithful_label_hits for x in b_by_unit[u]), -len(b_by_unit[u]), u),
    ):
        items = sorted(b_by_unit[unit], key=lambda x: (x.section, x.us_addr))
        agent_tasks[unit] = {
            "symbol_count": len(items),
            "faithful_label_hits": sum(x.faithful_label_hits for x in items),
            "source_ref_count": sum(x.source_ref_count for x in items),
            "symbols": [
                {
                    "old_name": x.old_name,
                    "new_name": x.new_name,
                    "section": x.section,
                    "size": x.size,
                    "us_addr": f"0x{x.us_addr:08X}",
                    "kind": x.kind,
                    "faithful_label_hits": x.faithful_label_hits,
                    "source_ref_count": x.source_ref_count,
                    "source_refs": [
                        {"file": r.file, "count": r.count, "lines": r.lines}
                        for r in x.source_refs
                    ],
                }
                for x in items
            ],
        }

    class_a_applicable = [c for c in candidates if c.applicable]
    class_a_blocked = [c for c in candidates if c.classification == "a" and not c.applicable]
    class_a_renames = [f"{c.old_name}={c.new_name}" for c in class_a_applicable]
    land_gate_args = ["--rename", *class_a_renames] if class_a_renames else []

    rej_counts = Counter(r["reason"] for r in rejected)

    return {
        "summary": {
            "total_candidates": len(candidates),
            "by_class": {k: by_class.get(k, 0) for k in ("a", "b", "c")},
            "by_kind": dict(sorted(by_kind.items())),
            "by_section": dict(sorted(by_section.items())),
            "by_method": dict(sorted(by_method.items())),
            "rejected": {
                "already_in_us": rej_counts.get("already_in_us", 0),
                "duplicate_jp_target": rej_counts.get("duplicate_jp_target", 0),
            },
            "faithful_label_baseline": faithful_label_baseline,
            "faithful_label_hits_by_class": faithful_by_class,
            "faithful_label_hits_class_a_applicable": sum(
                c.faithful_label_hits for c in class_a_applicable
            ),
            "source_refs_by_class": src_refs_by_class,
            "class_a_applicable": len(class_a_applicable),
            "class_a_blocked": len(class_a_blocked),
            "agent_task_units": len(agent_tasks),
            "top_units_by_label_refs_removed": top_units[:top_n],
            "top_units_class_a": top_units_a[:top_n],
        },
        "renames": [
            {
                "old_name": c.old_name,
                "new_name": c.new_name,
                "classification": c.classification,
                "kind": c.kind,
                "unit": c.unit,
                "section": c.section,
                "size": c.size,
                "us_addr": f"0x{c.us_addr:08X}",
                "eu_addr": f"0x{c.eu_addr:08X}" if c.eu_addr is not None else None,
                "jp_addr": f"0x{c.jp_addr:08X}",
                "in_eu": c.in_eu,
                "eu_collision": c.eu_collision,
                "method": c.method,
                "jp_scope": c.jp_scope,
                "faithful_label_hits": c.faithful_label_hits,
                "source_ref_count": c.source_ref_count,
                "source_refs": [
                    {"file": r.file, "count": r.count, "lines": r.lines}
                    for r in c.source_refs
                ],
                "blocked_reason": c.blocked_reason,
            }
            for c in candidates
        ],
        "class_a_renames": class_a_renames,
        "land_gate_rename_args": land_gate_args,
        "agent_task_candidates_by_unit": agent_tasks,
        "rejected_candidates": rejected,
    }


# --------------------------------------------------------------------------- apply mode
def _rewrite_symbols_file(
    path: Path,
    renames_by_spec: dict[tuple[str, str, int], str],
) -> int:
    """Rewrite exact ``(old_name, section, addr)`` lines in a ``symbols.txt`` atomically."""
    if not path.is_file() or not renames_by_spec:
        return 0
    text = path.read_text(encoding="utf-8", errors="replace")
    lines = text.splitlines(keepends=True)
    changed = 0
    for idx, line in enumerate(lines):
        m = SYM_LINE_RE.match(line.rstrip("\r\n"))
        if not m:
            continue
        key = (m.group("name"), m.group("section"), int(m.group("addr"), 16))
        new_name = renames_by_spec.get(key)
        if new_name is None:
            continue
        lines[idx] = new_name + line[len(m.group("name")) :]
        changed += 1
    if changed:
        atomic_write_text(path, "".join(lines), encoding="utf-8")
    return changed


def apply_plan(
    plan: dict[str, Any],
    root: Path = ROOT,
    *,
    rename_out: Path | None = None,
) -> dict[str, Any]:
    """Apply all unblocked class (a) renames to US/EU ``symbols.txt`` and source files.

    Never touches ``config/jp/symbols.txt``.  Uses ``symbols_edit_lock`` and
    ``atomic_write_text`` for crash-safe edits.
    """
    root = Path(root).resolve()
    class_a = [
        r
        for r in plan["renames"]
        if r["classification"] == "a" and not r.get("blocked_reason")
    ]
    us_spec: dict[tuple[str, str, int], str] = {}
    eu_spec: dict[tuple[str, str, int], str] = {}
    code_map: dict[str, str] = {}
    files_to_edit: set[str] = set()
    eu_skipped: list[str] = []

    for r in class_a:
        old, new, sec = r["old_name"], r["new_name"], r["section"]
        us_addr = int(r["us_addr"], 16)
        us_spec[(old, sec, us_addr)] = new
        code_map[old] = new
        for sref in r.get("source_refs", []):
            files_to_edit.add(sref["file"])
        if r["in_eu"] and r["eu_addr"] is not None:
            if r["eu_collision"]:
                eu_skipped.append(f"{old}={new}")
            else:
                eu_spec[(old, sec, int(r["eu_addr"], 16))] = new

    us_changed = 0
    eu_changed = 0
    source_files_changed = 0
    source_replacements = 0

    with symbols_edit_lock(root):
        us_changed = _rewrite_symbols_file(root / "config" / "us" / "symbols.txt", us_spec)
        eu_changed = _rewrite_symbols_file(root / "config" / "eu" / "symbols.txt", eu_spec)

    for rel in sorted(files_to_edit):
        p = root / rel
        if not p.is_file():
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        new_text, count = replace_identifiers_in_code(text, code_map)
        if count > 0 and new_text != text:
            atomic_write_text(p, new_text, encoding="utf-8")
            source_files_changed += 1
            source_replacements += count

    rename_lines = [f"{r['old_name']}={r['new_name']}" for r in class_a]
    if rename_out is not None:
        body = ("\n".join(rename_lines) + "\n") if rename_lines else ""
        atomic_write_text(Path(rename_out), body, encoding="utf-8")

    return {
        "applied_symbols": len(class_a),
        "us_symbols_rewritten": us_changed,
        "eu_symbols_rewritten": eu_changed,
        "eu_skipped_collisions": eu_skipped,
        "source_files_rewritten": source_files_changed,
        "source_replacements": source_replacements,
        "renames": rename_lines,
        "land_gate_rename_args": ["--rename", *rename_lines] if rename_lines else [],
    }


# --------------------------------------------------------------------------- formatting & CLI
def format_summary(plan: dict[str, Any], *, top_n: int = 20) -> str:
    s = plan["summary"]
    lines: list[str] = [
        "=== rename_from_jp plan summary ===",
        f"Total unambiguous JP rename candidates: {s['total_candidates']}",
        (
            "  By class: "
            f"(a) c_ident={s['by_class']['a']} (applicable={s['class_a_applicable']}, blocked={s['class_a_blocked']}), "
            f"(b) mangled_cpp={s['by_class']['b']}, "
            f"(c) string_pool={s['by_class']['c']}"
        ),
        "  By kind:    " + ", ".join(f"{k}={v}" for k, v in s["by_kind"].items()),
        "  By section: " + ", ".join(f"{k}={v}" for k, v in s["by_section"].items()),
        "  By method:  " + ", ".join(f"{k}={v}" for k, v in s["by_method"].items()),
        (
            "  Rejected:   "
            f"already_in_us={s['rejected']['already_in_us']}, "
            f"duplicate_jp_target={s['rejected']['duplicate_jp_target']}"
        ),
        "",
        f"Faithful `label` baseline (units + unpaired headers): {s['faithful_label_baseline']}",
        (
            "  Label-counter hits matched: "
            f"total={sum(s['faithful_label_hits_by_class'].values())} "
            f"(class a={s['faithful_label_hits_by_class']['a']} [applicable={s['faithful_label_hits_class_a_applicable']}], "
            f"class b={s['faithful_label_hits_by_class']['b']}, "
            f"class c={s['faithful_label_hits_by_class']['c']})"
        ),
        (
            "  Total code refs (src/include/libs): "
            f"total={sum(s['source_refs_by_class'].values())} "
            f"(class a={s['source_refs_by_class']['a']}, "
            f"class b={s['source_refs_by_class']['b']}, "
            f"class c={s['source_refs_by_class']['c']})"
        ),
    ]

    class_a_items = [r for r in plan["renames"] if r["classification"] == "a"]
    if class_a_items:
        lines.append("")
        lines.append(f"Class (a) mechanical C-identifier renames ({len(class_a_items)}):")
        for r in class_a_items:
            status = f" [BLOCKED: {r['blocked_reason']}]" if r.get("blocked_reason") else ""
            files = ", ".join(f"{sr['file']}({sr['count']})" for sr in r["source_refs"]) or "(unreferenced)"
            lines.append(
                f"  {r['old_name']} -> {r['new_name']}  [{r['section']} sz=0x{r['size']:X} {r['unit']}]  "
                f"faithful_hits={r['faithful_label_hits']} refs={r['source_ref_count']} {files}{status}"
            )

    if s["top_units_by_label_refs_removed"]:
        lines.append("")
        lines.append(f"Top units by faithful label refs matched (top {min(top_n, len(s['top_units_by_label_refs_removed']))}):")
        for row in s["top_units_by_label_refs_removed"][:top_n]:
            bc = row["by_class"]
            lines.append(
                f"  {row['total_label_refs']:4d}  {row['unit']}  (a={bc['a']}, b={bc['b']}, c={bc['c']})"
            )

    agent_tasks = plan["agent_task_candidates_by_unit"]
    if agent_tasks:
        lines.append("")
        lines.append(
            f"Class (b) agent-task candidates: {s['by_class']['b']} symbol(s) across {len(agent_tasks)} unit(s) "
            f"(top {min(top_n, len(agent_tasks))} by faithful label hits):"
        )
        for unit, info in list(agent_tasks.items())[:top_n]:
            sample = ", ".join(f"{x['old_name']}->{x['new_name']}" for x in info["symbols"][:3])
            more = f", +{info['symbol_count'] - 3} more" if info["symbol_count"] > 3 else ""
            lines.append(
                f"  {info['faithful_label_hits']:4d} hits / {info['symbol_count']:2d} sym(s)  {unit}: {sample}{more}"
            )

    return "\n".join(lines)


def build_parser() -> argparse.ArgumentParser:
    ap = argparse.ArgumentParser(
        description="Map unambiguous US/EU lbl_* symbols to real JP names (dry-run by default)."
    )
    ap.add_argument("--root", type=Path, default=ROOT, help="Repository root")
    ap.add_argument("--json", type=Path, dest="json_out", help="Write full plan JSON to this path")
    ap.add_argument(
        "--rename-out",
        type=Path,
        help="Write land-gate old=new rename list (one per line) for class (a) renames",
    )
    ap.add_argument(
        "--apply",
        action="store_true",
        help="Rewrite config/{us,eu}/symbols.txt and source refs for class (a) renames",
    )
    ap.add_argument("--top", type=int, default=20, help="Top units to display in summary")
    ap.add_argument("--quiet", action="store_true", help="Suppress human-readable summary")
    return ap


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    plan = build_plan(args.root, top_n=args.top)
    if args.json_out is not None:
        atomic_write_text(
            args.json_out,
            json.dumps(plan, indent=2, ensure_ascii=False) + "\n",
            encoding="utf-8",
        )
    if args.apply:
        result = apply_plan(plan, args.root, rename_out=args.rename_out)
        if not args.quiet:
            print(format_summary(plan, top_n=args.top))
            print("")
            print(
                f"APPLIED: {result['applied_symbols']} class (a) symbol(s) "
                f"(us={result['us_symbols_rewritten']}, eu={result['eu_symbols_rewritten']}, "
                f"source_files={result['source_files_rewritten']}, "
                f"source_replacements={result['source_replacements']})"
            )
            if result["eu_skipped_collisions"]:
                print("  EU skipped (collision): " + ", ".join(result["eu_skipped_collisions"]))
            if args.rename_out is not None:
                print(f"  Rename list written to: {args.rename_out}")
        return 0

    # Dry-run mode: optionally write preview rename list without modifying repo files.
    if args.rename_out is not None:
        renames = plan["class_a_renames"]
        body = ("\n".join(renames) + "\n") if renames else ""
        atomic_write_text(args.rename_out, body, encoding="utf-8")
    if not args.quiet:
        print(format_summary(plan, top_n=args.top))
        print("")
        print("DRY-RUN: no repository files were modified. Pass --apply to apply class (a) renames.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
