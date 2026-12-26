#!/usr/bin/env python3
"""Derived "clean" faithfulness tier on top of FULL_MATCH/EQUIVALENT_MATCH.

A function is **clean** when it is accepted (``targets.json`` status
FULL_MATCH or EQUIVALENT_MATCH) AND its source body carries zero tracked
smells (the gated ``smell_report.METRICS`` families: extern "C", ``self``
params, ``void*``, raw pointer / deref arithmetic, inline asm, rN params,
goto, fakematch-candidate shapes). A TU is clean when every registered target
in it is clean.

The tier is purely derived (targets.json + a source scan); it is not a
registry status. ``def_index`` finds the body of each compiled symbol: in the
unit's own file, in a header (inline members, templates) or in a macro of a
header. The ``function`` label of targets.json is not used, it can be older
than the symbol. A body that begins in column 0 is judged up to the next
definition in column 0 (``ptr_sites.function_spans``), so declarations written
between two functions count for the first one. When several definitions match
one target (overloads), the target is clean only if all of them are.

Never counted clean, and shown in rows of their own: functions the compiler
wrote (``this`` adjusting thunks, ``__sinit_``, members no class declares) and
accepted targets whose definition was not found (``unlocated``). nw4r is shown
apart from the project's own code; libraries outside the scanned roots are only
counted.

Usage:
    python3 tools/coop/clean_tier.py            # summary to stdout
    python3 tools/coop/clean_tier.py --dirty    # list accepted-but-dirty functions
    python3 tools/coop/clean_tier.py --places   # list where each accepted function was found
"""

from __future__ import annotations

import os

import argparse
import json
import sys
from dataclasses import dataclass, field
from pathlib import Path

# XB_REPO_ROOT: measure another checkout (checkpoint --isolated: .scratch/landtree)
ROOT = Path(os.environ.get("XB_REPO_ROOT") or Path(__file__).resolve().parents[2]).resolve()
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from tools.coop.ptr_sites import (  # noqa: E402
    ACCEPTED_STATUSES,
    TARGETS,
    _read_lines,
    function_spans,
)
from tools.coop.def_index import NO_BODY, PLACES, Macro, Tree, symbol_name  # noqa: E402
from tools.coop.land.bans import pre_include_define_applies, pseudo_member_applies  # noqa: E402
from tools.coop.smell_scan import reinterpret_cast_applies, scan_text  # noqa: E402

# Must mirror smell_report.METRICS keys (kept here to avoid an import cycle;
# test_smell_ratchet pins the equality).
CLEAN_METRICS = (
    "extern_c_nonlbl_decl",
    "extern_c_nonlbl_def",
    "extern_cpp_decl",
    "self_params",
    "void_ptr",
    "ptr_arith",
    "deref_arith",
    "asm_code",
    "rn_params",
    "reg_local",
    "goto_count",
    "pseudo_member",
    "reinterpret_cast",
    "c_style_ptr_cast",
    "c_style_prim_ptr_cast",
    "ptr_pun_deref",
    "hand_vptr_call",
    "ptr_to_int_cast",
    "const_cast",
    "pre_include_define",
    "char_literal_cast",
    "cpp_undef",
    "hand_libc_extern",
    "memset_this",
    "self_assign",
    "manual_dtor_call",
    "raw_hex_escape_str",
    "delete_void_ptr",
    "asm_insn_shim",
    "schedule_pragma",
    "init_side_effect",
)


@dataclass
class FuncResult:
    id: str
    source: str
    function: str
    size: int
    accepted: bool
    place: str = "missing"  # key of def_index.PLACES
    smells: dict[str, int] = field(default_factory=dict)

    @property
    def located(self) -> bool:
        return self.place != "missing" and not self.no_body

    @property
    def no_body(self) -> bool:
        return self.place in NO_BODY

    @property
    def clean(self) -> bool:
        return self.accepted and self.located and not self.smells


def body_smells(text: str, source: str | None = None) -> dict[str, int]:
    st = scan_text(text)
    if source is not None and not pseudo_member_applies(source):
        st.pseudo_member = 0
    if source is not None and not reinterpret_cast_applies(source):
        st.reinterpret_cast = 0
        st.c_style_ptr_cast = 0
        st.c_style_prim_ptr_cast = 0
    if source is not None and not pre_include_define_applies(source):
        st.pre_include_define = 0
        st.extern_cpp_decl = 0
        st.cpp_undef = 0
    return {k: getattr(st, k) for k in CLEAN_METRICS if getattr(st, k)}


def _size(v) -> int:
    if isinstance(v, int):
        return v
    try:
        return int(str(v), 0)
    except (TypeError, ValueError):
        return 0


class _Bodies:
    """The smells of each definition, measured once."""

    def __init__(self, root: Path) -> None:
        self.root = root
        self.tree = Tree(root)
        self._lines: dict[str, list[str]] = {}
        self._column0: dict[str, dict[int, int]] = {}
        self._smells: dict[object, dict[str, int]] = {}

    def smells(self, body) -> dict[str, int]:
        if body not in self._smells:
            self._smells[body] = body_smells(self._text(body), body.path)
        return self._smells[body]

    def _text(self, body) -> str:
        if isinstance(body, Macro):
            return body.text
        path = body.path
        if path not in self._lines:
            self._lines[path] = _read_lines(self.root / path)
            self._column0[path] = {a: b for a, b, _ in function_spans(self._lines[path])}
        ends = [self._column0[path].get(n, 0) for n in range(body.first, body.last + 1)]
        return "\n".join(self._lines[path][body.first - 1:max(body.last, *ends)])


def classify(targets: list[dict], roots, root: Path = ROOT) -> list[FuncResult]:
    """One FuncResult per target whose source lives under ``roots``."""
    prefixes = tuple(r.rstrip("/") + "/" for r in roots)
    bodies = _Bodies(root)
    out: list[FuncResult] = []
    for t in sorted(targets, key=lambda t: t.get("source") or ""):
        src = t.get("source") or ""
        if not src.startswith(prefixes):
            continue
        symbol = t.get("symbol") or ""
        name = symbol_name(symbol)
        res = FuncResult(
            id=t.get("id", ""), source=src, function="::".join((*name.scope, name.name)),
            size=_size(t.get("size")), accepted=t.get("status") in ACCEPTED_STATUSES,
        )
        if res.accepted and symbol:
            found = bodies.tree.find(src, symbol)
            res.place = found.how
            for body in found.bodies:
                for m, v in bodies.smells(body).items():
                    res.smells[m] = res.smells.get(m, 0) + v
        out.append(res)
    return out


# Shown as rows of their own: nw4r is NintendoWare's code, not the project's.
AREAS = (("project", ("src/kyoshin/", "libs/monolib/")), ("nw4r", ("libs/nw4r/",)))


def area_of(source: str) -> str:
    return next((name for name, dirs in AREAS if source.startswith(dirs)), "project")


@dataclass
class Summary:
    accepted: int = 0
    accepted_bytes: int = 0
    clean: int = 0
    clean_bytes: int = 0
    dirty: int = 0
    dirty_bytes: int = 0
    unlocated: int = 0
    unlocated_bytes: int = 0
    no_body: int = 0
    no_body_bytes: int = 0
    tus: int = 0
    clean_tus: int = 0
    clean_tus_own: int = 0  # leaving aside the functions the compiler wrote
    places: dict[str, dict[str, int]] = field(default_factory=dict)  # area -> place -> functions
    areas: dict[str, "Summary"] = field(default_factory=dict)
    libraries: dict[str, tuple[int, int]] = field(default_factory=dict)  # accepted, bytes; not judged
    dirty_by_metric: dict[str, int] = field(default_factory=dict)
    per_tu: dict[str, dict[str, int]] = field(default_factory=dict)


def summarize(results: list[FuncResult]) -> Summary:
    """The totals, and one Summary per area in ``areas``."""
    s = _summarize(results)
    for name, _ in AREAS:
        part = [r for r in results if area_of(r.source) == name]
        s.areas[name] = _summarize(part)
        counts = s.places.setdefault(name, {})
        for r in part:
            if r.accepted:
                counts[r.place] = counts.get(r.place, 0) + 1
    return s


def _summarize(results: list[FuncResult]) -> Summary:
    s = Summary()
    tu_all_clean: dict[str, bool] = {}
    tu_own_clean: dict[str, bool] = {}
    for r in results:
        tu = s.per_tu.setdefault(r.source, {"clean": 0, "clean_bytes": 0, "dirty": 0, "dirty_bytes": 0})
        tu_all_clean[r.source] = tu_all_clean.get(r.source, True) and r.clean
        if not r.no_body:
            tu_own_clean[r.source] = tu_own_clean.get(r.source, True) and r.clean
        if not r.accepted:
            continue
        s.accepted += 1
        s.accepted_bytes += r.size
        if r.no_body:
            s.no_body += 1
            s.no_body_bytes += r.size
        elif not r.located:
            s.unlocated += 1
            s.unlocated_bytes += r.size
        elif r.clean:
            s.clean += 1
            s.clean_bytes += r.size
            tu["clean"] += 1
            tu["clean_bytes"] += r.size
        else:
            s.dirty += 1
            s.dirty_bytes += r.size
            tu["dirty"] += 1
            tu["dirty_bytes"] += r.size
            for m in r.smells:
                s.dirty_by_metric[m] = s.dirty_by_metric.get(m, 0) + 1
    s.tus = len(tu_all_clean)
    s.clean_tus = sum(tu_all_clean.values())
    s.clean_tus_own = sum(tu_own_clean.values())
    return s


def compute(roots, targets_path: Path | None = None) -> tuple[list[FuncResult], Summary]:
    data = json.loads(Path(targets_path or TARGETS).read_text())
    targets = data.get("targets", [])
    results = classify(targets, roots)
    s = summarize(results)
    s.libraries = libraries(targets, roots)
    return results, s


def libraries(targets: list[dict], roots) -> dict[str, tuple[int, int]]:
    """Accepted functions and bytes per library outside *roots*. Their style is not ours to judge."""
    prefixes = tuple(r.rstrip("/") + "/" for r in roots)
    out: dict[str, tuple[int, int]] = {}
    for t in targets:
        src = t.get("source") or ""
        if not src or src.startswith(prefixes) or t.get("status") not in ACCEPTED_STATUSES:
            continue
        name = "/".join(src.split("/")[:2])
        n, size = out.get(name, (0, 0))
        out[name] = (n + 1, size + _size(t.get("size")))
    return dict(sorted(out.items()))


def main() -> int:
    from tools.coop.smell_report import ROOTS

    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--dirty", action="store_true", help="list accepted-but-dirty functions")
    ap.add_argument("--places", action="store_true", help="list where each accepted function was found")
    args = ap.parse_args()
    results, s = compute(ROOTS)
    if args.dirty:
        for r in results:
            if r.accepted and r.located and not r.clean:
                sm = ",".join(f"{k}={v}" for k, v in sorted(r.smells.items()))
                print(f"{r.source}\t{r.function}\t{r.size}\t{sm}")
        return 0
    if args.places:
        for r in results:
            if r.accepted:
                print(f"{r.place}\t{r.source}\t{r.function}\t{r.size}")
        return 0
    for name, part in (("all", s), *s.areas.items()):
        print(f"{name}: accepted {part.accepted} ({part.accepted_bytes} B): clean {part.clean} ({part.clean_bytes} B), "
              f"dirty {part.dirty} ({part.dirty_bytes} B), written by the compiler {part.no_body} ({part.no_body_bytes} B), "
              f"unlocated {part.unlocated} ({part.unlocated_bytes} B); clean TUs {part.clean_tus}/{part.tus}, "
              f"{part.clean_tus_own} without the compiler's functions")
    for key, text in PLACES.items():
        print(f"  {text}: " + ", ".join(f"{a} {c.get(key, 0)}" for a, c in s.places.items()))
    for name, (n, size) in s.libraries.items():
        print(f"library, not judged: {name}: accepted {n} ({size} B)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
