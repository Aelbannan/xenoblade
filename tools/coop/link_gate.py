#!/usr/bin/env python3
"""Shrink-only main.elf link ratchet (``run.py link-gate``).

Modeled on ``tools/check_unit_rules_frozen.py --ratchet``.  The full link is
attempted (``ninja -k 0 build/<region>/main.elf``), its log is scanned for
multiply-defined / small-data-relocation / ELF_linker internal errors, and the
uncapped missing-symbol list comes from ``link_undefs.py``.  The result is
compared to ``docs/evidence/link_undefs_baseline.json``:

* any missing name not in the baseline            -> FAIL
* any multiply-defined name not in the baseline   -> FAIL
* any error count above its baseline count        -> FAIL
* ``config/*/symbols.txt`` duplicate global names -> FAIL

``--ratchet`` rewrites the baseline, but only by removing entries / lowering
counts (it refuses when anything regressed).

Once the baseline has no missing name the gate also builds ``main.dol`` and
requires its sha1 to be the one in ``config/<region>/build.sha1``.  That holds
while units are still open, because an open unit links retail's split object.
A finished unit with its variables in another order, or a file border in the
wrong place, fails here.  The report names the first differing address with its
owner, the first symbol at another address and, where the word refers to small
data, what it refers to.

CI: only the symbols.txt duplicate check runs in CI (build.yml,
ppc-equivalence job).  The full gate is LOCAL-ONLY: the CI build job never
links main.elf (it builds ``all_source progress``), needs the private
BUILD_IMAGE container plus /orig.
Run ``.venv/bin/python3 tools/coop/run.py link-gate`` before landing link work.

``link_undefs.py`` reads symbol tables, so it also lists names that only
dead-stripped functions reference (MSL's ``malloc``, called from the unused
default ``operator new``).  mwld strips before it resolves and does not report
those: they are no link error.  When mwld's own list is complete it decides,
and the rest is printed separately (see :func:`dead_code_only`).

Pure comparison logic lives in module functions so tests never run the link.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import subprocess
import sys
from bisect import bisect_right
from collections import Counter
from pathlib import Path

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
BASELINE = ROOT / "docs" / "evidence" / "link_undefs_baseline.json"
COUNT_KEYS = ("multiply_defined", "sda_reloc", "elf_internal")

#: Shrink-only name sets: (baseline key, label). ``symbols_dupes`` holds
#: pre-existing config/*/symbols.txt duplicate globals ("<path>: <name>").
NAME_KEYS = (
    ("missing", "missing"),
    ("multiply_defined_names", "multiply-defined"),
    ("symbols_dupes", "symbols.txt duplicate global"),
)

_MULTI_RE = re.compile(r"multiply[- ]defined", re.I)
_SDA_RE = re.compile(r"Small data relocation", re.I)
_INTERNAL_RE = re.compile(r"ELF_linker.*internal|internal.*ELF_linker", re.I)
_QUOTED_RE = re.compile(r"'([^']+)'")
_UNDEF_RE = re.compile(r"undefined:\s+'([^']+)'")
#: mwld stops after about this many error blocks; a longer list may be cut off.
MWLD_ERROR_CAP = 100


# ---------------------------------------------------------------- parsing
def parse_link_log(text: str) -> dict:
    """Count linker error classes and collect multiply-defined names."""
    lines = text.splitlines()
    multi: list[str] = []
    counts = {k: 0 for k in COUNT_KEYS}
    for i, line in enumerate(lines):
        if _MULTI_RE.search(line):
            counts["multiply_defined"] += 1
            # mwld puts the quoted symbol on the same or the preceding line.
            m = _QUOTED_RE.search(line) or (i and _QUOTED_RE.search(lines[i - 1]))
            multi.append(m.group(1) if m else line.strip("# ").strip())
        if _SDA_RE.search(line):
            counts["sda_reloc"] += 1
        if _INTERNAL_RE.search(line):
            counts["elf_internal"] += 1
    return {"counts": counts, "multiply_defined_names": sorted(set(multi))}


def link_attempted(log: str, region: str) -> bool:
    """True iff ninja actually ran the main.elf link step (or it was up to date)."""
    return f"LINK build/{region}/main.elf" in log or "ninja: no work to do" in log


def canonical_missing(rows: list[dict]) -> list[str]:
    """Missing names, with compiler-local ``@N`` labels made edit-stable.

    MWCC numbers ``@N`` labels per TU in declaration order, so any header edit
    renumbers them without changing what is missing. Compare them as a count
    per referring object instead: ``@local[<referrer stem>]#<k>``.
    """
    names: set[str] = set()
    local: dict[str, int] = {}
    for row in rows:
        sym = row["symbol"]
        if not re.fullmatch(r"@\d+", sym):
            names.add(sym)
            continue
        refs = row.get("referrers") or ["?"]
        stem = Path(refs[0]).name.split(".")[0]
        local[stem] = local.get(stem, 0) + 1
    for stem, n in local.items():
        names.update(f"@local[{stem}]#{k}" for k in range(1, n + 1))
    return sorted(names)


def dead_code_only(rows: list[dict], log: str, link_ok: bool) -> set[str]:
    """Missing names mwld does not report: only dead code uses them, or it makes them itself.

    Trusted only when mwld's list is known to be complete: the link succeeded,
    or it reported undefined symbols, fewer than its cap, without an internal
    error, and every reported name is one of *rows* as spelled (mwld may print
    a demangled name, which could not be told apart from an unreported one).
    """
    names = {row["symbol"] for row in rows}
    if link_ok:
        return names
    reported = _UNDEF_RE.findall(log)
    if not reported or len(reported) >= MWLD_ERROR_CAP or _INTERNAL_RE.search(log):
        return set()
    if not set(reported) <= names:
        return set()
    return names - set(reported)


def make_result(undefs: dict, log_info: dict) -> dict:
    return {
        "missing": canonical_missing(undefs.get("missing", [])),
        "multiply_defined_names": log_info["multiply_defined_names"],
        "counts": dict(log_info["counts"]),
    }


# ------------------------------------------------------------- comparison
def compare(baseline: dict, current: dict) -> tuple[list[str], list[str]]:
    """(regressions, improvements) of *current* against *baseline*."""
    regress: list[str] = []
    improve: list[str] = []
    for key, label in NAME_KEYS:
        base, cur = set(baseline.get(key, [])), set(current.get(key, []))
        regress += [f"new {label}: {n}" for n in sorted(cur - base)]
        improve += [f"retired {label}: {n}" for n in sorted(base - cur)]
    for k in COUNT_KEYS:
        b, c = baseline.get("counts", {}).get(k, 0), current.get("counts", {}).get(k, 0)
        if c > b:
            regress.append(f"{k} count rose {b} -> {c}")
        elif c < b:
            improve.append(f"{k} count fell {b} -> {c}")
    return regress, improve


def ratchet(baseline: dict, current: dict) -> dict:
    """Shrink-only update: intersect name sets, take min counts."""
    out = dict(baseline)
    for key, _ in NAME_KEYS:
        out[key] = sorted(set(baseline.get(key, [])) & set(current.get(key, [])))
    out["counts"] = {
        k: min(baseline.get("counts", {}).get(k, 0), current.get("counts", {}).get(k, 0))
        for k in COUNT_KEYS
    }
    return out


def sha1_gate_active(baseline: dict) -> bool:
    """The hash can only be required when nothing is missing."""
    return not baseline.get("missing")


# ------------------------------------------------------------ main.dol
def differing_words(retail: list[tuple[int, bytes]], ours: list[tuple[int, bytes]]) -> list[tuple[int, int, int]]:
    """(address, retail word, our word) for every word of the retail image that is not the same."""
    from tools.coop.linked_image_gate import read_image

    out = []
    for base, data in retail:
        mine = read_image(ours, base, len(data)).ljust(len(data), b"\0")
        if mine == data:
            continue
        for at in range(0, len(data) - 3, 4):
            if data[at:at + 4] != mine[at:at + 4]:
                out.append((base + at, int.from_bytes(data[at:at + 4], "big"), int.from_bytes(mine[at:at + 4], "big")))
    return sorted(out)


class Owners:
    """Names an address by the unit that owns it and the symbol it lies in."""

    def __init__(self, ranges: list[tuple[str, str, int, int]], symbols: dict[str, tuple[str, int]]):
        self.ranges = sorted((start, end, unit, section) for unit, section, start, end in ranges)
        self.symbols = sorted((address, name) for name, (_, address) in symbols.items())
        starts = {section: min((r[0] for r in self.ranges if r[3] == section), default=0)
                  for section in (".sdata", ".sdata2")}
        #: Base register -> its value: small data is addressed from 0x8000 behind the section start.
        self.bases = {reg: start + 0x8000 for reg, start in ((13, starts[".sdata"]), (2, starts[".sdata2"])) if start}

    def name(self, address: int) -> str:
        at = bisect_right(self.ranges, (address, float("inf"))) - 1
        unit = "no unit"
        if at >= 0 and address < self.ranges[at][1]:
            unit = f"{self.ranges[at][2]} {self.ranges[at][3]}"
        at = bisect_right(self.symbols, (address, "\x7f")) - 1
        if at < 0:
            return unit
        start, symbol = self.symbols[at]
        return f"{unit}, {symbol}" + (f"+0x{address - start:X}" if address != start else "")

    def small_data(self, word: int) -> int | None:
        """The address a load, store or addi relative to r13 or r2 refers to."""
        base = self.bases.get(word >> 16 & 31)
        if base is None or not (word >> 26 == 14 or 32 <= word >> 26 <= 55):
            return None
        return base + ((word & 0xFFFF) ^ 0x8000) - 0x8000


def describe_difference(words: list[tuple[int, int, int]], owners: Owners) -> list[str]:
    """The first differing word and the units with the most, for the gate's report."""
    address, want, got = words[0]
    lines = [f"{len(words)} word(s) differ, the first at 0x{address:08X} ({owners.name(address)}): "
             f"retail {want:08X}, ours {got:08X}"]
    targets = [owners.small_data(w) if want >> 16 == got >> 16 else None for w in (want, got)]
    if None not in targets:
        lines.append(f"  retail refers to 0x{targets[0]:08X} ({owners.name(targets[0])}), "
                     f"ours to 0x{targets[1]:08X} ({owners.name(targets[1])})")
    # The variable that moved is behind most differences; the referring code only shows them.
    moved = Counter(owners.name(t) for _, w, g in words if w >> 16 == g >> 16 and (t := owners.small_data(w)))
    lines += [f"  {n} of them refer to {name}" for name, n in moved.most_common(5)]
    return lines


def first_moved(ours: dict[str, int], retail: dict[str, tuple[str, int]], owners: Owners) -> str | None:
    """The lowest symbol our image has at another address than retail: the cause lies there or right before it."""
    moved = [(retail[n][1], n, a) for n, a in ours.items() if n in retail and retail[n][1] != a
             and not n.startswith("__sinit_")]  # two libraries share file names, and so these
    if not moved:
        return None
    want, _, got = min(moved)
    return (f"  {len(moved)} symbol(s) have another address, the first is {owners.name(want)}: "
            f"retail 0x{want:08X}, ours 0x{got:08X}")


def check_image(region: str, ninja: str | None = None, root: Path = ROOT) -> list[str]:
    """Build main.dol and compare it with retail's. Caller MUST hold the build lock."""
    dol = root / "build" / region / "main.dol"
    proc = subprocess.run([ninja or str(root / "ninja"), str(dol.relative_to(root))],
                          cwd=root, capture_output=True, text=True)
    if proc.returncode or not dol.is_file():
        return [f"{dol.relative_to(root)} was not built:\n{(proc.stdout + proc.stderr)[-2000:]}"]
    want = (root / "config" / region / "build.sha1").read_text().split()[0]
    if hashlib.sha1(dol.read_bytes()).hexdigest() == want:
        return []
    from tools.coop.lib.objread import read_elf
    from tools.coop.lib.reloc_canon import parse_symbols
    from tools.coop.lib.weak_dedup import load_unit_ranges
    from tools.coop.linked_image_gate import dol_image

    config = root / "config" / region
    words = differing_words(dol_image(root / "orig" / region / "sys/main.dol"), dol_image(dol))
    if not words:
        return ["main.dol is not retail's: the headers or section sizes differ, not a word of retail's sections"]
    symbols = parse_symbols(config / "symbols.txt")
    owners = Owners(load_unit_ranges(config / "splits.txt"), symbols)
    ours = {s.name: s.value for s in read_elf(dol.with_suffix(".elf")).symbols if s.bind == 1}
    lines = describe_difference(words, owners)
    if moved := first_moved(ours, symbols, owners):
        lines.insert(1, moved)
    return ["main.dol is not retail's: " + "\n".join(lines)]


# ------------------------------------------------------ symbols.txt dupes
_SYM_RE = re.compile(r"^\s*([^\s=]+)\s*=")


def duplicate_globals(text: str) -> list[str]:
    """Global (non-``scope:local``) names defined more than once."""
    seen: set[str] = set()
    dupes: set[str] = set()
    for line in text.splitlines():
        m = _SYM_RE.match(line)
        if not m or "scope:local" in line:
            continue
        name = m.group(1)
        (dupes if name in seen else seen).add(name)
    return sorted(dupes)


def check_symbols_dupes(root: Path = ROOT) -> list[str]:
    errs = []
    for path in sorted((root / "config").glob("*/symbols.txt")):
        for name in duplicate_globals(path.read_text(errors="replace")):
            errs.append(f"{path.relative_to(root)}: {name}")
    return errs


# ------------------------------------------------------------- live run
def run_link(region: str, ninja: str | None = None, root: Path = ROOT) -> tuple[dict, str, int]:
    """Caller MUST hold the build lock. Returns (result, log, link rc)."""
    ninja = ninja or str(root / "ninja")
    elf = f"build/{region}/main.elf"
    proc = subprocess.run(
        [ninja, "-k", "0", elf], cwd=root, capture_output=True, text=True
    )
    log = proc.stdout + proc.stderr
    with_json = root / "build" / region / "link_undefs.json"
    subprocess.run(
        [sys.executable, str(ROOT / "tools/coop/link_undefs.py"),
         "--root", str(root), "--region", region, "--json", str(with_json)],
        cwd=root, capture_output=True, text=True,
    )
    undefs = json.loads(with_json.read_text()) if with_json.is_file() else {"missing": []}
    rows = undefs.get("missing", [])
    dead = dead_code_only(rows, log, proc.returncode == 0 and link_attempted(log, region))
    live = {**undefs, "missing": [row for row in rows if row["symbol"] not in dead]}
    result = make_result(live, parse_link_log(log))
    result["dead_code_only"] = sorted(dead)
    return result, log, proc.returncode


def load_baseline(path: Path = BASELINE) -> dict:
    return json.loads(path.read_text())


def write_baseline(data: dict, path: Path = BASELINE) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=1, sort_keys=True) + "\n")


def gate(region: str, do_ratchet: bool, init: bool, with_lock) -> int:
    """Entry point used by ``run.py link-gate``. *with_lock(fn)* holds the build lock."""
    dupes = check_symbols_dupes()
    errors: list[str] = []
    holder: dict = {}

    def _locked() -> int:
        holder["result"], holder["log"], holder["rc"] = run_link(region)
        if not init and BASELINE.is_file():
            if sha1_gate_active(load_baseline()):
                holder["image"] = check_image(region)
        return 0

    with_lock(_locked)
    if "result" not in holder:
        print("link-gate: could not acquire build lock", file=sys.stderr)
        return 2
    current = holder["result"]
    log_path = ROOT / "build" / region / "link_gate.log"
    log_path.write_text(holder["log"])
    if not link_attempted(holder["log"], region):
        print(
            f"FAIL: link never ran (an input object failed to build); see {log_path.relative_to(ROOT)}",
            file=sys.stderr,
        )
        return 1
    current["region"] = region
    dead = current.pop("dead_code_only", [])
    if dead:
        print(f"  not missing for mwld (dead code only, or linker-generated): {', '.join(dead)}")
    current["symbols_dupes"] = dupes
    if init:
        write_baseline(current)
        print(f"link-gate: wrote initial baseline {BASELINE.relative_to(ROOT)}")
        _summary(current)
        return 0

    baseline = load_baseline()
    regress, improve = compare(baseline, current)
    errors += regress + holder.get("image", [])
    _summary(current)
    if holder.get("image") == []:
        print("link-gate: main.dol is byte-identical to retail")
    for line in improve:
        print(f"  improved: {line}")
    if errors:
        for line in errors:
            print(f"FAIL: {line}", file=sys.stderr)
        print(f"(link log: {log_path.relative_to(ROOT)})", file=sys.stderr)
        return 1
    if do_ratchet and improve:
        write_baseline(ratchet(baseline, current))
        print(f"link-gate: ratcheted baseline ({len(improve)} change(s))")
    elif improve:
        print("link-gate: OK; run with --ratchet to lock in the improvements")
    else:
        print("link-gate: OK")
    return 0


def _summary(r: dict) -> None:
    c = r["counts"]
    print(
        f"link-gate: missing={len(r['missing'])} multiply_defined={c['multiply_defined']} "
        f"sda_reloc={c['sda_reloc']} elf_internal={c['elf_internal']} "
        f"symbols_dupes={len(r.get('symbols_dupes', []))}"
    )


def symbols_only(path: Path = BASELINE) -> int:
    """Cheap standalone check: no symbols.txt duplicate globals beyond the baseline."""
    allowed = set(load_baseline(path).get("symbols_dupes", [])) if path.is_file() else set()
    cur = check_symbols_dupes()
    new = [d for d in cur if d not in allowed]
    for d in new:
        print(f"FAIL: new symbols.txt duplicate global: {d}", file=sys.stderr)
    print(f"symbols.txt: {len(cur)} duplicate global(s), {len(new)} new vs baseline")
    return 1 if new else 0
