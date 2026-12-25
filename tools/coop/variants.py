#!/usr/bin/env python3
"""Compile many source variants of a unit and rank them by distance to retail.

Nothing in the tree is touched and no build lock is taken. Variants are described
in a small text file. Each ``%% replace`` starts one axis: the text to replace
(it must occur exactly once in the file) followed by its alternatives. The
unchanged text always takes part as ``base``, and axes are combined:

    %% replace
        return na->id == nb->id;
    %% with swapped
        return nb->id == na->id;
    %% with getter
        return na->getId() == nb->getId();
    %% file libs/monolib/src/scn/CFoo.hpp
    %% replace
        u32 getId() const { return id; }
    %% with ref
        const u32& getId() const { return id; }

``%% file PATH`` switches to another file (a header, say) for the axes after it;
without it they edit the unit's own source. An empty ``%% with NAME`` deletes the text.

    .venv/bin/python3 tools/coop/variants.py monolib/src/scn/CFoo -s isSame__4CFooFv v.txt
    ... --diff            also show what still differs in the best variant
    ... --patch NAME      print that variant as a unified diff (NAME as listed, e.g. swapped+ref)

Columns: ``diff`` is the number of instructions that differ after alignment
(summed over the -s symbols, 0 = same code), ``unit`` is how many functions of the
unit have retail's code. The best variant is then checked with hexdiff, whose mark
decides: ``diff 0`` does not prove relocation targets. A match is evidence, not a
reason: use a variant only if it is source a person would have written.
Set XB_REPO_ROOT to work on another checkout.
"""
from __future__ import annotations

import argparse
import difflib
import itertools
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

TOOLS = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(TOOLS))

from tools.coop import probe  # noqa: E402
from tools.coop.lib.full_match import _FIELDS  # noqa: E402
from tools.ppc_equivalence.elf_symbols import FunctionBytes, list_code_functions  # noqa: E402

REPO = probe.REPO  # follows XB_REPO_ROOT
BASE = "base"


@dataclass
class Axis:
    file: str
    old: str
    options: list[tuple[str, str]] = field(default_factory=list)  # (name, new text)


def parse_spec(text: str, default_file: str) -> list[Axis]:
    axes: list[Axis] = []
    cur, buf, sink = default_file, [], None

    def flush() -> None:
        if sink is None:
            if "".join(buf).strip():
                raise SystemExit("variants: text before the first '%% replace'")
        elif sink[0] == "old":
            axes[-1].old = "".join(buf)
        else:
            axes[-1].options.append((sink[1], "".join(buf)))
        buf.clear()

    for n, line in enumerate(text.splitlines(keepends=True), 1):
        if not line.startswith("%%"):
            buf.append(line)
            continue
        flush()
        word, _, arg = line[2:].strip().partition(" ")
        arg = arg.strip()
        if word == "file" and arg:
            cur, sink = arg, None
        elif word == "replace" and not arg:
            axes.append(Axis(cur, ""))
            sink = ("old", "")
        elif word == "with" and arg and sink is not None:
            if arg == BASE or "+" in arg or arg in [o for a in axes for o, _ in a.options]:
                raise SystemExit(f"variants: line {n}: bad or repeated variant name {arg!r}")
            sink = ("with", arg)
        else:
            raise SystemExit(f"variants: line {n}: expected '%% file PATH', '%% replace' or '%% with NAME'")
    flush()
    for a in axes:
        if not a.old.strip():
            raise SystemExit("variants: empty '%% replace' text")
        if not a.options:
            raise SystemExit(f"variants: no '%% with' for: {a.old.strip().splitlines()[0]}")
    if not axes:
        raise SystemExit("variants: no '%% replace' in the file")
    return axes


def combine(axes: list[Axis], texts: dict[str, str]) -> list[tuple[str, dict[str, str]]]:
    """[(name, {file: new text})], base first. Texts are replaced in the original, so axes never see each other."""
    spans: list[tuple[int, int]] = []
    for a in axes:
        count = texts[a.file].count(a.old)
        if count != 1:
            raise SystemExit(f"variants: text occurs {count} times in {a.file}, need 1: {a.old.strip().splitlines()[0]}")
        start = texts[a.file].index(a.old)
        spans.append((start, start + len(a.old)))
    for (i, a), (j, b) in itertools.combinations(enumerate(axes), 2):
        if a.file == b.file and spans[i][0] < spans[j][1] and spans[j][0] < spans[i][1]:
            raise SystemExit(f"variants: two '%% replace' texts overlap in {a.file}")
    out = []
    for pick in itertools.product(*[[(BASE, None), *a.options] for a in axes]):
        name = "+".join(n for n, _ in pick if n != BASE) or BASE
        edits: dict[str, list[tuple[int, int, str]]] = {}
        for a, span, (_n, new) in zip(axes, spans, pick):
            if new is not None:
                edits.setdefault(a.file, []).append((*span, new))
        files = {}
        for f, es in edits.items():
            t = texts[f]
            for s, e, new in sorted(es, reverse=True):
                t = t[:s] + new + t[e:]
            files[f] = t
        out.append((name, files))
    return out


def tokens(fn: FunctionBytes) -> tuple[list[tuple], bytes]:
    """(alignment tokens, code with relocated fields masked). Branch distances are
    left out of the tokens: they change whenever something is inserted."""
    code, kinds = bytearray(fn.code), {}
    for r in fn.relocations:
        width, mask = _FIELDS.get(r.relocation_type, (0, 0))
        if width and 0 <= r.offset <= len(code) - width:
            v = int.from_bytes(code[r.offset:r.offset + width], "big") & ~mask
            code[r.offset:r.offset + width] = v.to_bytes(width, "big")
            kinds[r.offset & ~3] = r.relocation_type
    toks = []
    for o in range(0, len(code) - 3, 4):
        w = int.from_bytes(code[o:o + 4], "big")
        if o not in kinds and w >> 26 == 18:
            w &= ~0x03FFFFFC
        elif o not in kinds and w >> 26 == 16:
            w &= ~0xFFFC
        toks.append((w, kinds.get(o)))
    return toks, bytes(code)


def distance(retail: FunctionBytes, ours: FunctionBytes | None) -> int:
    if ours is None:
        return len(retail.code) // 4
    (a, ca), (b, cb) = tokens(retail), tokens(ours)
    if ca == cb and a == b:
        return 0
    ops = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
    return max(1, sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in ops if tag != "equal"))


def build_overlay(dst: Path, repo: Path, files: dict[str, str]) -> Path:
    """A tree that looks like *repo* but holds *files*: symlinks everywhere else.

    Needed for headers. MWCC looks for a quoted include in the working directory
    before any -i path, so an extra include directory cannot shadow
    ``#include "libs/.../X.hpp"``.
    """
    def fill(rel: Path) -> None:
        real = dst / rel
        real.mkdir(exist_ok=True)
        for e in (repo / rel).iterdir():
            link = real / e.name
            if not link.exists() and not link.is_symlink():
                link.symlink_to(e)

    fill(Path("."))
    for f in files:
        parts = Path(f).parts
        for k in range(1, len(parts)):
            d = dst / Path(*parts[:k])
            if d.is_symlink():
                d.unlink()
                fill(Path(*parts[:k]))
        target = dst / f
        if target.is_symlink():
            target.unlink()
        target.write_bytes(files[f].encode("utf-8", "surrogateescape"))
    return dst


def first_error(text: str) -> str:
    """The compiler's first error with its source line; warnings come before it in the output."""
    lines = [l.strip("# \t\r") for l in text.splitlines()]
    at = next((i for i, l in enumerate(lines) if l.startswith("Error:")), None)
    if at is None:
        return next((l for l in lines if l), "no object")[:110]
    message = next((l for l in lines[at:] if l.strip("Error:^ ")), "error").removeprefix("Error:").strip()
    source = next((l for l in reversed(lines[:at]) if re.match(r"\d+:", l)), "")
    return f"{message} | {source}"[:160]


def compile_variant(argv: list[str], files: dict[str, str], work: Path, repo: Path = REPO) -> tuple[Path | None, str]:
    work.mkdir(parents=True)
    out = work / "out"
    out.mkdir()
    cwd = build_overlay(work / "tree", repo, files) if files else repo
    cmd = list(argv)
    cmd[cmd.index("-o") + 1] = str(out)
    # A relative "..." include must resolve inside the overlay; absolute repo paths (the .mch) stay as they are.
    p = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, errors="replace", check=False)
    obj = out / (Path(cmd[cmd.index("-c") + 1]).stem + ".o")
    if p.returncode or not obj.is_file():
        return None, first_error(p.stdout + p.stderr)
    return obj, ""


def precompiled_headers(deps: list[str], repo: Path) -> dict[str, list[str]]:
    """{.mch path: repo-relative headers inside it} for the .mch files among *deps*."""
    out = {}
    for d in deps:
        if d.endswith(".mch"):
            out[d] = [_rel(x, repo) for x in ninja_deps(d, repo)]
    return out


def refuse_precompiled(files, base_path: str) -> None:
    """Stop if one of *files* reaches the unit through a precompiled header: its variant would be ignored."""
    for mch, inside in precompiled_headers(ninja_deps(base_path), REPO).items():
        hit = sorted(set(files) & set(inside))
        if hit:
            raise SystemExit(f"variants: {', '.join(hit)} is compiled into {Path(mch).name}, so a variant of it would "
                             "be ignored. Edit it in a worktree and use precheck.py instead.")


def ninja_deps(target: str, repo: Path = REPO) -> list[str]:
    exe = repo / "ninja"
    p = subprocess.run([str(exe) if exe.is_file() else "ninja", "-t", "deps", target], cwd=repo,
                       capture_output=True, text=True, check=False)
    return [l.strip() for l in p.stdout.splitlines()[1:] if l.startswith("    ")]


def _rel(path: str, repo: Path) -> str:
    p = Path(path)
    return str(p.relative_to(repo)) if p.is_absolute() and p.is_relative_to(repo) else path


def format_diff(retail: FunctionBytes, ours: FunctionBytes) -> str:
    from tools.coop.hexdiff import disasm_one
    a, b = tokens(retail)[0], tokens(ours)[0]

    def text(fn: FunctionBytes, i: int) -> str:
        return disasm_one(int.from_bytes(fn.code[4 * i:4 * i + 4], "big"), 4 * i)

    out = [f"{retail.name}   (- retail, + ours)"]
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
        if tag == "equal":
            continue
        out.append(f"  @ retail +0x{4 * i1:x}")
        out += [f"  - {text(retail, i)}" for i in range(i1, i2)]
        out += [f"  + {text(ours, j)}" for j in range(j1, j2)]
    if len(out) == 1:
        out.append("  only branch distances differ")
    return "\n".join(out)


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("unit", help="objdiff unit (kyoshin/menu/CMenuX) or source path")
    ap.add_argument("spec", type=Path, help="variant file ('-' for stdin)")
    ap.add_argument("-s", "--symbol", action="append", required=True, help="retail symbol to rank by (repeatable)")
    ap.add_argument("-j", "--jobs", type=int, default=4)
    ap.add_argument("--max", type=int, default=200, help="refuse more combinations than this (default 200)")
    ap.add_argument("--top", type=int, default=20, help="rows to print (default 20)")
    ap.add_argument("--diff", action="store_true", help="show the remaining differences of the best variant")
    ap.add_argument("--patch", metavar="NAME", help="print this variant as a unified diff and stop")
    a = ap.parse_args(argv)

    unit = probe._resolve_unit(a.unit)
    cmd = probe._compile_command(unit["base_path"])
    source = cmd[cmd.index("-c") + 1]
    axes = parse_spec(sys.stdin.read() if str(a.spec) == "-" else a.spec.read_text(), source)
    texts = {}
    for f in {x.file for x in axes}:
        if not (REPO / f).is_file():
            raise SystemExit(f"variants: no such file: {f}")
        texts[f] = (REPO / f).read_bytes().decode("utf-8", "surrogateescape")
    todo = combine(axes, texts)

    if a.patch:
        files = dict(todo).get(a.patch)
        if files is None:
            raise SystemExit(f"variants: no variant named {a.patch!r}")
        for f, new in files.items():
            sys.stdout.writelines(difflib.unified_diff(texts[f].splitlines(True), new.splitlines(True), f"a/{f}", f"b/{f}"))
        return 0
    if len(todo) > a.max:
        raise SystemExit(f"variants: {len(todo)} combinations (limit {a.max}); drop an axis or pass --max")
    refuse_precompiled(texts, unit["base_path"])

    retail = {f.name: f for f in list_code_functions(REPO / unit["target_path"])}
    missing = [s for s in a.symbol if s not in retail]
    if missing:
        raise SystemExit(f"variants: not a retail symbol of {unit['name']}: {', '.join(missing)}")

    probe.PROBE_ROOT.mkdir(parents=True, exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="variants-", dir=probe.PROBE_ROOT))
    try:
        def one(item):
            (idx, (name, files)) = item
            obj, err = compile_variant(cmd, files, work / str(idx))
            if obj is None:
                return name, None, 0, None, err
            fns = {f.name: f for f in list_code_functions(obj)}
            same = sum(distance(r, fns.get(n)) == 0 for n, r in retail.items())
            return name, sum(distance(retail[s], fns.get(s)) for s in a.symbol), same, obj, ""

        with ThreadPoolExecutor(max_workers=max(1, a.jobs)) as ex:
            rows = list(ex.map(one, enumerate(todo)))
        base = rows[0]
        if base[1] is None:
            raise SystemExit(f"variants: the unchanged source does not compile: {base[4]}")
        ok = sorted((r for r in rows if r[1] is not None), key=lambda r: (r[1], -r[2]))
        print(f"{'diff':>5} {'unit':>9}  variant")
        shown = ok[:a.top] + ([base] if base not in ok[:a.top] else [])
        for name, d, same, _o, _e in shown:
            note = f"   ({same - base[2]:+d} functions)" if same != base[2] else ""
            print(f"{d:>5} {same:>5}/{len(retail)}  {name}{note}")
        if len(ok) > a.top:
            print(f"      ... {len(ok) - a.top} more")
        for name, d, _s, _o, err in rows:
            if d is None:
                print(f"  ERR            {name}: {err}")
        best = ok[0]
        fns = {f.name: f for f in list_code_functions(best[3])}
        if a.diff:
            for s in a.symbol:
                if s in fns and distance(retail[s], fns[s]):
                    print("\n" + format_diff(retail[s], fns[s]))
        print(f"\nhexdiff for {best[0]}:")
        sys.stdout.flush()
        for s in a.symbol:
            p = subprocess.run([sys.executable, str(TOOLS / "tools/coop/hexdiff.py"), unit["name"], "--decomp-obj",
                                str(best[3]), "-s", s, "--brief"], cwd=REPO, capture_output=True, text=True, check=False)
            lines = [l for l in p.stdout.splitlines() if l.strip() and not l.startswith("baseline:")]
            print("  " + (lines[0] if lines else p.stderr.strip()[-200:]))
        return 0
    finally:
        shutil.rmtree(work, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
