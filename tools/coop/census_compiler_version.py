#!/usr/bin/env python3
"""Census per-object MWCC compiler versions across non-100% units.

For every unit in ``build/<region>/report.json`` that is not yet 100% matched,
compiles the unit's working-tree source into a private scratch directory under
``/tmp/xb/cvsweep/`` using each candidate compiler version found in
``configure.py`` and present under ``build/compilers/`` (keeping all other
cflags identical). Evaluates every candidate with the project's own
``objdiff-cli`` report generator and ``tools/coop/lib/full_match.py`` +
``tools/coop/lib/objdiff_hexdiff.py`` verdict logic (the same combined ``✓``
proof used by ``tools/coop/hexdiff.py``).

Read-only with respect to the repository working tree and ``build/``: takes no
build lock, never edits ``configure.py`` or ``src/``/``libs/``, and never
invokes ``mwcceppc.exe`` outside ``build/tools/wibo``.
"""
from __future__ import annotations

import argparse
import ast
import concurrent.futures
import difflib
import fnmatch
import json
import os
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import threading
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Iterable, Mapping, Sequence

_REPO = Path(__file__).resolve().parents[2]
if str(_REPO) not in sys.path:
    sys.path.insert(0, str(_REPO))

from tools.coop.lib.config import load_config
from tools.coop.lib.full_match import (
    compare_unit_functions,
    load_layout,
    recover_retail_names,
)
from tools.coop.lib.objdiff_hexdiff import (
    BOTH_FAIL_MARK,
    combine_verdict,
    pair_report_function,
    parse_report,
)
from tools.coop.lib.project import Project
from tools.ppc_equivalence.elf_symbols import (
    FunctionBytes,
    _resolve_candidates as _elf_resolve_candidates,
    list_code_functions,
)

DEFAULT_OUT = Path("/tmp/xb/cvsweep/results.tsv")
DEFAULT_PLANS_DIR = Path("/tmp/xb/plans")
DEFAULT_WORK_ROOT = Path("/tmp/xb/cvsweep/work")
MAX_COMPILE_JOBS = 4
_EPS = 1e-6

# Deterministic tie-break preference when two candidate versions tie on all
# match metrics (lower rank wins).
_VERSION_PREFERENCE = (
    "Wii/1.1",
    "Wii/1.0a",
    "Wii/1.0",
    "GC/3.0a5.2",
    "GC/3.0a3.4",
)

_HELPER_CATEGORIES = {
    "DolphinLib": "sdk",
    "criwareLib": "criware",
    "nw4rLib": "nw4r",
}

_MWCC_RULES = frozenset({"mwcc", "mwcc_sjis", "mwcc_extab", "mwcc_sjis_extab"})


@dataclass(frozen=True)
class ConfigureObject:
    """One ``Object(...)`` declaration parsed from ``configure.py``."""

    name: str
    lib: str
    helper: str
    category: str
    matching_kind: str
    explicit_mw_version: str | None
    lineno: int
    end_lineno: int
    call_start_col: int
    call_end_col: int
    name_arg_end_lineno: int
    name_arg_end_col: int
    mw_kw_span: tuple[int, int, int, int] | None  # (start_line, start_col, end_line, end_col)


@dataclass(frozen=True)
class NinjaBuildEntry:
    """One MWCC object build edge parsed from ``build.ninja``."""

    out_path: str
    rule: str
    src_path: str
    mw_version: str
    cflags: str
    extab_padding: str | None = None


@dataclass(frozen=True)
class FunctionEval:
    """Combined hexdiff + objdiff evaluation of one retail function."""

    name: str
    present: bool
    bytes_match: bool
    objdiff_percent: float | None
    unpaired: bool
    full_match: bool
    mark: str


@dataclass(frozen=True)
class UnitEval:
    """Whole-unit evaluation for one compiler version."""

    version: str
    compile_ok: bool
    error: str | None = None
    total_functions: int = 0
    matched_functions: int = 0
    bytes_matched: int = 0
    unit_fuzzy_percent: float = 0.0
    functions: dict[str, FunctionEval] = field(default_factory=dict)

    def function_percent_sum(self) -> float:
        return sum(
            fn.objdiff_percent
            for fn in self.functions.values()
            if not fn.unpaired and fn.objdiff_percent is not None
        )


@dataclass(frozen=True)
class TargetUnit:
    """Resolved non-100% target unit ready for compiler sweep."""

    unit_name: str
    object_name: str
    lib: str
    helper: str
    category: str
    source_path: str
    target_path: str
    base_path: str
    objdiff_entry: dict[str, Any]
    configure_obj: ConfigureObject | None
    ninja_entry: NinjaBuildEntry
    report_fuzzy_percent: float
    report_matched_functions: int
    report_total_functions: int


@dataclass(frozen=True)
class SweepResult:
    """Outcome of sweeping all candidate versions on one unit."""

    target: TargetUnit
    current_version: str
    baseline: UnitEval
    best: UnitEval | None
    gained_symbols: tuple[str, ...]
    all_evals: dict[str, UnitEval]
    patch_path: Path | None = None

    @property
    def strictly_improves(self) -> bool:
        return self.best is not None


# ── configure.py AST parsing ───────────────────────────────────────────────


def _const_str(node: ast.AST | None) -> str | None:
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
        return node.value
    return None


def _matching_kind(node: ast.AST) -> str:
    if isinstance(node, ast.Name):
        return node.id
    if isinstance(node, ast.Constant):
        return str(node.value)
    return "Unknown"


def _parse_object_call(
    call: ast.Call,
    *,
    lib_name: str,
    helper: str,
    category: str,
) -> ConfigureObject | None:
    if not (isinstance(call.func, ast.Name) and call.func.id == "Object"):
        return None
    if len(call.args) < 2:
        return None
    name = _const_str(call.args[1])
    if not name:
        return None
    mw_kw = next((kw for kw in call.keywords if kw.arg == "mw_version"), None)
    explicit_mw = _const_str(mw_kw.value) if mw_kw is not None else None
    mw_span: tuple[int, int, int, int] | None = None
    if mw_kw is not None:
        v = mw_kw.value
        if (
            v.lineno is not None
            and v.col_offset is not None
            and v.end_lineno is not None
            and v.end_col_offset is not None
        ):
            mw_span = (v.lineno, v.col_offset, v.end_lineno, v.end_col_offset)
    name_arg = call.args[1]
    assert (
        call.lineno is not None
        and call.end_lineno is not None
        and call.col_offset is not None
        and call.end_col_offset is not None
        and name_arg.end_lineno is not None
        and name_arg.end_col_offset is not None
    )
    return ConfigureObject(
        name=name,
        lib=lib_name,
        helper=helper,
        category=category,
        matching_kind=_matching_kind(call.args[0]),
        explicit_mw_version=explicit_mw,
        lineno=call.lineno,
        end_lineno=call.end_lineno,
        call_start_col=call.col_offset,
        call_end_col=call.end_col_offset,
        name_arg_end_lineno=name_arg.end_lineno,
        name_arg_end_col=name_arg.end_col_offset,
        mw_kw_span=mw_span,
    )


def parse_configure_objects(configure_text: str) -> tuple[list[ConfigureObject], list[str]]:
    """Parse ``configure.py`` to extract all ``Object(...)`` entries and MW versions.

    Returns ``(objects, referenced_versions)`` where ``referenced_versions`` is
    the sorted deduplicated list of ``GC/*`` and ``Wii/*`` string literals found
    in ``configure.py``.
    """
    tree = ast.parse(configure_text)

    versions: set[str] = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Constant) and isinstance(node.value, str):
            if node.value.startswith(("GC/", "Wii/")):
                versions.add(node.value)

    libs_node: ast.List | None = None
    for stmt in tree.body:
        if isinstance(stmt, ast.Assign):
            for target in stmt.targets:
                if (
                    isinstance(target, ast.Attribute)
                    and isinstance(target.value, ast.Name)
                    and target.value.id == "config"
                    and target.attr == "libs"
                    and isinstance(stmt.value, ast.List)
                ):
                    libs_node = stmt.value

    objects: list[ConfigureObject] = []
    if libs_node is not None:
        for elt in libs_node.elts:
            lib_name = ""
            helper = ""
            category = ""
            obj_elts: list[ast.AST] = []
            if isinstance(elt, ast.Dict):
                pairs = {
                    _const_str(k): v
                    for k, v in zip(elt.keys, elt.values)
                    if _const_str(k) is not None
                }
                lib_name = _const_str(pairs.get("lib")) or ""
                cat_node = pairs.get("progress_category")
                category = _const_str(cat_node) or ""
                objs_node = pairs.get("objects")
                if isinstance(objs_node, ast.List):
                    obj_elts = list(objs_node.elts)
            elif isinstance(elt, ast.Call) and isinstance(elt.func, ast.Name):
                helper = elt.func.id
                category = _HELPER_CATEGORIES.get(helper, "")
                if elt.args:
                    lib_name = _const_str(elt.args[0]) or ""
                if len(elt.args) > 1 and isinstance(elt.args[1], ast.List):
                    obj_elts = list(elt.args[1].elts)
            for item in obj_elts:
                if isinstance(item, ast.Call):
                    parsed = _parse_object_call(
                        item, lib_name=lib_name, helper=helper, category=category
                    )
                    if parsed is not None:
                        objects.append(parsed)

    return objects, sorted(versions)


def discover_candidate_versions(configure_text: str, compilers_dir: Path) -> list[str]:
    """Enumerate compiler versions referenced by ``configure.py`` that exist on disk."""
    _, referenced = parse_configure_objects(configure_text)
    available = [
        ver for ver in referenced
        if (compilers_dir / ver / "mwcceppc.exe").is_file()
    ]
    return sorted(available)


# ── build.ninja parsing & compile command construction ─────────────────────


def parse_ninja_builds(ninja_text: str) -> dict[str, NinjaBuildEntry]:
    """Parse MWCC build statements from ``build.ninja`` (read-only)."""
    unfolded = re.sub(r"\$\n[ \t]*", "", ninja_text)
    lines = unfolded.splitlines()
    default_mw = ""
    entries: dict[str, NinjaBuildEntry] = {}

    i = 0
    n = len(lines)
    while i < n:
        line = lines[i]
        if line.startswith("mw_version = "):
            default_mw = line.split(" = ", 1)[1].strip()
            i += 1
            continue
        if line.startswith("build "):
            m = re.match(r"^build ([^:]+): (\S+) (\S+)", line)
            if m:
                out_path = m.group(1).strip()
                rule = m.group(2)
                src_path = m.group(3)
                props: dict[str, str] = {}
                j = i + 1
                while j < n and lines[j].startswith("  "):
                    key, sep, val = lines[j].strip().partition(" = ")
                    if sep:
                        props[key] = val
                    j += 1
                if rule in _MWCC_RULES:
                    entries[out_path] = NinjaBuildEntry(
                        out_path=out_path,
                        rule=rule,
                        src_path=src_path,
                        mw_version=props.get("mw_version", default_mw),
                        cflags=props.get("cflags", ""),
                        extab_padding=props.get("extab_padding"),
                    )
                i = j
                continue
        i += 1
    return entries


def build_compile_command(
    entry: NinjaBuildEntry,
    mw_version: str,
    out_dir: Path,
) -> tuple[list[str], list[str] | None]:
    """Return ``(compile_argv, optional_extab_post_argv)`` using ``build/tools/wibo``.

    Keeps the exact cflags and wrapper (``sjiswrap.exe`` for ``*_sjis`` rules)
    from ``build.ninja``, only substituting ``mw_version`` and redirecting
    ``-o`` to *out_dir*.
    """
    if entry.rule not in _MWCC_RULES:
        raise ValueError(f"unsupported ninja rule {entry.rule!r} for {entry.out_path}")

    cmd: list[str] = ["build/tools/wibo"]
    if "sjis" in entry.rule:
        cmd.append("build/tools/sjiswrap.exe")
    cmd.append(f"build/compilers/{mw_version}/mwcceppc.exe")
    if entry.cflags:
        cmd.extend(shlex.split(entry.cflags))
    cmd.extend(["-MMD", "-c", entry.src_path, "-o", str(out_dir)])

    post_cmd: list[str] | None = None
    if "extab" in entry.rule:
        obj_path = str(out_dir / f"{Path(entry.src_path).stem}.o")
        post_cmd = [
            "build/tools/dtk",
            "extab",
            "clean",
            "--padding",
            entry.extab_padding or "",
            obj_path,
            obj_path,
        ]
    return cmd, post_cmd


# ── target selection & filtering ───────────────────────────────────────────


def _unit_needs_sweep(report_unit: Mapping[str, Any]) -> bool:
    """Return True if a report.json unit is not yet 100% matched."""
    measures = report_unit.get("measures") or {}
    fuzzy = float(measures.get("fuzzy_match_percent") or 0.0)
    matched_fns = int(measures.get("matched_functions") or 0)
    total_fns = int(measures.get("total_functions") or 0)
    if total_fns == 0:
        return False
    return fuzzy < 100.0 - 1e-9 or matched_fns < total_fns


def _matches_lib_filter(
    *,
    lib: str,
    helper: str,
    category: str,
    filters: Sequence[str],
) -> bool:
    if not filters:
        return True
    lib_l = lib.lower()
    helper_l = helper.lower()
    cat_l = category.lower()
    for raw in filters:
        pat = raw.strip().lower()
        if not pat:
            continue
        if pat in (lib_l, helper_l, cat_l):
            return True
        if any(ch in pat for ch in "*?[") and (
            fnmatch.fnmatchcase(lib_l, pat)
            or fnmatch.fnmatchcase(helper_l, pat)
            or fnmatch.fnmatchcase(cat_l, pat)
        ):
            return True
    return False


def _matches_unit_glob(
    *,
    unit_name: str,
    object_name: str,
    source_path: str,
    globs: Sequence[str],
) -> bool:
    if not globs:
        return True
    stripped = unit_name.removeprefix("main/")
    candidates = (unit_name, stripped, object_name, source_path)
    for raw in globs:
        pat = raw.strip()
        if not pat:
            continue
        for cand in candidates:
            if cand and (fnmatch.fnmatchcase(cand, pat) or fnmatch.fnmatchcase(cand.lower(), pat.lower())):
                return True
    return False


def _configure_key_for_unit(unit_name: str) -> str:
    return unit_name.removeprefix("main/")


def select_targets(
    report_units: Sequence[Mapping[str, Any]],
    objdiff_units: Sequence[Mapping[str, Any]],
    configure_objects: Sequence[ConfigureObject],
    ninja_builds: Mapping[str, NinjaBuildEntry],
    *,
    unit_globs: Sequence[str] = (),
    lib_filters: Sequence[str] = (),
    skip_matching: bool = False,
    include_matched: bool = False,
) -> list[TargetUnit]:
    """Select report units matching optional ``--units`` / ``--libs`` filters.

    By default skips already 100%-matched units; pass ``include_matched=True``
    to include them (for library-level compiler regression sweeps).
    """
    objdiff_by_name = {str(u.get("name", "")): dict(u) for u in objdiff_units}
    cfg_by_stem: dict[str, ConfigureObject] = {}
    for co in configure_objects:
        stem = str(Path(co.name).with_suffix(""))
        cfg_by_stem[stem] = co

    targets: list[TargetUnit] = []
    for ru in report_units:
        measures = ru.get("measures") or {}
        if int(measures.get("total_functions") or 0) == 0:
            continue
        if not include_matched and not _unit_needs_sweep(ru):
            continue
        unit_name = str(ru.get("name", ""))
        ou = objdiff_by_name.get(unit_name)
        if ou is None:
            continue
        base_path = str(ou.get("base_path") or "")
        target_path = str(ou.get("target_path") or "")
        if not base_path or not target_path:
            continue
        ninja_entry = ninja_builds.get(base_path)
        if ninja_entry is None:
            continue

        cfg_obj = cfg_by_stem.get(_configure_key_for_unit(unit_name))
        if skip_matching and cfg_obj is not None and cfg_obj.matching_kind in ("Matching", "MatchingCodeOnly"):
            continue

        meta = ru.get("metadata") or {}
        source_path = str(meta.get("source_path") or ninja_entry.src_path)
        object_name = cfg_obj.name if cfg_obj is not None else _configure_key_for_unit(unit_name)
        lib = cfg_obj.lib if cfg_obj is not None else ""
        helper = cfg_obj.helper if cfg_obj is not None else ""
        cats = meta.get("progress_categories") or []
        category = (cfg_obj.category if cfg_obj and cfg_obj.category else (str(cats[0]) if cats else ""))

        if not _matches_lib_filter(lib=lib, helper=helper, category=category, filters=lib_filters):
            continue
        if not _matches_unit_glob(
            unit_name=unit_name,
            object_name=object_name,
            source_path=source_path,
            globs=unit_globs,
        ):
            continue

        measures = ru.get("measures") or {}
        targets.append(
            TargetUnit(
                unit_name=unit_name,
                object_name=object_name,
                lib=lib,
                helper=helper,
                category=category,
                source_path=source_path,
                target_path=target_path,
                base_path=base_path,
                objdiff_entry=ou,
                configure_obj=cfg_obj,
                ninja_entry=ninja_entry,
                report_fuzzy_percent=float(measures.get("fuzzy_match_percent") or 0.0),
                report_matched_functions=int(measures.get("matched_functions") or 0),
                report_total_functions=int(measures.get("total_functions") or 0),
            )
        )
    return targets


# ── improvement & selection logic ──────────────────────────────────────────


def _effective_pct(fn: FunctionEval) -> float | None:
    if fn.unpaired or not fn.present:
        return None
    return fn.objdiff_percent


def eval_function_diff(
    baseline: UnitEval,
    candidate: UnitEval,
) -> tuple[list[str], list[str], list[str]]:
    """Compare per-function ``✓`` sets and match quality of *candidate* vs *baseline*.

    Returns ``(gained_ok, lost_ok, regressed)`` where:
    - ``gained_ok``: functions with ``full_match`` in *candidate* but not *baseline*,
    - ``lost_ok``: functions with ``full_match`` in *baseline* but not *candidate*,
    - ``regressed``: functions in ``lost_ok`` plus any function that lost
      ``bytes_match``, disappeared/became unpaired, or dropped in ``objdiff_percent``.
    """
    if not baseline.compile_ok:
        return [], [], []
    base_ok = {name for name, fn in baseline.functions.items() if fn.full_match}
    if not candidate.compile_ok:
        lost = sorted(base_ok)
        return [], lost, list(lost)

    cand_ok = {name for name, fn in candidate.functions.items() if fn.full_match}
    gained_ok = sorted(cand_ok - base_ok)
    lost_ok = sorted(base_ok - cand_ok)
    lost_set = set(lost_ok)

    regressed: list[str] = []
    for name, bfn in baseline.functions.items():
        cfn = candidate.functions.get(name)
        if cfn is None:
            if bfn.present or bfn.full_match or bfn.bytes_match:
                regressed.append(name)
            continue

        fn_regressed = name in lost_set
        if not fn_regressed and bfn.bytes_match and not cfn.bytes_match:
            fn_regressed = True
        if not fn_regressed:
            bp = _effective_pct(bfn)
            cp = _effective_pct(cfn)
            if bp is not None and (cp is None or cp < bp - _EPS):
                fn_regressed = True
        if fn_regressed:
            regressed.append(name)

    return gained_ok, lost_ok, regressed


def is_strict_improvement(
    baseline: UnitEval,
    candidate: UnitEval,
) -> tuple[bool, list[str], list[str]]:
    """Check whether *candidate* strictly improves *baseline* with zero regressions.

    Strict improvement compares per-function ``✓`` (``full_match``) sets rather
    than raw counts:
    - Both builds succeeded.
    - Gain set (``cand_ok - base_ok``) is non-empty.
    - Loss set (``base_ok - cand_ok``) is empty.
    - Unit-level ``fuzzy_match_percent`` does not decrease.
    - No retail function regresses (no lost ``✓``, no lost ``bytes_match``,
      no paired function becomes unpaired or drops in ``objdiff_percent``).

    Returns ``(ok, gained_symbols, regressed_symbols)``.
    """
    if not baseline.compile_ok or not candidate.compile_ok:
        return False, [], []

    gained_ok, lost_ok, regressed = eval_function_diff(baseline, candidate)
    ok = (
        bool(gained_ok)
        and not lost_ok
        and not regressed
        and candidate.unit_fuzzy_percent >= baseline.unit_fuzzy_percent - _EPS
    )
    return ok, gained_ok, regressed


def _version_rank(version: str) -> tuple[int, str]:
    try:
        return (_VERSION_PREFERENCE.index(version), version)
    except ValueError:
        return (len(_VERSION_PREFERENCE), version)


def select_best_version(
    baseline: UnitEval,
    candidates: Sequence[UnitEval],
) -> tuple[UnitEval | None, list[str]]:
    """Pick the best strictly-improving candidate version (or ``(None, [])``)."""
    passing: list[tuple[UnitEval, list[str]]] = []
    for cand in candidates:
        if cand.version == baseline.version:
            continue
        ok, gained, _ = is_strict_improvement(baseline, cand)
        if ok:
            passing.append((cand, gained))
    if not passing:
        return None, []

    def sort_key(item: tuple[UnitEval, list[str]]) -> tuple[Any, ...]:
        ev, _ = item
        v_idx, v_str = _version_rank(ev.version)
        return (
            -ev.matched_functions,
            -round(ev.unit_fuzzy_percent, 6),
            -ev.bytes_matched,
            -round(ev.function_percent_sum(), 6),
            v_idx,
            v_str,
        )

    passing.sort(key=sort_key)
    return passing[0]


# ── configure.py one-line patch generation ─────────────────────────────────


def slug_for_object(object_name: str) -> str:
    """Build a collision-free filesystem-safe slug for ``CV-<slug>.patch``."""
    stem = str(Path(object_name).with_suffix(""))
    slug = re.sub(r"[^A-Za-z0-9._-]+", "-", stem).strip("-")
    return slug or "object"


def _splice_line_utf8(line: str, start_byte: int, end_byte: int, replacement: str) -> str:
    raw = line.encode("utf-8")
    out = raw[:start_byte] + replacement.encode("utf-8") + raw[end_byte:]
    return out.decode("utf-8")


def apply_configure_mw_version(
    configure_text: str,
    obj: ConfigureObject,
    new_version: str,
) -> str:
    """Return *configure_text* with *obj*'s ``mw_version`` updated on one line."""
    lines = configure_text.splitlines(keepends=True)
    quoted = f'"{new_version}"'

    if obj.mw_kw_span is not None:
        sl, sc, el, ec = obj.mw_kw_span
        if sl != el:
            raise ValueError(
                f"mw_version expression for {obj.name} spans multiple lines ({sl}..{el})"
            )
        lines[sl - 1] = _splice_line_utf8(lines[sl - 1], sc, ec, quoted)
    elif obj.lineno == obj.end_lineno:
        # Single-line Object(...): insert before the closing ')'.
        idx = obj.end_lineno - 1
        col = obj.call_end_col - 1
        lines[idx] = _splice_line_utf8(lines[idx], col, col, f', mw_version={quoted}')
    else:
        # Multi-line Object(...): insert right after the 2nd positional arg (path).
        idx = obj.name_arg_end_lineno - 1
        col = obj.name_arg_end_col
        lines[idx] = _splice_line_utf8(lines[idx], col, col, f', mw_version={quoted}')

    updated = "".join(lines)
    # Validate syntax of patched configure.py.
    ast.parse(updated)
    return updated


def make_configure_patch(
    configure_text: str,
    obj: ConfigureObject,
    new_version: str,
) -> str:
    """Generate a ready-to-apply unified diff against ``configure.py`` (no a/ b/)."""
    updated = apply_configure_mw_version(configure_text, obj, new_version)
    diff_lines = list(
        difflib.unified_diff(
            configure_text.splitlines(keepends=True),
            updated.splitlines(keepends=True),
            fromfile="configure.py",
            tofile="configure.py",
        )
    )
    # Strip trailing tab-timestamp if difflib added any (none when dates omitted).
    return "".join(diff_lines)


# ── compile + objdiff/hexdiff evaluation engine ────────────────────────────


def _resolve_decomp_function(
    rf: FunctionBytes,
    decomp_by_name: Mapping[str, FunctionBytes],
    decomp_fn: Sequence[FunctionBytes],
) -> FunctionBytes | None:
    dm = decomp_by_name.get(rf.name)
    if dm is not None:
        return dm
    cands = _elf_resolve_candidates(list(decomp_fn), rf.name)
    if not cands:
        alias = re.match(r"^@\d+@(.+)$", rf.name)
        if alias:
            cands = _elf_resolve_candidates(list(decomp_fn), alias.group(1))
    if len(cands) == 1:
        return cands[0]
    return None


def _compile_version(
    repo: Path,
    entry: NinjaBuildEntry,
    version: str,
    out_dir: Path,
    timeout: int,
) -> tuple[Path | None, str | None]:
    out_dir.mkdir(parents=True, exist_ok=True)
    cmd, post_cmd = build_compile_command(entry, version, out_dir)
    try:
        proc = subprocess.run(
            cmd,
            cwd=repo,
            capture_output=True,
            text=True,
            check=False,
            timeout=timeout,
        )
    except subprocess.TimeoutExpired:
        return None, f"compile timed out after {timeout}s"

    obj_path = out_dir / f"{Path(entry.src_path).stem}.o"
    if proc.returncode != 0 or not obj_path.is_file():
        err = (proc.stderr or proc.stdout or "").strip()
        first_line = err.splitlines()[0] if err else f"exit code {proc.returncode}"
        return None, first_line[:300]

    if post_cmd is not None:
        p2 = subprocess.run(
            post_cmd,
            cwd=repo,
            capture_output=True,
            text=True,
            check=False,
            timeout=timeout,
        )
        if p2.returncode != 0:
            return None, f"extab clean failed (rc={p2.returncode})"

    return obj_path, None


def _run_batched_objdiff_report(
    project: Project,
    objdiff_header: Mapping[str, Any],
    unit_entry: Mapping[str, Any],
    retail_path: Path,
    compiled_objs: Mapping[str, Path],
    work_dir: Path,
) -> dict[str, Any]:
    """Run ``objdiff-cli report generate`` once for all compiled versions of a unit."""
    proj = dict(objdiff_header)
    proj["custom_make"] = "true"
    units: list[dict[str, Any]] = []
    retail_resolved = str(retail_path.resolve())
    for ver, obj_path in compiled_objs.items():
        e = dict(unit_entry)
        e["name"] = f"{unit_entry['name']}@@{ver}"
        e["target_path"] = retail_resolved
        e["base_path"] = str(obj_path.resolve())
        e.pop("scratch", None)
        units.append(e)
    proj["units"] = units
    (work_dir / "objdiff.json").write_text(json.dumps(proj), encoding="utf-8")
    out_path = work_dir / "report.json"
    cmd = [
        project.objdiff_bin(),
        "report",
        "generate",
        "-p",
        str(work_dir),
        "-o",
        str(out_path),
        "-f",
        "json",
        *project.config.objdiff_report_args,
    ]
    proc = subprocess.run(cmd, cwd=work_dir, capture_output=True, text=True, check=False)
    if proc.returncode != 0 or not out_path.is_file():
        raise RuntimeError(
            f"objdiff report generate failed (rc={proc.returncode}): {proc.stderr[-1000:]}"
        )
    return json.loads(out_path.read_text(encoding="utf-8"))


def evaluate_unit(
    *,
    repo: Path,
    project: Project,
    objdiff_header: Mapping[str, Any],
    target: TargetUnit,
    candidate_versions: Sequence[str],
    targets_rows: Sequence[Mapping[str, Any]],
    work_root: Path,
    compare_lock: threading.Lock,
    timeout: int,
) -> SweepResult:
    """Compile and evaluate *target* across its current version and all alternatives."""
    current_ver = target.ninja_entry.mw_version
    versions_to_try: list[str] = [current_ver]
    for v in candidate_versions:
        if v not in versions_to_try:
            versions_to_try.append(v)

    retail_path = (repo / target.target_path).resolve()
    unit_obj = project.resolve_unit(target.unit_name)

    work_dir = Path(
        tempfile.mkdtemp(prefix=slug_for_object(target.object_name)[:48] + "-", dir=work_root)
    )
    try:
        compiled: dict[str, Path] = {}
        compile_errors: dict[str, str] = {}
        for ver in versions_to_try:
            vdir = work_dir / ver.replace("/", "_")
            obj_path, err = _compile_version(repo, target.ninja_entry, ver, vdir, timeout)
            if obj_path is not None:
                compiled[ver] = obj_path
            else:
                compile_errors[ver] = err or "compile failed"

        report: dict[str, Any] = {}
        if compiled:
            report = _run_batched_objdiff_report(
                project,
                objdiff_header,
                target.objdiff_entry,
                retail_path,
                compiled,
                work_dir,
            )

        report_by_name = {str(u.get("name", "")): u for u in report.get("units", [])}

        with compare_lock:
            retail_fn = list_code_functions(retail_path)
            retail_fn = recover_retail_names(
                retail_fn,
                project.root,
                project.config.region,
                unit_obj.name,
                targets_rows,
            )
            retail_fn_sorted = sorted(retail_fn, key=lambda f: f.value)

        all_evals: dict[str, UnitEval] = {}
        for ver in versions_to_try:
            if ver not in compiled:
                all_evals[ver] = UnitEval(
                    version=ver,
                    compile_ok=False,
                    error=compile_errors.get(ver, "compile failed"),
                    total_functions=len(retail_fn_sorted),
                )
                continue

            decomp_path = compiled[ver]
            synth_name = f"{target.unit_name}@@{ver}"
            decomp_fn = list_code_functions(decomp_path)
            decomp_by_name = {f.name: f for f in decomp_fn}
            decomp_symbol_names = set(decomp_by_name.keys())

            objdiff_fns = (
                parse_report(
                    report,
                    synth_name,
                    decomp_symbols={synth_name: decomp_symbol_names},
                )
                or []
            )
            ru = report_by_name.get(synth_name) or {}
            unit_fuzzy = float((ru.get("measures") or {}).get("fuzzy_match_percent") or 0.0)

            fn_evals: dict[str, FunctionEval] = {}
            matched_count = 0
            bytes_count = 0

            with compare_lock:
                for rf in retail_fn_sorted:
                    dm = _resolve_decomp_function(rf, decomp_by_name, decomp_fn)
                    entry = pair_report_function(
                        objdiff_fns,
                        dm.name if dm is not None else None,
                        rf.name,
                    )
                    pct = entry.percent if entry is not None else None
                    unpaired = bool(entry is not None and entry.unpaired)
                    if dm is None:
                        verdict = combine_verdict(False, pct, unpaired=unpaired)
                        fn_evals[rf.name] = FunctionEval(
                            name=rf.name,
                            present=False,
                            bytes_match=False,
                            objdiff_percent=pct,
                            unpaired=unpaired,
                            full_match=False,
                            mark=verdict.mark if entry is not None else BOTH_FAIL_MARK,
                        )
                        continue
                    try:
                        comp = compare_unit_functions(project, unit_obj, rf, dm)
                        bmatch = bool(comp.match)
                    except Exception:
                        bmatch = False
                    verdict = combine_verdict(bmatch, pct, unpaired=unpaired)
                    if bmatch:
                        bytes_count += 1
                    if verdict.full_match:
                        matched_count += 1
                    fn_evals[rf.name] = FunctionEval(
                        name=rf.name,
                        present=True,
                        bytes_match=bmatch,
                        objdiff_percent=pct,
                        unpaired=unpaired,
                        full_match=verdict.full_match,
                        mark=verdict.mark,
                    )

            all_evals[ver] = UnitEval(
                version=ver,
                compile_ok=True,
                total_functions=len(retail_fn_sorted),
                matched_functions=matched_count,
                bytes_matched=bytes_count,
                unit_fuzzy_percent=unit_fuzzy,
                functions=fn_evals,
            )

        baseline = all_evals[current_ver]
        alternatives = [all_evals[v] for v in versions_to_try if v != current_ver]
        best, gained = select_best_version(baseline, alternatives)
        return SweepResult(
            target=target,
            current_version=current_ver,
            baseline=baseline,
            best=best,
            gained_symbols=tuple(gained),
            all_evals=all_evals,
        )
    finally:
        shutil.rmtree(work_dir, ignore_errors=True)


# ── output writers ─────────────────────────────────────────────────────────


def _per_version_losses(r: SweepResult) -> dict[str, list[str]]:
    """Return ``{alt_version: lost_ok_symbols}`` for versions that lose ✓ or fail compile."""
    out: dict[str, list[str]] = {}
    for ver, ev in sorted(r.all_evals.items()):
        if ver == r.current_version:
            continue
        _, lost_ok, _ = eval_function_diff(r.baseline, ev)
        if not ev.compile_ok:
            out[ver] = ["COMPILE_ERROR", *lost_ok] if lost_ok else ["COMPILE_ERROR"]
        elif lost_ok:
            out[ver] = lost_ok
    return out


def _format_version_losses(losses: Mapping[str, Sequence[str]]) -> str:
    return "; ".join(f"{ver}:{','.join(syms)}" for ver, syms in sorted(losses.items()) if syms)


def write_results_tsv(
    path: Path,
    results: Sequence[SweepResult],
    *,
    include_unchanged: bool = False,
    include_losses: bool = False,
) -> list[SweepResult]:
    """Write ``results.tsv`` and return the rows written (sorted best-first)."""
    losses_by_obj = {r.target.object_name: _per_version_losses(r) for r in results}
    rows = [
        r for r in results
        if include_unchanged
        or r.strictly_improves
        or (include_losses and bool(losses_by_obj.get(r.target.object_name)))
    ]

    def _sort_key(r: SweepResult) -> tuple[Any, ...]:
        if r.best is not None:
            dm = r.best.matched_functions - r.baseline.matched_functions
            df = r.best.unit_fuzzy_percent - r.baseline.unit_fuzzy_percent
            return (0, -dm, -round(df, 6), r.target.object_name)
        has_loss = bool(losses_by_obj.get(r.target.object_name))
        return (1 if has_loss else 2, 0, 0.0, r.target.object_name)

    rows.sort(key=_sort_key)
    path.parent.mkdir(parents=True, exist_ok=True)
    header = "\t".join(
        [
            "object",
            "current_version",
            "best_version",
            "matched_before_after",
            "fuzzy_before_after",
            "lib",
            "delta_matched",
            "delta_fuzzy",
            "gained_symbols",
            "lost_symbols",
            "patch",
        ]
    )
    lines = [header]
    for r in rows:
        b = r.baseline
        best = r.best or b
        dm = best.matched_functions - b.matched_functions
        df = best.unit_fuzzy_percent - b.unit_fuzzy_percent
        matched_str = f"{b.matched_functions}/{b.total_functions}→{best.matched_functions}/{best.total_functions}"
        fuzzy_str = f"{b.unit_fuzzy_percent:.2f}%→{best.unit_fuzzy_percent:.2f}%"
        lost_str = _format_version_losses(losses_by_obj.get(r.target.object_name, {}))
        lines.append(
            "\t".join(
                [
                    r.target.object_name,
                    r.current_version,
                    best.version,
                    matched_str,
                    fuzzy_str,
                    r.target.lib,
                    f"+{dm}" if dm > 0 else str(dm),
                    f"{df:+.2f}%",
                    ",".join(r.gained_symbols),
                    lost_str,
                    str(r.patch_path) if r.patch_path else "",
                ]
            )
        )
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return rows


def write_json_summary(path: Path, results: Sequence[SweepResult], versions: Sequence[str]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    result_rows: list[dict[str, Any]] = []
    for r in results:
        ver_entries: dict[str, Any] = {}
        unit_losses: dict[str, list[str]] = {}
        for ver, ev in r.all_evals.items():
            if ver == r.current_version:
                gained_ok, lost_ok, regressed = [], [], []
            else:
                gained_ok, lost_ok, regressed = eval_function_diff(r.baseline, ev)
                if lost_ok:
                    unit_losses[ver] = lost_ok
            ver_entries[ver] = {
                "compile_ok": ev.compile_ok,
                "error": ev.error,
                "matched": ev.matched_functions,
                "bytes_matched": ev.bytes_matched,
                "total": ev.total_functions,
                "fuzzy": round(ev.unit_fuzzy_percent, 4),
                "gained_symbols": gained_ok,
                "lost_symbols": lost_ok,
                "regressed_symbols": regressed,
                "matched_symbols": (
                    sorted(n for n, f in ev.functions.items() if f.full_match)
                    if ev.compile_ok
                    else []
                ),
            }
        result_rows.append(
            {
                "unit": r.target.unit_name,
                "object": r.target.object_name,
                "lib": r.target.lib,
                "category": r.target.category,
                "current_version": r.current_version,
                "best_version": r.best.version if r.best else r.current_version,
                "strictly_improves": r.strictly_improves,
                "before_matched": r.baseline.matched_functions,
                "after_matched": (r.best or r.baseline).matched_functions,
                "total_functions": r.baseline.total_functions,
                "before_fuzzy": round(r.baseline.unit_fuzzy_percent, 4),
                "after_fuzzy": round((r.best or r.baseline).unit_fuzzy_percent, 4),
                "gained_symbols": list(r.gained_symbols),
                "lost_symbols": unit_losses,
                "patch": str(r.patch_path) if r.patch_path else None,
                "versions": ver_entries,
            }
        )
    payload = {
        "candidate_versions": list(versions),
        "total_scanned": len(results),
        "strictly_improving": sum(1 for r in results if r.strictly_improves),
        "results": result_rows,
    }
    path.write_text(json.dumps(payload, indent=2) + "\n", encoding="utf-8")


# ── CLI ────────────────────────────────────────────────────────────────────


def _split_multi(values: Sequence[str] | None) -> list[str]:
    out: list[str] = []
    for item in values or ():
        for part in item.split(","):
            part = part.strip()
            if part:
                out.append(part)
    return out


def parse_args(argv: Sequence[str] | None = None) -> argparse.Namespace:
    ap = argparse.ArgumentParser(
        description="Sweep candidate MWCC compiler versions across non-100% objects."
    )
    ap.add_argument(
        "--units",
        action="append",
        default=[],
        metavar="GLOB",
        help="filter units by glob (repeatable or comma-separated; matches unit/object/source path)",
    )
    ap.add_argument(
        "--libs",
        action="append",
        default=[],
        metavar="NAME",
        help="filter by library name, helper (criwareLib/nw4rLib/DolphinLib), or category (criware/nw4r/sdk/game/monolib)",
    )
    ap.add_argument(
        "--versions",
        action="append",
        default=[],
        metavar="VER",
        help="explicit compiler versions to test (default: all versions used in configure.py and present under build/compilers/)",
    )
    ap.add_argument(
        "--jobs",
        type=int,
        default=MAX_COMPILE_JOBS,
        help=f"max concurrent compile workers (1..{MAX_COMPILE_JOBS}, default {MAX_COMPILE_JOBS})",
    )
    ap.add_argument(
        "--out",
        type=Path,
        default=DEFAULT_OUT,
        help=f"output TSV path (default: {DEFAULT_OUT})",
    )
    ap.add_argument(
        "--json-out",
        type=Path,
        default=None,
        help="optional full JSON output path (all scanned units and per-version metrics)",
    )
    ap.add_argument(
        "--plans-dir",
        type=Path,
        default=DEFAULT_PLANS_DIR,
        help=f"directory for CV-<slug>.patch files (default: {DEFAULT_PLANS_DIR})",
    )
    ap.add_argument(
        "--no-patches",
        action="store_true",
        help="do not emit CV-<slug>.patch files",
    )
    ap.add_argument(
        "--include-unchanged",
        action="store_true",
        help="include non-improving units in the output TSV",
    )
    ap.add_argument(
        "--skip-matching",
        action="store_true",
        help="skip units already marked Matching/MatchingCodeOnly in configure.py",
    )
    ap.add_argument(
        "--include-matched",
        action="store_true",
        help="also sweep already 100%%-matched units (for library-level compiler regression checks)",
    )
    ap.add_argument(
        "--report",
        type=Path,
        default=None,
        help="path to objdiff report.json (default: build/<region>/report.json)",
    )
    ap.add_argument(
        "--work-root",
        type=Path,
        default=DEFAULT_WORK_ROOT,
        help=f"private scratch directory for trial compiles (default: {DEFAULT_WORK_ROOT})",
    )
    ap.add_argument(
        "--timeout",
        type=int,
        default=120,
        help="per-compile timeout in seconds (default: 120)",
    )
    ap.add_argument(
        "--quiet",
        action="store_true",
        help="suppress per-unit progress output on stderr",
    )
    return ap.parse_args(argv)


def main(argv: Sequence[str] | None = None) -> int:
    args = parse_args(argv)
    if args.jobs < 1 or args.jobs > MAX_COMPILE_JOBS:
        print(
            f"ERROR: --jobs must be between 1 and {MAX_COMPILE_JOBS} (got {args.jobs})",
            file=sys.stderr,
        )
        return 2

    repo = _REPO
    config = load_config(None, repo)
    project = Project(config)

    configure_path = repo / "configure.py"
    configure_text = configure_path.read_text(encoding="utf-8")
    configure_objects, _ = parse_configure_objects(configure_text)

    compilers_dir = repo / "build" / "compilers"
    explicit_versions = _split_multi(args.versions)
    if explicit_versions:
        missing = [
            v for v in explicit_versions if not (compilers_dir / v / "mwcceppc.exe").is_file()
        ]
        if missing:
            print(
                f"ERROR: compiler version(s) not found under {compilers_dir}: {', '.join(missing)}",
                file=sys.stderr,
            )
            return 2
        candidate_versions = explicit_versions
    else:
        candidate_versions = discover_candidate_versions(configure_text, compilers_dir)

    report_path = args.report or (repo / "build" / config.region / "report.json")
    report_data = json.loads(report_path.read_text(encoding="utf-8"))
    objdiff_data = json.loads((repo / "objdiff.json").read_text(encoding="utf-8"))
    objdiff_header = {k: v for k, v in objdiff_data.items() if k != "units"}
    ninja_builds = parse_ninja_builds((repo / "build.ninja").read_text(encoding="utf-8"))

    unit_globs = _split_multi(args.units)
    lib_filters = _split_multi(args.libs)
    targets = select_targets(
        report_data.get("units", []),
        objdiff_data.get("units", []),
        configure_objects,
        ninja_builds,
        unit_globs=unit_globs,
        lib_filters=lib_filters,
        skip_matching=args.skip_matching,
        include_matched=args.include_matched,
    )

    if not args.quiet:
        print(
            f"cvsweep: {len(targets)} target unit(s), {len(candidate_versions)} candidate versions "
            f"({', '.join(candidate_versions)}), jobs={args.jobs}",
            file=sys.stderr,
        )

    # Pre-load linker layout and targets.json once before spawning worker threads.
    load_layout(project.root, config.region)
    targets_json = project.root / "tools" / "coop" / "targets.json"
    targets_rows: list[dict[str, Any]] = (
        json.loads(targets_json.read_text(encoding="utf-8")).get("targets", [])
        if targets_json.is_file()
        else []
    )

    args.work_root.mkdir(parents=True, exist_ok=True)
    run_work_root = Path(tempfile.mkdtemp(prefix=f"run-{os.getpid()}-", dir=args.work_root))
    compare_lock = threading.Lock()
    results: list[SweepResult] = []
    t0 = time.monotonic()

    try:
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
            futs = {
                pool.submit(
                    evaluate_unit,
                    repo=repo,
                    project=project,
                    objdiff_header=objdiff_header,
                    target=t,
                    candidate_versions=candidate_versions,
                    targets_rows=targets_rows,
                    work_root=run_work_root,
                    compare_lock=compare_lock,
                    timeout=args.timeout,
                ): t
                for t in targets
            }
            done = 0
            for fut in concurrent.futures.as_completed(futs):
                res = fut.result()
                results.append(res)
                done += 1
                if not args.quiet:
                    if res.strictly_improves and res.best is not None:
                        b, best = res.baseline, res.best
                        print(
                            f"  [{done}/{len(targets)}] IMPROVED {res.target.object_name}: "
                            f"{res.current_version} -> {best.version} "
                            f"✓ {b.matched_functions}/{b.total_functions}→{best.matched_functions}/{best.total_functions} "
                            f"fuzzy {b.unit_fuzzy_percent:.2f}%→{best.unit_fuzzy_percent:.2f}%",
                            file=sys.stderr,
                            flush=True,
                        )
                    elif done % 25 == 0 or done == len(targets):
                        elapsed = time.monotonic() - t0
                        print(
                            f"  [{done}/{len(targets)}] scanned ({elapsed:.1f}s elapsed)",
                            file=sys.stderr,
                            flush=True,
                        )
    finally:
        shutil.rmtree(run_work_root, ignore_errors=True)

    # Emit one-line configure.py patches for strictly-improving objects.
    final_results: list[SweepResult] = []
    for res in results:
        patch_path: Path | None = None
        if res.strictly_improves and res.best is not None and not args.no_patches:
            if res.target.configure_obj is not None:
                args.plans_dir.mkdir(parents=True, exist_ok=True)
                slug = slug_for_object(res.target.object_name)
                patch_path = args.plans_dir / f"CV-{slug}.patch"
                patch_text = make_configure_patch(
                    configure_text,
                    res.target.configure_obj,
                    res.best.version,
                )
                patch_path.write_text(patch_text, encoding="utf-8")
        final_results.append(
            SweepResult(
                target=res.target,
                current_version=res.current_version,
                baseline=res.baseline,
                best=res.best,
                gained_symbols=res.gained_symbols,
                all_evals=res.all_evals,
                patch_path=patch_path,
            )
        )

    written = write_results_tsv(
        args.out,
        final_results,
        include_unchanged=args.include_unchanged,
        include_losses=args.include_matched,
    )
    if args.json_out is not None:
        write_json_summary(args.json_out, final_results, candidate_versions)

    elapsed = time.monotonic() - t0
    improved = [r for r in final_results if r.strictly_improves]
    print(
        f"cvsweep done in {elapsed:.1f}s: scanned {len(final_results)} unit(s), "
        f"{len(improved)} strictly improved, wrote {len(written)} row(s) to {args.out}",
        file=sys.stderr,
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
