#!/usr/bin/env python3
"""Find TUs whose include closure reaches a header and optionally run hexdiff.

Usage:
  python3 tools/coop/enum_scan/verify_blast.py --header src/kyoshin/CFade.hpp
  python3 tools/coop/enum_scan/verify_blast.py --header src/kyoshin/CFade.hpp --run
"""
from __future__ import annotations

import argparse
import collections
import json
import pathlib
import re
import shlex
import subprocess
import sys
from functools import lru_cache

ROOT = pathlib.Path(__file__).resolve().parents[3]
INCLUDE_RE = re.compile(r'^\s*#\s*include\s*["<]([^">]+)[">]', re.MULTILINE)


def load_compile_commands() -> list[dict]:
    return json.loads((ROOT / "compile_commands.json").read_text())


def include_dirs(entry: dict) -> tuple[str, ...]:
    raw = entry.get("arguments") or shlex.split(entry.get("command", ""))
    args = list(raw)[1:] if raw else []
    base = pathlib.Path(entry["directory"])
    dirs: list[str] = []
    i = 0
    while i < len(args):
        a = args[i]
        if a == "-I" and i + 1 < len(args):
            dirs.append(str((base / args[i + 1]).resolve()))
            i += 2
            continue
        if a.startswith("-I") and len(a) > 2:
            p = a[2:]
            dirs.append(str((base / p).resolve()))
        i += 1
    dirs.append(entry["directory"])
    # Stable unique order; cache keys stay small.
    return tuple(dict.fromkeys(dirs))


_INCLUDE_CACHE: dict[tuple[str, int, int], tuple[str, ...]] = {}


def _parse_includes(path: str) -> tuple[str, ...]:
    p = pathlib.Path(path)
    try:
        st = p.stat()
    except OSError:
        return ()
    key = (path, st.st_mtime_ns, st.st_size)
    cached = _INCLUDE_CACHE.get(key)
    if cached is not None:
        return cached
    try:
        text = p.read_text(errors="ignore")
    except OSError:
        return ()
    # Cheap strip of line comments and block comments to avoid commented includes.
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.DOTALL)
    text = re.sub(r"//[^\n]*", "", text)
    out = tuple(m.group(1) for m in INCLUDE_RE.finditer(text))
    _INCLUDE_CACHE[key] = out
    return out


@lru_cache(maxsize=8192)
def _resolve_include(name: str, including_dir: str, dirs: tuple[str, ...]) -> str | None:
    candidates = [including_dir, *dirs]
    for d in candidates:
        p = pathlib.Path(d) / name
        if p.is_file():
            return str(p.resolve())
    return None


def _closure(path: str, dirs: tuple[str, ...]) -> frozenset[str]:
    out: set[str] = set()
    stack = [path]
    while stack:
        cur = stack.pop()
        if cur in out:
            continue
        out.add(cur)
        for inc in _parse_includes(cur):
            resolved = _resolve_include(inc, str(pathlib.Path(cur).parent), dirs)
            if resolved and resolved not in out:
                stack.append(resolved)
    return frozenset(out)


def target_units_by_source() -> dict[str, list[str]]:
    p = ROOT / "tools" / "coop" / "targets.json"
    if not p.exists():
        return {}
    data = json.loads(p.read_text())
    out: dict[str, list[str]] = collections.defaultdict(list)
    for t in data.get("targets", []):
        src = t.get("source")
        unit = t.get("unit")
        if src and unit and unit not in out[src]:
            out[src].append(unit)
    return out


def units_for_entry(entry: dict, by_source: dict[str, list[str]]) -> list[str]:
    try:
        rel = str(pathlib.Path(entry["file"]).resolve().relative_to(ROOT.resolve()))
    except Exception:
        rel = entry["file"]
    if rel in by_source:
        return by_source[rel]
    p = pathlib.PurePosixPath(rel.replace("\\", "/"))
    parts = p.parts
    if len(parts) >= 2 and parts[0] in ("src", "libs"):
        # src/kyoshin/CFade.cpp -> kyoshin/CFade
        # libs/monolib/src/math/X.cpp -> monolib/src/math/X
        return [str(pathlib.PurePosixPath(*parts[1:]).with_suffix(""))]
    return []


def find_tus(headers: list[str]) -> tuple[list[dict], list[str]]:
    targets = []
    for h in headers:
        p = pathlib.Path(h)
        if not p.is_absolute():
            p = ROOT / p
        if not p.exists():
            raise SystemExit(f"missing header: {h}")
        targets.append(str(p.resolve()))
    entries = load_compile_commands()
    by_source = target_units_by_source()
    found = []
    for e in entries:
        dirs = include_dirs(e)
        closure = _closure(str(pathlib.Path(e["file"]).resolve()), dirs)
        hits = [h for h in targets if h in closure]
        if not hits:
            continue
        found.append({
            "tu": e["file"],
            "units": units_for_entry(e, by_source),
            "headers": hits,
        })
    return found, targets


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--header", action="append", required=True)
    ap.add_argument("--run", action="store_true", help="run hexdiff --all for each affected unit")
    ap.add_argument("--allow-unresolved", action="store_true",
                    help="skip affected TUs whose target unit cannot be resolved")
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    found, targets = find_tus(args.header)
    if args.json:
        print(json.dumps({"headers": targets, "tus": found}, indent=2))
    else:
        print(f"headers: {len(targets)}; affected TUs: {len(found)}")
        for row in found:
            print(f"  {', '.join(row['units']) or '(no unit)':40s} {row['tu']}")
    if not args.run:
        return 0
    hexdiff = ROOT / "tools" / "coop" / "hexdiff.py"
    units = []
    unresolved = []
    for row in found:
        if not row["units"]:
            unresolved.append(row["tu"])
        for u in row["units"]:
            if u not in units:
                units.append(u)
    if unresolved and not args.allow_unresolved:
        print(f"unresolved unit for {len(unresolved)} affected TU(s): "
              f"{unresolved[:5]} (pass --allow-unresolved to skip)", file=sys.stderr)
        return 2
    if not units:
        print("no target units resolved; nothing run", file=sys.stderr)
        return 2
    bad = 0
    for u in units:
        print(f"== hexdiff {u} --all ==", flush=True)
        rc = subprocess.run(
            [sys.executable, str(hexdiff), u, "--all"],
            cwd=ROOT,
        ).returncode
        if rc != 0:
            bad += 1
            print(f"[FAIL] {u} rc={rc}", flush=True)
    print(f"hexdiff: {len(units)} unit(s), {bad} failure(s)")
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
