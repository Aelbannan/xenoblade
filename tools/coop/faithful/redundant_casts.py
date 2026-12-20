"""Remove pointer identity casts (a cast whose operand already has the target pointer type).

Runs clang-tidy's ``readability-redundant-casting`` over translation units from
``compile_commands.json`` and applies only the fixes whose target type is a pointer. Pointer
identity casts almost never change MWCC codegen (one known exception: `*(u32*)&gmGameFlags`
in CHelpManager, where the pun of a differently-declared global affects the load); scalar ones can (a redundant ``(u16)`` on a u16 call
argument changes the emitted masking), so those are reported but never applied.

Usage:
    .venv/bin/python3 tools/coop/faithful/redundant_casts.py [--dry] [--exclude REGEX] PATH...

PATH is a TU (.cpp) or a directory (all TUs under it). Fixes may land in headers the TUs
include; ``--exclude`` (regex on repo-relative paths) keeps files you do not own untouched.
Always verify with hexdiff / the land gate afterwards.

Requires Homebrew LLVM (``/opt/homebrew/opt/llvm/bin/clang-tidy``) or ``CLANG_TIDY`` set.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import yaml

ROOT = Path(os.environ.get("XB_REPO_ROOT", Path(__file__).resolve().parents[3]))
CLANG_TIDY = os.environ.get("CLANG_TIDY", "/opt/homebrew/opt/llvm/bin/clang-tidy")
PROJECT = re.compile(r"^(src/|include/|libs/monolib/)")
SIMPLE = r"&?[A-Za-z_][A-Za-z0-9_]*(?:(?:\.|->)[A-Za-z_][A-Za-z0-9_]*|\[[^\[\]()]*\])*"
# Parentheses clang-tidy leaves behind when it drops the cast but keeps the operand's parens.
PAREN_FIXES = [
    (re.compile(r"(?<=[(,])( ?)\((" + SIMPLE + r")\)(?=\s*[,)])"), r"\1\2"),
    (re.compile(r"(?<== )\((" + SIMPLE + r")\)(?=;)"), r"\1"),
    (re.compile(r"(?<=return )\((" + SIMPLE + r")\)(?=;)"), r"\1"),
    (re.compile(r"(?<![A-Za-z0-9_\]])\(([A-Za-z_][A-Za-z0-9_]*(?:(?:\.|->)[A-Za-z_][A-Za-z0-9_]*)*)\)(?=->)"), r"\1"),
    # `*(T*)&x` with x already a T leaves `*(&x)`
    (re.compile(r"\*\(&([A-Za-z_][A-Za-z0-9_]*(?:(?:\.|->)[A-Za-z_][A-Za-z0-9_]*)*)\)"), r"\1"),
]


def tus_for(paths: list[str]) -> list[str]:
    db = json.loads((ROOT / "compile_commands.json").read_text())
    files = [e["file"] for e in db if e["file"].endswith((".cpp", ".cp"))]
    wanted = [str((ROOT / p).resolve()) for p in paths]
    return [f for f in files if any(f == w or f.startswith(w.rstrip("/") + "/") for w in wanted)]


def run_tidy(tu: str, outdir: str) -> str:
    y = os.path.join(outdir, hashlib.md5(tu.encode()).hexdigest()[:12] + ".yaml")
    subprocess.run(
        [CLANG_TIDY, "-p", str(ROOT), "--checks=-*,readability-redundant-casting",
         f"--extra-arg=-I{ROOT}", "--extra-arg=-Wno-everything", f"--export-fixes={y}", tu],
        cwd=ROOT, capture_output=True, text=True,
    )
    return y


def collect(yamls: list[str], exclude: re.Pattern | None, scalar_too: bool = False):
    edits: dict[str, set] = {}
    scalar = 0
    for y in yamls:
        if not os.path.exists(y):
            continue
        d = yaml.safe_load(open(y)) or {}
        for diag in d.get("Diagnostics", []):
            m = diag["DiagnosticMessage"]
            t = re.search(r"same type '([^']*)'", m["Message"])
            if not t:
                continue
            if not t.group(1).rstrip().endswith("*"):
                scalar += 1
                if not scalar_too or t.group(1) == "T":
                    continue
            reps = []
            for rep in m.get("Replacements", []):
                rel = os.path.relpath(os.path.join(ROOT, rep["FilePath"]), ROOT)
                if not PROJECT.match(rel) or rel.endswith(".ctx.c"):
                    break
                if exclude and exclude.search(rel):
                    break
                reps.append((rel, rep["Offset"], rep["Length"], rep["ReplacementText"]))
            else:
                if reps:
                    # one diagnostic = one cast; keep its replacements together
                    edits.setdefault(reps[0][0], set()).add(tuple((o, l, t) for _, o, l, t in reps))
    return edits, scalar


def apply(edits, dry: bool) -> int:
    total = 0
    for rel, groups in sorted(edits.items()):
        path = ROOT / rel
        data = path.read_bytes()
        # drop any cast whose span overlaps another one (nested casts): fix those by hand
        spans = sorted(((min(o for o, _, _ in g), max(o + l for o, l, _ in g), g) for g in groups))
        keep = []
        for i, (a, b, g) in enumerate(spans):
            if any(not (b <= a2 or b2 <= a) for j, (a2, b2, _) in enumerate(spans) if j != i):
                continue
            keep.append(g)
        reps = sorted((r for g in keep for r in g), reverse=True)
        for o, l, t in reps:
            data = data[:o] + t.encode() + data[o + l:]
        if not reps:
            continue
        total += len(keep)
        print(f"{len(keep):5d} {rel}")
        if dry:
            continue
        old = path.read_bytes().decode("utf-8", "surrogateescape").split("\n")
        new = data.decode("utf-8", "surrogateescape").split("\n")
        if len(old) == len(new):
            new = [_tidy(n) if n != o else n for o, n in zip(old, new)]
        path.write_bytes("\n".join(new).encode("utf-8", "surrogateescape"))
    return total


def _tidy(line: str) -> str:
    for pat, rep in PAREN_FIXES:
        line = pat.sub(rep, line)
    return line


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--dry", action="store_true")
    ap.add_argument("--exclude", help="regex on repo-relative paths never to edit")
    ap.add_argument("--scalar", action="store_true",
                    help="also remove scalar identity casts (can change codegen: gate per file and revert losers)")
    ap.add_argument("-j", type=int, default=10)
    a = ap.parse_args()
    tus = tus_for(a.paths)
    if not tus:
        print("no TUs matched", file=sys.stderr)
        return 1
    with tempfile.TemporaryDirectory() as td:
        with ThreadPoolExecutor(a.j) as ex:
            yamls = list(ex.map(lambda tu: run_tidy(tu, td), tus))
        edits, scalar = collect(yamls, re.compile(a.exclude) if a.exclude else None, a.scalar)
        total = apply(edits, a.dry)
    print(f"{'would remove' if a.dry else 'removed'} {total} pointer identity cast(s) in {len(tus)} TU(s); "
          f"{scalar} scalar identity cast(s) left alone")
    return 0


if __name__ == "__main__":
    sys.exit(main())
