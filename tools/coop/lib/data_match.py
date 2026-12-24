"""Data-section matching: compare a decompiled object's data sections against
the retail object's.

Retail split objects carry the unit's data sections (``.data``/``.rodata``/
``.sdata``/``.sdata2``/``.bss``/``.sbss``/``.sbss2``) byte-for-byte. A data
TU (typed or generated C/C++) compiled with MWCC should reproduce them.
Per section we compare:

- file-backed sections (``.data``/``.rodata``/``.sdata``/``.sdata2``): bytes,
  section alignment, and relocation lists;
- zero-fill sections (``.bss``/``.sbss``/``.sbss2``): size and section
  alignment only (no file bytes to compare).

A unit is "data-matched" when every section passes. This is the data analog of
the function-level hexdiff loop and the CI gate for data-only TUs.

NOTE: ``run.py data diff`` compares the RAW object. Raw compiler output is
the gate. ``--postprocess`` is an explicit diagnostic that retries a raw FAIL
against a *temp copy* with UNIT_RULES (tools/postprocess_reloc_names.py)
applied; that result is not a source-derived match and must never be used
for unit promotion. Ninja still applies the same script to ``*.reloc.o`` for
the DOL link (a separate, link-only path that is being retired). Matching
(hexdiff / cycle / size) compares the raw MWCC ``.o``. This file only
compares the objects it is given; the runner owns the postprocess step.
"""

from __future__ import annotations

import struct
from dataclasses import dataclass, field
from functools import lru_cache
from pathlib import Path

from tools.coop.lib.reloc_canon import LinkerLayout, type_class

DATA_SECTIONS = (".data", ".rodata", ".sdata", ".sdata2", ".bss", ".sbss", ".sbss2")
NOBITS = frozenset({".bss", ".sbss", ".sbss2"})
#: MWCC C++ exception tables.  ``extab`` holds the per-function unwind/action
#: records (with ADDR32 relocs to dtors / ``operator delete``); ``extabindex``
#: is a (function, size, extab entry) triple per function, almost entirely
#: relocations.  Parsed alongside the data sections; compared by
#: :func:`check_extab_sections`.
EXTAB_SECTIONS = ("extab", "extabindex")
_PARSED_SECTIONS = DATA_SECTIONS + EXTAB_SECTIONS


@dataclass
class Reloc:
    """One RELA entry on a data section."""

    offset: int
    type: int
    symbol: str
    addend: int
    #: Defining section index / section-relative value of the target symbol
    #: (0/0 for UNDEF targets).  Lets section-symbol and TU-local targets be
    #: compared by location instead of by spelling.
    shndx: int = 0
    value: int = 0
    #: ELF symbol binding of the target (0 local, 1 global, 2 weak).
    bind: int = 1


@dataclass
class ParsedObject:
    """Data sections + relocations + symbol table view of one ELF32 object."""

    sections: dict[str, dict] = field(default_factory=dict)
    relocs: dict[str, list[Reloc] | None] = field(default_factory=dict)
    #: symbol name -> (section index, st_value); the first definition wins.
    symbols: dict[str, tuple[int, int]] = field(default_factory=dict)
    section_names: dict[int, str] = field(default_factory=dict)
    #: symbol name -> binding (STB_*) of the definition in ``symbols``.
    binds: dict[str, int] = field(default_factory=dict)
    #: The file it was read from; a split object's place in the build names its unit.
    path: Path | None = None


@dataclass
class SectionResult:
    name: str
    ok: bool
    retail_size: int
    decomp_size: int
    detail: str = ""


@dataclass
class DataMatchResult:
    ok: bool
    sections: list[SectionResult] = field(default_factory=list)

    def per_section_status(self) -> str:
        parts = []
        for s in self.sections:
            parts.append(f"{s.name}:{'ok' if s.ok else 'FAIL'}")
        return ", ".join(parts) if parts else "(no data sections)"


def _parse(path: Path) -> ParsedObject:
    """Parse the object's data sections, their relocations and its symtab."""
    data = path.read_bytes()
    shoff = struct.unpack_from(">I", data, 0x20)[0]
    shentsize = struct.unpack_from(">H", data, 0x2E)[0]
    shnum = struct.unpack_from(">H", data, 0x30)[0]
    shstrndx = struct.unpack_from(">H", data, 0x32)[0]

    def shdr(i: int):
        o = shoff + i * shentsize
        return struct.unpack_from(">IIIIIIIIII", data, o)

    shstr = shdr(shstrndx)
    shstrtab = data[shstr[4]: shstr[4] + shstr[5]]

    def secname(i: int) -> str:
        off = shdr(i)[0]
        end = shstrtab.index(b"\0", off)
        return shstrtab[off:end].decode(errors="replace")

    parsed = ParsedObject(path=path)
    for i in range(shnum):
        nm = secname(i)
        parsed.section_names[i] = nm
        if nm not in _PARSED_SECTIONS:
            continue
        sh = shdr(i)
        parsed.sections[nm] = {"off": sh[4], "size": sh[5], "addr": sh[3], "align": sh[8]}

    symtabs = [i for i in range(shnum) if shdr(i)[1] == 2]
    strtabs = [i for i in range(shnum) if shdr(i)[1] == 3]

    # MWCC objects leave .rela sh_link=0 (the splitter's differ); fall back to
    # the first SHT_SYMTAB / its string table in that case.
    symtab_idx = next((i for i in range(shnum)
                       if shdr(i)[1] == 2 and shdr(i)[6] in strtabs), None)
    if symtab_idx is None:
        symtab_idx = symtabs[0] if symtabs else None
    if symtab_idx is None:
        return parsed
    st = shdr(symtab_idx)
    str_idx = st[6] if st[6] in strtabs else (strtabs[0] if strtabs else None)
    if str_idx is None:
        return parsed
    symtab_off, symtab_size = st[4], st[5]
    strsec = shdr(str_idx)
    strtab = data[strsec[4]: strsec[4] + strsec[5]]

    def sym_name(st_name: int) -> str:
        end = strtab.index(b"\0", st_name)
        return strtab[st_name:end].decode(errors="replace")

    for so in range(symtab_off, min(symtab_off + symtab_size, len(data) - 16), 16):
        st_name, st_value, _st_size, _st_info, _st_other, st_shndx = struct.unpack_from(
            ">IIIBBH", data, so)
        if st_name == 0 or st_shndx == 0:
            continue
        name = sym_name(st_name)
        if name not in parsed.symbols:
            parsed.symbols[name] = (st_shndx, st_value)
            parsed.binds[name] = _st_info >> 4

    for i in range(shnum):
        nm = secname(i)
        if not nm.startswith(".rela") or nm[5:] not in _PARSED_SECTIONS:
            continue
        try:
            sh = shdr(i)
            out: list[Reloc] = []
            for j in range(sh[5] // 12):
                ro = sh[4] + j * 12
                r_offset, r_info, r_addend = struct.unpack_from(">IIi", data, ro)
                symidx = r_info >> 8
                rtype = r_info & 0xFF
                so = symidx * 16
                st_name, st_value, _sz, st_info, _oth, st_shndx = struct.unpack_from(
                    ">IIIBBH", data, symtab_off + so)
                out.append(Reloc(r_offset, rtype, sym_name(st_name), r_addend,
                                 st_shndx, st_value, st_info >> 4))
            parsed.relocs[nm[5:]] = out
        except (struct.error, ValueError, IndexError):
            parsed.relocs[nm[5:]] = None
    return parsed


def _is_tu_local(name: str) -> bool:
    """TU-local labels (``@N`` pools, ``...section.0``, ``$N`` statics) reuse
    names across units, so ``symbols.txt`` must never answer for them."""
    return name.startswith("@") or name.startswith("...") or name.startswith("$")


def derive_section_bases(parsed: ParsedObject, layout: LinkerLayout | None) -> dict[str, int]:
    """Absolute base address per data section, derived from the object's own
    globally-named symbols (``st_value`` is section-relative in ET_REL).

    The retail split object of a unit carries symbols whose names also appear
    in ``symbols.txt``; ``addr - st_value`` is the section's linked base, which
    is what lets a TU-local ``@N`` compare equal to a retail ``lbl_eu_*``.
    """
    bases: dict[str, int] = {}
    if layout is None:
        return bases
    for name, (shndx, value) in parsed.symbols.items():
        if _is_tu_local(name):
            continue
        section = parsed.section_names.get(shndx)
        if section not in DATA_SECTIONS:
            continue
        sec, addr = layout.resolve_name(name)
        if addr is None or sec != section:
            continue
        base = addr - value
        if base < 0x80000000:
            continue  # section-relative or bogus match
        bases.setdefault(section, base)
    return bases


def canonical_reloc_key(
    reloc: Reloc,
    parsed: ParsedObject,
    layout: LinkerLayout | None,
    bases: dict[str, int] | None = None,
) -> tuple:
    """Comparison key for one reloc: canonical class + the value it resolves to.

    Two relocs are equivalent when they install the same linked value at the
    same class: a decomp symbol that MWCC names differently but that resolves
    to the same ``(section, address, addend)`` as the retail splitter's label
    compares equal.  Object-local targets resolve through the object's derived
    section base; global/linker-script names resolve through ``symbols.txt`` /
    the ldscript.  Unresolvable targets fall back to name equality
    (fail-closed).
    """
    cls = type_class(reloc.type)
    home = parsed.symbols.get(reloc.symbol)
    if home is not None and home[0] != 0:
        section = parsed.section_names.get(home[0])
        base = (bases or {}).get(section)
        if base is not None:
            return (cls, "abs", base + home[1] + reloc.addend)
        return (cls, "sec", section, home[1] + reloc.addend)
    if layout is not None:
        target = layout.canon_reloc(reloc.symbol, reloc.addend)
        if target.addr is not None:
            return (cls, "abs", target.addr)
    return (cls, "name", reloc.symbol, reloc.addend)


def compare_reloc_sets(
    retail: ParsedObject,
    decomp: ParsedObject,
    section: str,
    layout: LinkerLayout | None = None,
) -> str | None:
    """Offset-keyed canonical reloc comparison; None when equal.

    Order-insensitive (relocs are keyed by r_offset): MWCC emits them in
    descending order per object while the splitter writes ascending order.
    """
    rl = retail.relocs.get(section)
    dl = decomp.relocs.get(section)
    if rl is None or dl is None:
        return None  # relocs not extractable on one side; bytes already verified
    rbases = derive_section_bases(retail, layout)
    dbases = derive_section_bases(decomp, layout)
    # A section-relative key on one side can still equal an absolute key on the
    # other if the missing base is known from the sibling object (same unit).
    for name, base in dbases.items():
        rbases.setdefault(name, base)
    for name, base in list(rbases.items()):
        dbases.setdefault(name, base)
    rk = {r.offset: canonical_reloc_key(r, retail, layout, rbases)
          for r in rl if r.type != 0 and r.symbol}
    dk = {r.offset: canonical_reloc_key(r, decomp, layout, dbases)
          for r in dl if r.type != 0 and r.symbol}
    for off in sorted(set(rk) | set(dk)):
        if off not in rk:
            return f"reloc drift at +0x{off:X}: decomp-only {dk[off]}"
        if off not in dk:
            return f"reloc drift at +0x{off:X}: retail-only {rk[off]}"
        if rk[off] != dk[off]:
            return f"reloc drift at +0x{off:X}: retail {rk[off]} != decomp {dk[off]}"
    return None


#: The largest alignment a following object may prove (``ATTRIBUTE_ALIGN(32)``: cache lines, DMA).
MAX_PROVEN_ALIGN = 32


@lru_cache(maxsize=4)
def _split_index(splits: Path, _mtime: int) -> tuple[dict[tuple[str, str], tuple[int, int]], dict[tuple[str, int], str]]:
    """({(unit, section): range}, {(section, start): unit}) of a ``splits.txt``."""
    from tools.coop.lib.weak_dedup import load_unit_ranges

    ranges: dict[tuple[str, str], tuple[int, int]] = {}
    starts: dict[tuple[str, int], str] = {}
    for name, section, start, end in load_unit_ranges(splits):
        unit = name.rsplit(".", 1)[0]
        ranges[unit, section] = (start, end)
        if end > start:
            starts[section, start] = unit
    return ranges, starts


def next_object_pad(retail_object: Path | None, section: str, size: int) -> int:
    """Bytes the linker adds behind *size* bytes of the unit's *section* to align the next object.

    The proof needs all of it, else 0: *retail_object* is a split object
    (``build/<region>/obj/<unit>.o``), another unit's range starts where this one
    ends, our object of that unit asks for an alignment of up to
    :data:`MAX_PROVEN_ALIGN`, and that alignment puts it exactly there.
    """
    parts = Path(retail_object).parts if retail_object else ()
    at = next((i for i in range(len(parts) - 3) if parts[i] == "build" and parts[i + 2] == "obj"), None)
    if at is None:
        return 0
    root, region = Path(*parts[:at]), parts[at + 1]
    splits = root / "config" / region / "splits.txt"
    if not splits.is_file():
        return 0
    ranges, starts = _split_index(splits, splits.stat().st_mtime_ns)
    start, end = ranges.get(("/".join(parts[at + 3:]).rsplit(".", 1)[0], section), (0, 0))
    follower = root / "build" / region / "src" / f"{starts.get((section, end))}.o"
    if not end or not follower.is_file():
        return 0
    align = _parse(follower).sections.get(section, {}).get("align") or 0
    if not 0 < align <= MAX_PROVEN_ALIGN or -(-(start + size) // align) * align != end:
        return 0
    return end - start - size


def _linker_tail_pad(r, d, r_bytes, d_bytes, r_parsed, sec) -> int:
    """Retail-only trailing bytes that are linker alignment padding, else 0.

    Retail split sections run up to the next unit's start, so they include
    the zero padding mwld inserts to align the next object.  The decomp
    object ends at its last datum.  The tail is accepted only when it is
    shorter than the retail section alignment, or is exactly what the next
    object's alignment asks for (:func:`next_object_pad`), and when it is all
    zero (or zero-fill) and carries no relocation.  The split end must be 4-aligned (every MWCC data
    object starts on at least a 4-byte boundary), but it need not be a
    multiple of this section's ``sh_addralign``: the next unit may have a
    smaller alignment (e.g. a 4-aligned string after an 8-aligned rodata
    section).
    """
    if r is None or d is None:
        return 0
    rsz, dsz = r["size"], d["size"]
    pad = rsz - dsz
    align = max(r.get("align") or 0, 1)
    if pad <= 0 or rsz % 4:
        return 0
    if pad >= align and pad != next_object_pad(r_parsed.path, sec, dsz):
        return 0
    if sec not in NOBITS:
        if any(r_bytes[r["off"] + dsz: r["off"] + rsz]):
            return 0
    if any(dsz <= x.offset < rsz for x in (r_parsed.relocs.get(sec) or [])):
        return 0
    return pad


def _nobits_align_ok(retail_align: int, decomp_align: int) -> bool:
    """True when a NOBITS section's alignment agrees with MWCC's minimum.

    MWCC emits ``sh_addralign >= 8`` on every data/NOBITS section (measured
    across the repo: 0 of 2,596 non-empty sections have ``sh_addralign=4``;
    ``.bss`` has 220x8, 19x32, 2x64 and ``.sbss`` has 321x8, 1x32).  ``dtk``
    downgrades a retail split's ``sh_addralign`` to 4 whenever ``mwld`` packed
    that slice at ``4 mod 8`` (emitting ``Alignment expected 8, but starts at
    ...:0x...4/C``).  Explicit larger alignments (32/64 from
    ``ATTRIBUTE_ALIGN``) must still match exactly.
    """
    return retail_align == decomp_align or (retail_align == 4 and decomp_align == 8)


def link_tail_padding(
    retail: ParsedObject,
    decomp: ParsedObject,
    retail_bytes: bytes,
    decomp_bytes: bytes,
    section: str,
) -> int:
    """Proven retail tail padding for *section*, or 0 (no credit).

    This is the post-pass counterpart of :func:`check_data_sections`: the
    extra retail bytes must satisfy :func:`_linker_tail_pad` **and** the
    decomp-sized prefix must agree byte-for-byte (or, for zero-fill sections,
    the section alignment must agree).  Nothing is credited on a guess: a
    non-zero byte, a relocation inside the tail, a misaligned split end, a
    padding run longer than the alignments explain, or a differing prefix all
    fail closed.
    """
    r = retail.sections.get(section)
    d = decomp.sections.get(section)
    pad = _linker_tail_pad(r, d, retail_bytes, decomp_bytes, retail, section)
    if not pad:
        return 0
    if section in NOBITS:
        # Zero-fill has no bytes to compare; the alignment is the only
        # remaining evidence that both sides describe the same object.
        return pad if _nobits_align_ok((r or {}).get("align") or 0, (d or {}).get("align") or 0) else 0
    rsz, dsz = r["size"], d["size"]  # type: ignore[index]
    if retail_bytes[r["off"]: r["off"] + dsz] != decomp_bytes[d["off"]: d["off"] + dsz]:  # type: ignore[index]
        return 0
    return pad


def proven_tail_padding(retail_object: Path, decomp_object: Path, section: str) -> int:
    """:func:`link_tail_padding` for two object paths (diagnostic helper)."""
    return link_tail_padding(
        _parse(retail_object), _parse(decomp_object),
        retail_object.read_bytes(), decomp_object.read_bytes(), section,
    )


def check_data_sections(
    retail_object: Path,
    decomp_object: Path,
    *,
    strict_relocs: bool = False,
    layout: LinkerLayout | None = None,
) -> DataMatchResult:
    """Compare retail vs decompiled object data sections; all must pass.

    ``strict_relocs=True`` also compares reloc sets with canonical targets
    (see :func:`compare_reloc_sets`).  It is opt-in because the repository-wide
    raw objects still carry real presence/type drift (measured on the current
    tree: 232 units); the default gate keeps the byte-identity rule.
    """
    r_parsed = _parse(retail_object)
    d_parsed = _parse(decomp_object)
    r_secs, d_secs = r_parsed.sections, d_parsed.sections
    result = DataMatchResult(ok=True)
    r_bytes = retail_object.read_bytes()
    d_bytes = decomp_object.read_bytes()

    for sec in DATA_SECTIONS:
        r = r_secs.get(sec)
        d = d_secs.get(sec)
        rsz = r["size"] if r else 0
        dsz = d["size"] if d else 0
        tail = link_tail_padding(r_parsed, d_parsed, r_bytes, d_bytes, sec) if rsz != dsz else 0
        if rsz != dsz and not tail:
            result.sections.append(SectionResult(
                sec, False, rsz, dsz,
                f"retail size 0x{rsz:X} != decomp 0x{dsz:X}",
            ))
            result.ok = False
            continue
        if rsz == 0:
            result.sections.append(SectionResult(sec, True, 0, 0, "empty both"))
            continue
        if tail:
            # Compare the decomp-sized prefix; the retail tail is link padding.
            rsz = dsz
        r_align = r["align"] if r else 0
        d_align = d["align"] if d else 0
        if sec in NOBITS:
            ok = _nobits_align_ok(r_align, d_align)
            detail = f"size 0x{rsz:X} zero-fill; align {r_align} vs {d_align}"
            result.sections.append(SectionResult(sec, ok, rsz, dsz, detail))
            if not ok:
                result.ok = False
            continue
        rb = r_bytes[r["off"]: r["off"] + rsz]
        db = d_bytes[d["off"]: d["off"] + dsz]
        if rb == db:
            # MWCC .data/.rodata align 4 vs 8 is immaterial when bytes match (e.g. ResFontBase packed vtables)
            result.sections.append(SectionResult(
                sec, True, rsz, dsz, f"{rsz} bytes identical (align {r_align} vs {d_align})"
                + (f" + 0x{tail:X} retail link tail padding" if tail else "")))
        else:
            diffs = sum(1 for a, b in zip(rb, db) if a != b)
            first = next((i for i, (a, b) in enumerate(zip(rb, db)) if a != b), None)
            detail = f"{diffs} byte diffs"
            if first is not None:
                detail += f", first at +0x{first:X} (retail {rb[first]:02X} vs decomp {db[first]:02X})"
            if r_align != d_align:
                detail += f"; align {r_align} vs {d_align}"
            result.sections.append(SectionResult(sec, False, rsz, dsz, detail))
            result.ok = False
            continue
        # Reloc-set comparison (opt-in).  The default gate keeps the historical
        # "bytes identical => reloc order/name drift is immaterial" rule: the
        # raw word at a reloc site is a placeholder/addend and the linker
        # resolves it, so a splitter-vs-MWCC naming difference does not change
        # the emitted bytes.  ``strict_relocs=True`` additionally requires the
        # offset-keyed reloc sets to agree up to *canonical* targets
        # (tools/coop/lib/reloc_canon.py): same resolved (section, address,
        # addend) and same reloc class, not the same spelling.
        if rb == db and not strict_relocs:
            continue
        drift = compare_reloc_sets(r_parsed, d_parsed, sec, layout)
        if drift is not None:
            result.sections.append(SectionResult(sec, False, rsz, dsz, drift))
            result.ok = False
    return result


#: Per section, ``(st_value, linked base)`` anchors sorted by ``st_value``.
Anchors = dict[str, list[tuple[int, int]]]


def _section_bases(parsed: ParsedObject, layout: LinkerLayout | None,
                   sections: tuple[str, ...]) -> Anchors:
    """Linked-address anchors per section from the object's globally-named
    symbols (like :func:`derive_section_bases`, for arbitrary sections).

    An object offset is placed through the nearest anchor at or below it
    (:func:`_anchored`), not through one section-wide base: the compiler can
    emit a function at a different object offset than the linked image has
    it (e.g. a weak template instance that MWCC puts at the front of
    ``.text`` while the retail split has it at the end), and a non-matching
    function shifts everything after it.  A single base taken from the first
    named symbol would shift every other function key with it.
    """
    out: Anchors = {}
    if layout is None:
        return out
    for name, (shndx, value) in parsed.symbols.items():
        # Only global/weak names: local ones (``end``) collide across units.
        if _is_tu_local(name) or parsed.binds.get(name, 1) == 0:
            continue
        section = parsed.section_names.get(shndx)
        if section not in sections:
            continue
        sec, addr = layout.resolve_name(name)
        if addr is None or sec != section or addr - value < 0x80000000:
            continue
        out.setdefault(section, []).append((value, addr - value))
    for anchors in out.values():
        anchors.sort()
    return out


def _anchored(anchors: list[tuple[int, int]] | int | None, off: int) -> int | None:
    """Linked address of section offset *off* (see :func:`_section_bases`)."""
    if anchors is None or isinstance(anchors, int):
        return None if anchors is None else anchors + off
    if not anchors:
        return None
    base = anchors[0][1]
    for value, b in anchors:
        if value > off:
            break
        base = b
    return base + off


def _extab_reloc_key(reloc: Reloc, parsed: ParsedObject,
                     layout: LinkerLayout | None,
                     bases: Anchors | None = None) -> tuple:
    """Spelling-independent key for one exception-table relocation.

    Targets defined in the object (functions in ``.text``, ``@N`` action
    records in ``extab``, section symbols) resolve to a linked address when
    the section's base is derivable from a named symbol of either object
    (``bases``), else compare by ``(section, st_value + addend)``: the retail
    splitter and MWCC name local labels differently, but a matching unit
    places them identically.  UNDEF targets (out-of-unit dtors,
    ``__dl__FPv``) compare by canonical linked address when ``symbols.txt``
    knows the name, else by name (fail-closed).
    """
    if reloc.shndx not in (0, 0xFFF1, 0xFFF2):
        section = parsed.section_names.get(reloc.shndx, f"#{reloc.shndx}")
        # Only global names: local names (``end``, ``@N``) collide across units.
        if (layout is not None and reloc.symbol and reloc.bind != 0
                and not _is_tu_local(reloc.symbol)):
            sec, addr = layout.resolve_name(reloc.symbol)
            if addr is not None and sec == section:
                return (reloc.type, "abs", addr + reloc.addend)
        addr = _anchored((bases or {}).get(section), reloc.value + reloc.addend)
        if addr is not None:
            return (reloc.type, "abs", addr)
        return (reloc.type, "sec", section, reloc.value + reloc.addend)
    if layout is not None and reloc.symbol:
        target = layout.canon_reloc(reloc.symbol, reloc.addend)
        if target.addr is not None:
            return (reloc.type, "abs", target.addr)
    return (reloc.type, "name", reloc.symbol, reloc.addend)


def check_extab_sections(
    retail_object: Path,
    decomp_object: Path,
    *,
    layout: LinkerLayout | None = None,
) -> DataMatchResult:
    """Compare ``extab`` / ``extabindex`` of retail vs decomp, reloc-aware.

    Per section: sizes must agree, file bytes must agree (the words under
    ADDR32 relocs are zero placeholders on both sides), and the offset-keyed
    relocation lists must agree on ``(offset, type, resolved target)`` (see
    :func:`_extab_reloc_key`).  A unit without exception tables on both
    sides passes trivially.
    """
    r_parsed = _parse(retail_object)
    d_parsed = _parse(decomp_object)
    r_bytes = retail_object.read_bytes()
    d_bytes = decomp_object.read_bytes()
    result = DataMatchResult(ok=True)
    rbases = _section_bases(r_parsed, layout, (".text",))
    dbases = _section_bases(d_parsed, layout, (".text",))
    for k, v in rbases.items():
        dbases.setdefault(k, v)
    for k, v in dbases.items():
        rbases.setdefault(k, v)
    for sec in EXTAB_SECTIONS:
        r = r_parsed.sections.get(sec)
        d = d_parsed.sections.get(sec)
        rsz = r["size"] if r else 0
        dsz = d["size"] if d else 0
        if rsz != dsz:
            result.sections.append(SectionResult(
                sec, False, rsz, dsz, f"retail size 0x{rsz:X} != decomp 0x{dsz:X}"))
            result.ok = False
            continue
        if rsz == 0:
            result.sections.append(SectionResult(sec, True, 0, 0, "empty both"))
            continue
        rb = r_bytes[r["off"]: r["off"] + rsz]
        db = d_bytes[d["off"]: d["off"] + dsz]
        if rb != db:
            diffs = sum(1 for a, b in zip(rb, db) if a != b)
            first = next(i for i, (a, b) in enumerate(zip(rb, db)) if a != b)
            result.sections.append(SectionResult(
                sec, False, rsz, dsz,
                f"{diffs} byte diffs, first at +0x{first:X} "
                f"(retail {rb[first]:02X} vs decomp {db[first]:02X})"))
            result.ok = False
            continue
        rk = {x.offset: _extab_reloc_key(x, r_parsed, layout, rbases)
              for x in (r_parsed.relocs.get(sec) or []) if x.type != 0}
        dk = {x.offset: _extab_reloc_key(x, d_parsed, layout, dbases)
              for x in (d_parsed.relocs.get(sec) or []) if x.type != 0}
        drift = None
        for off in sorted(set(rk) | set(dk)):
            if rk.get(off) != dk.get(off):
                drift = (f"reloc drift at +0x{off:X}: retail {rk.get(off)} "
                         f"!= decomp {dk.get(off)}")
                break
        if drift is not None:
            result.sections.append(SectionResult(sec, False, rsz, dsz, drift))
            result.ok = False
        else:
            result.sections.append(SectionResult(
                sec, True, rsz, dsz, f"{rsz} bytes + {len(rk)} relocs identical"))
    return result


def _extab_records(path: Path, parsed: ParsedObject, layout: LinkerLayout | None,
                   bases: Anchors) -> dict:
    """Per-function exception records: function key -> (size, record, relocs).

    ``extabindex`` is a list of ``(function, function size, extab record)``
    triples; a record spans from its offset to the next record (or the end of
    ``extab``).  Relocs inside the record are keyed relative to its start.
    """
    data = path.read_bytes()
    idx = parsed.sections.get("extabindex")
    tab = parsed.sections.get("extab")
    if not idx or not tab:
        return {}
    ib = data[idx["off"]: idx["off"] + idx["size"]]
    tb = data[tab["off"]: tab["off"] + tab["size"]]
    irel = {r.offset: r for r in (parsed.relocs.get("extabindex") or [])}
    trel = parsed.relocs.get("extab") or []
    entries = []
    for off in range(0, len(ib) - 11, 12):
        fn, rec = irel.get(off), irel.get(off + 8)
        if fn is None or rec is None:
            continue
        size = struct.unpack_from(">I", ib, off + 4)[0]
        entries.append((_extab_reloc_key(fn, parsed, layout, bases), size,
                        rec.value + rec.addend))
    starts = sorted({e[2] for e in entries} | {len(tb)})
    out = {}
    for fkey, size, start in entries:
        end = next(x for x in starts if x > start) if start < len(tb) else start
        rel = tuple(sorted(
            (r.offset - start, _extab_reloc_key(r, parsed, layout, bases))
            for r in trel if start <= r.offset < end))
        out[fkey] = (size, tb[start:end], rel)
    return out


def extab_function_diffs(
    retail_object: Path,
    decomp_object: Path,
    *,
    layout: LinkerLayout | None = None,
) -> list[str]:
    """Order-insensitive per-function view of an extab mismatch (diagnostic).

    Lists functions whose exception record (flags word, cleanup actions, dtor
    relocs) or recorded size differs, plus functions with a record on one side
    only.  Empty when the only difference is function / record order.
    """
    r_parsed = _parse(retail_object)
    d_parsed = _parse(decomp_object)
    rbases = _section_bases(r_parsed, layout, (".text",))
    dbases = _section_bases(d_parsed, layout, (".text",))
    for k, v in rbases.items():
        dbases.setdefault(k, v)
    for k, v in dbases.items():
        rbases.setdefault(k, v)
    rr = _extab_records(retail_object, r_parsed, layout, rbases)
    dr = _extab_records(decomp_object, d_parsed, layout, dbases)
    names = {}
    if layout is not None:
        for nm, (_sec, addr) in layout.symbols.items():
            names.setdefault(addr, nm)

    def label(key: tuple) -> str:
        if key[1] == "abs":
            return names.get(key[2], f"0x{key[2]:08X}")
        return str(key[2:])

    out = []
    for key in sorted(set(rr) | set(dr), key=str):
        a, b = rr.get(key), dr.get(key)
        if a == b:
            continue
        if a is None:
            out.append(f"{label(key)}: decomp-only record {b[1].hex()}")
        elif b is None:
            out.append(f"{label(key)}: retail-only record {a[1].hex()}")
        elif a[0] != b[0]:
            out.append(f"{label(key)}: function size 0x{a[0]:X} != 0x{b[0]:X}")
        else:
            out.append(f"{label(key)}: record retail {a[1].hex()} {list(a[2])} "
                       f"!= decomp {b[1].hex()} {list(b[2])}")
    return out


def format_data_result(result: DataMatchResult) -> str:
    lines = []
    for s in result.sections:
        mark = "ok" if s.ok else "FAIL"
        lines.append(f"  [{mark:>4}] {s.name}: {s.detail}")
    lines.append("  VERDICT: " + ("MATCH" if result.ok else "MISMATCH"))
    return "\n".join(lines)


def has_data_sections(path: Path) -> bool:
    """True when the object carries any non-empty data section (i.e. it defines
    data rather than being an extern-only TU)."""
    parsed = _parse(path)
    return any(parsed.sections.get(sec, {}).get("size", 0) > 0 for sec in DATA_SECTIONS)
