#!/usr/bin/env python3
"""Linked image gate (``run.py linked-image-gate``).

The other gates compare objects.  They cannot see what the linker makes of them:
a function dropped because nothing points at it any more, a weak copy that lands
in another place, a string pool in another order, a pointer to the wrong thing.
This one compares the linked image with the retail DOL, for every finished
unit (objdiff ``metadata.complete``) and every section the unit owns in ``splits.txt``:

* **size**: the bytes the linker kept, against the split range (padding at the end is free)
* **bytes**: every word, relocated words included.  Our image is a little shorter than
  retail's while units are open, so a relocated word is compared by what it points at: the
  retail address is looked up in the split of its owner and must be at the same symbol, or
  the same offset of the same section, in our link map.
* **stripped**: functions and objects of ours that the linker dropped and retail kept

A finished unit must have no difference; there is no baseline.  Words that point at something
our image does not have under a known name (``--verbose``) are counted, not failed.

The gate links the built objects itself, into a temporary folder: it needs the linker's map, which
``build.ninja`` only asks for when ``configure.py`` ran with ``--map``.  Build first under the lock.
"""
from __future__ import annotations

import json
import os
import re
import struct
import subprocess
import sys
import tempfile
from bisect import bisect_right
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop.lib.objread import read_elf  # noqa: E402
from tools.coop.lib.reloc_canon import ADDR16_TYPES, addr16_immediate, parse_symbols  # noqa: E402
from tools.coop.lib.weak_dedup import load_unit_ranges  # noqa: E402

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()

NOBITS = {".bss", ".sbss", ".sbss2"}
#: The linker writes extabindex itself; extab-gate checks what goes into it.
SKIPPED = {"extabindex"}
#: Compiler-made names (their numbers mean nothing) and the splitter's names for holes.
COMPILER_MADE = re.compile(r"@\d+")
HOLE = re.compile(r"(gap|pad)_")
R_PPC_ADDR32, R_PPC_REL24, R_PPC_REL14, R_PPC_EMB_SDA21 = 1, 10, 11, 109


# ------------------------------------------------------------------ images
def elf_image(path: Path) -> list[tuple[int, bytes]]:
    """(address, bytes) of every loaded section of a linked ELF."""
    data = path.read_bytes()
    shoff = struct.unpack_from(">I", data, 0x20)[0]
    count = struct.unpack_from(">H", data, 0x30)[0]
    out = []
    for i in range(count):
        _, kind, _, addr, off, size, *_ = struct.unpack_from(">10I", data, shoff + i * 40)
        if addr and kind == 1:
            out.append((addr, data[off:off + size]))
    return out


def dol_image(path: Path) -> list[tuple[int, bytes]]:
    data = path.read_bytes()
    words = struct.unpack_from(">54I", data)
    return [(addr, data[off:off + size])
            for off, addr, size in zip(words[:18], words[18:36], words[36:54]) if size]


def read_image(image: list[tuple[int, bytes]], address: int, size: int) -> bytes:
    for base, data in image:
        if base <= address < base + len(data):
            return data[address - base:address - base + size]
    return b""


# ---------------------------------------------------------------- link map
@dataclass
class Piece:
    """What one object contributes to one section of the linked image."""

    object: str
    section: str
    address: int
    size: int
    symbols: list[tuple[str, int, int]] = field(default_factory=list)  # name, address, size
    stripped: list[tuple[str, int]] = field(default_factory=list)      # name, size


_LAYOUT = re.compile(r"^(\S+) section layout")
_ROW = re.compile(r"^  (?:[0-9a-f]{8}|UNUSED  ) ([0-9a-f]{6}) (\S{8}) \S{8} +(\d*) (.*?)(?: \t| )(\S+\.o) ?$")


def parse_link_map(text: str) -> list[Piece]:
    """The contributions listed in an mwld link map, in link order."""
    pieces: list[Piece] = []
    section = ""
    pending: list[tuple[str, int, str]] = []  # dropped before the object's first kept symbol
    for line in text.splitlines():
        if m := _LAYOUT.match(line):
            section, pending = m.group(1), []
            continue
        if line.startswith("Memory map"):
            break
        m = _ROW.match(line)
        if not m:
            continue
        size, address, align, name, obj = int(m.group(1), 16), m.group(2), m.group(3), m.group(4), m.group(5)
        name = name.strip()
        if " (entry of " in name:
            name = name.split(" (entry")[0]
            align = ""
        whole = align == "1" and name.startswith(section)  # the object's share, then its symbols
        if address.startswith("."):
            if pieces and pieces[-1].object == obj and pieces[-1].section == section:
                pieces[-1].stripped.append((name, size))
            else:
                pending.append((name, size, obj))
            continue
        if whole or not pieces or pieces[-1].object != obj or pieces[-1].section != section:
            pieces.append(Piece(obj, section, int(address, 16), size))
            pieces[-1].stripped += [(n, s) for n, s, o in pending if o == obj]
            pending = []
            if whole:
                continue
        pieces[-1].symbols.append((name, int(address, 16), size))
    return pieces


def link_edge(ninja: str) -> tuple[list[str], str, list[str]]:
    """(objects in link order, linker script, linker with its flags) of the main link in ``build.ninja``."""
    edge = re.search(r"^build build/us/main\.elf(?: \|[^:]*)?: link (.*?[^$])\n", ninja, re.M | re.S)
    if not edge:
        raise SystemExit("linked-image-gate: build.ninja has no rule for build/us/main.elf; run configure.py")
    inputs, _, implicit = edge.group(1).replace("$\n", " ").partition(" | ")
    version, flags = (re.search(rf"^{name} = (.*)$", ninja, re.M).group(1) for name in ("mw_version", "ldflags"))
    rule = re.search(r"^rule link\n  command = (.*?[^$])\n", ninja, re.M | re.S).group(1).replace("$\n", " ")
    program = rule.split("$ldflags")[0].replace("$mw_version", version)
    return (inputs.split(), next(x for x in implicit.split() if x.endswith(".lcf")),
            [*program.split(), *flags.replace("-mapunused", "").split()])


def link(root: Path) -> tuple[list[str], list[tuple[int, bytes]], dict[str, int], str]:
    """(objects, image, global symbols, link map) of a link of the built objects."""
    objects, script, linker = link_edge((root / "build.ninja").read_text())
    with tempfile.TemporaryDirectory(prefix="linked_image_", dir=root / "build/us") as d:
        out = Path(d).relative_to(root)
        (root / out / "objects.rsp").write_text("\n".join(objects) + "\n")
        run = subprocess.run([*linker, "-lcf", script, "-mapunused", "-map", f"{out}/main.MAP",
                              "-o", f"{out}/main.elf", f"@{out}/objects.rsp"],
                             cwd=root, capture_output=True, text=True, errors="replace")
        if run.returncode or not (root / out / "main.elf").is_file():
            raise SystemExit("linked-image-gate: the link failed (see run.py link-gate)\n" + run.stdout[-2000:])
        return (objects, elf_image(root / out / "main.elf"),
                {s.name: s.value for s in read_elf(root / out / "main.elf").symbols if s.bind == 1},
                (root / out / "main.MAP").read_text(errors="replace"))


def unit_of(path: str) -> str:
    path = re.sub(r"^build/us/(src|obj)/", "", path).removesuffix(".o")
    return path.removesuffix(".link")


def assign(pieces: list[Piece], objects: list[str], split: dict[str, dict]) -> dict[tuple[str, str], Piece]:
    """(unit, section) -> piece.  The map gives file names only; namesakes come in link order."""
    index: dict[str, list[int]] = defaultdict(list)
    for i, path in enumerate(objects):
        index[Path(path).name].append(i)
    out: dict[tuple[str, str], Piece] = {}
    last: dict[str, int] = defaultdict(lambda: -1)
    for p in pieces:
        candidates = index.get(p.object, [])
        if not candidates:
            continue
        if len(candidates) > 1:
            later = [i for i in candidates if i >= last[p.section]] or candidates
            owners = [i for i in later if p.section in split.get(unit_of(objects[i]), {})]
            candidates = owners or later
        i = candidates[0]
        last[p.section] = i
        key = (unit_of(objects[i]), p.section)
        if key in out:
            old = out[key]
            old.size = max(old.size, p.address + p.size - old.address)
            old.symbols += p.symbols
            old.stripped += p.stripped
        else:
            out[key] = p
    return out


# -------------------------------------------------------------- comparison
def field_values(kind: int, targets: list[int], at: int, bases: list[tuple[int, int]]) -> tuple[int, set[int]]:
    """(mask, accepted values of the patched field) when the relocation points at one of *targets*."""
    if kind == R_PPC_ADDR32:
        return 0xFFFFFFFF, {t & 0xFFFFFFFF for t in targets}
    if kind == R_PPC_REL24:
        return 0x3FFFFFC, {(t - at) & 0x3FFFFFC for t in targets}
    if kind == R_PPC_REL14:
        return 0xFFFC, {(t - at) & 0xFFFC for t in targets}
    if kind == R_PPC_EMB_SDA21:
        return 0x1FFFFF, {register << 16 | (t - base) & 0xFFFF for t in targets for base, register in bases}
    if kind in ADDR16_TYPES:
        return 0xFFFF, {addr16_immediate(t, kind) for t in targets}
    return 0, set()


@dataclass
class Finding:
    section: str
    offset: int
    text: str
    words: int = 1


class Retail:
    """Retail addresses, and where our link put the same thing."""

    def __init__(self, split, pieces, symbols, globals_):
        self.split, self.pieces, self.globals = split, pieces, globals_
        self.owners = sorted((a, b, unit, section) for unit, s in split.items() for section, (a, b) in s.items())
        self.starts = [o[0] for o in self.owners]
        self.symbols = symbols
        self.sorted = sorted((address, name) for name, (_, address) in symbols.items())
        self.addresses = [s[0] for s in self.sorted]
        self.named = {key: dict((n, a) for n, a, _ in reversed(p.symbols)) for key, p in pieces.items()}

    def symbol_at(self, address: int) -> tuple[int, list[str]]:
        i = bisect_right(self.addresses, address) - 1
        if i < 0:
            return 0, []
        base = self.addresses[i]
        names = []
        while i >= 0 and self.addresses[i] == base:
            names.append(self.sorted[i][1])
            i -= 1
        return base, names

    def ours(self, address: int) -> list[int]:
        """Where our image has what retail has at *address* (empty: unknown)."""
        base, names = self.symbol_at(address)
        found = []
        i = bisect_right(self.starts, address) - 1
        for start, end, unit, section in self.owners[max(i - 1, 0):i + 1]:
            if not start <= address <= end or (unit, section) not in self.pieces:
                continue
            named = [self.named[unit, section][n] + address - base
                     for n in names if base >= start and n in self.named[unit, section]
                     and not COMPILER_MADE.fullmatch(n)]
            piece = self.pieces[unit, section]
            found += named or ([piece.address + address - start] if 0 <= end - start - piece.size < 32 else [])
        return found or [self.globals[n] + address - base for n in names if n in self.globals]


def compare(unit, section, ours, retail, elf, at, place, bases, split) -> list[Finding]:
    """Words of one section that differ; *elf* is the retail object, for its relocations."""
    index = elf.sections.index(section)
    owned = {elf.sections.index(s): r[0] for s, r in split.items() if s in elf.sections}
    relocs = defaultdict(list)
    for r in elf.relocs.get(index, ()):
        relocs[r.offset & ~3].append(r)
    out = []
    for off in range(0, min(len(ours), len(retail)) & ~3, 4):
        a, b = ours[off:off + 4], retail[off:off + 4]
        if off not in relocs:
            if a != b:
                out.append(Finding(section, off, f"retail {b.hex()}, ours {a.hex()}"))
            continue
        x, y = int.from_bytes(a, "big"), int.from_bytes(b, "big")
        for r in relocs[off]:
            s = r.symbol
            if s.section in owned and s.section:
                target = owned[s.section] + s.value + r.addend
            elif s.name in place.symbols:
                target = place.symbols[s.name][1] + r.addend
            else:
                continue  # a linker symbol (stack, small-data base)
            targets = place.ours(target)
            mask, values = field_values(r.type, targets, at + off, bases)
            if x & ~mask != y & ~mask:
                out.append(Finding(section, off, f"retail {b.hex()}, ours {a.hex()}"))
            elif targets and mask and x & mask not in values:
                out.append(Finding(section, off, f"retail points at {s.name}+{r.addend:#x}, ours {a.hex()}, "
                                                 f"expected {'/'.join(f'{v:#x}' for v in sorted(values))}"))
            elif not targets:
                out.append(Finding(section, off, f"{s.name}+{r.addend:#x} ({target:#x}) is not in our image", 0))
    return out


def measure(root: Path = ROOT) -> dict[str, list[Finding]]:
    split: dict[str, dict] = defaultdict(dict)
    for name, section, start, end in load_unit_ranges(root / "config/us/splits.txt"):
        split[re.sub(r"\.\w+$", "", name)][section] = (start, end)
    objects, ours, globals_, link_map = link(root)
    pieces = assign(parse_link_map(link_map), objects, split)
    symbols = parse_symbols(root / "config/us/symbols.txt")
    place = Retail(split, pieces, symbols, globals_)
    bases = [(0, 0)] + [(globals_[n], r) for n, r in (("_SDA_BASE_", 13), ("_SDA2_BASE_", 2)) if n in globals_]
    retail = dol_image(root / "orig/us/sys/main.dol")
    from_source = {unit_of(o) for o in objects if o.startswith("build/us/src/")}
    out: dict[str, list[Finding]] = {}
    for u in json.loads((root / "objdiff.json").read_text())["units"]:
        unit = u["name"].removeprefix("main/")
        finished = bool((u.get("metadata") or {}).get("complete"))
        if not u.get("target_path") or not (finished or unit in from_source):
            continue  # without a target_path retail kept nothing of the unit
        found = out.setdefault(unit, [])
        if unit not in from_source:
            found.append(Finding("", 0, "is marked finished, but the link takes retail's object"))
            continue
        elf = read_elf(root / u["target_path"])
        for section, (start, end) in split.get(unit, {}).items():
            if section in SKIPPED or section not in elf.sections:
                continue
            p = pieces.get((unit, section)) or Piece(unit, section, 0, 0)
            missing = end - start - p.size
            data = read_image(retail, start, end - start)
            if section not in NOBITS and p.size:
                found += compare(unit, section, read_image(ours, p.address, p.size), data, elf, p.address,
                                 place, bases, split[unit])
            if missing < 0 or missing >= 32 or (section not in NOBITS and any(data[p.size:])):
                found.append(Finding(section, p.size, f"retail has {end - start:#x} bytes, our link {p.size:#x}"))
            here = {n for n, (s, a) in symbols.items() if start <= a < end}
            for name, size in p.stripped:
                if size and name in here and not HOLE.match(name):
                    found.append(Finding(section, 0, f"{name} ({size:#x} bytes) is stripped: nothing refers to it"))
    return out


def gate(verbose: bool = False) -> int:
    found = measure()
    unknown = [(unit, f) for unit, findings in sorted(found.items()) for f in findings if not f.words]
    wrong = {unit: hits for unit, findings in sorted(found.items()) if (hits := [f for f in findings if f.words])}
    print(f"linked-image-gate: {len(found)} finished unit(s) compared with the retail image, "
          f"{len(unknown)} pointer(s) not checked")
    if verbose:
        for unit, f in unknown:
            print(f"  not checked: {unit} {f.section}+{f.offset:#x}: {f.text}")
    for unit, findings in wrong.items():
        print(f"FAIL: {unit}: {len(findings)} difference(s)", file=sys.stderr)
        for f in findings if verbose else findings[:5]:
            print(f"    {f.section}+{f.offset:#x}: {f.text}", file=sys.stderr)
    if wrong:
        return 1
    print("linked-image-gate: OK")
    return 0


if __name__ == "__main__":
    import argparse

    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--verbose", action="store_true", help="every difference, and the pointers that were not checked")
    sys.exit(gate(ap.parse_args().verbose))
