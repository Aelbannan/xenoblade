#!/usr/bin/env python3
"""Was a retail function compiled with MWCC's IR optimizer (IRO) on or off?

Compiles a unit three times into a private directory: with the project's
compiler, and with two local copies of it that have the IRO forced on and
forced off. Each function is then compared with retail. How to read the
result: docs/iro_forced_compilers.md.

  # every open function of one unit (-s PREFIX: one function, matched or not)
  .venv/bin/python3 tools/coop/iro_forced.py unit monolib/src/effect/code_804CC2B8

  # all open functions of the units below these paths; only disagreements are listed
  nice -n 15 .venv/bin/python3 tools/coop/iro_forced.py scan kyoshin monolib -j 3

The patched compilers are made on first use in build/iro_forced/ (gitignored)
and must never be committed. Diagnostic only: verify every source change with
hexdiff.
"""
from __future__ import annotations

import argparse
import difflib
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from tools.coop import probe, variants  # noqa: E402

REPO = probe.REPO
CACHE = REPO / "build" / "iro_forced"

# First bytes of the per-function check that decides whether the IRO runs:
# push ebx; push esi; sub esp,0x134; mov esi,[esp+0x140]. It occurs exactly
# once in every Wii and GC/3.0 mwcceppc.exe we have.
GATE = bytes.fromhex("535681ec340100008bb42440010000")
FORCED = {"on": bytes.fromhex("b001c3"),    # mov al,1; ret
          "off": bytes.fromhex("30c0c3")}   # xor al,al; ret


def patched(image: bytes, mode: str) -> bytes:
    if image.count(GATE) != 1:
        raise ValueError(f"IRO check found {image.count(GATE)} times, need 1: unsupported compiler")
    at = image.index(GATE)
    return image[:at] + FORCED[mode] + image[at + len(FORCED[mode]):]


def forced_compiler(exe: str, mode: str) -> str:
    """Path of the forced copy of *exe* (repo-relative path), made on first use."""
    src = REPO / exe
    dst = CACHE / mode / src.parent.parent.name / src.parent.name / src.name
    want = patched(src.read_bytes(), mode)
    if not dst.is_file() or dst.read_bytes() != want:
        # The compiler loads its licence DLL from its own directory.
        dst.parent.mkdir(parents=True, exist_ok=True)
        for f in src.parent.glob("*.dll"):
            shutil.copy2(f, dst.parent / f.name)
        tmp = dst.with_suffix(".tmp")
        tmp.write_bytes(want)
        tmp.chmod(0o755)
        tmp.replace(dst)
    return str(dst)


def compile_commands(units: list[dict]) -> dict[str, list[str]]:
    """{base_path: MWCC argv} from one read-only ninja query."""
    paths = [u["base_path"] for u in units]
    p = subprocess.run([str(REPO / "ninja"), "-t", "commands", *paths], cwd=REPO, capture_output=True, text=True)
    if p.returncode:
        raise SystemExit(f"iro_forced: ninja -t commands failed: {p.stderr.strip()}")
    by_out = {}
    for line in p.stdout.splitlines():
        argv = shlex.split(line.split(" && ")[0])
        if any("mwcceppc" in a for a in argv) and "-c" in argv:
            src = Path(argv[argv.index("-c") + 1])
            by_out[str(Path(argv[argv.index("-o") + 1]) / (src.stem + ".o"))] = argv
    return {b: by_out[b] for b in paths if b in by_out}


def compile_as(argv: list[str], mode: str, out: Path) -> Path:
    argv = list(argv)
    if mode != "own":
        i = next(i for i, a in enumerate(argv) if "mwcceppc" in a)
        argv[i] = forced_compiler(argv[i], mode)
    out.mkdir(parents=True, exist_ok=True)
    argv[argv.index("-o") + 1] = str(out)
    if "-MMD" in argv:
        argv.remove("-MMD")
    p = subprocess.run(argv, cwd=REPO, capture_output=True, text=True, errors="replace")
    if p.returncode:
        raise RuntimeError((p.stdout + p.stderr).strip()[-600:])
    return out / (Path(argv[argv.index("-c") + 1]).stem + ".o")


_REG = re.compile(r"\b(r|f|cr)\d+\b")


def shape(fn) -> list[str]:
    """Instructions without register numbers, stack offsets and branch targets."""
    from tools.coop.hexdiff import disasm_one
    out = []
    for w, kind in variants.tokens(fn)[0]:
        t = _REG.sub(r"\1", disasm_one(w, 0))
        out.append(re.sub(r"-?\w+\(sp\)", "(sp)", t) + (f" {kind}" if kind else ""))
    return out


def gap(a: list[str], b: list[str]) -> int:
    ops = difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()
    return sum(max(i2 - i1, j2 - j1) for tag, i1, i2, j1, j2 in ops if tag != "equal")


@dataclass
class Row:
    unit: str
    name: str
    size: int                 # instructions
    dist: dict[str, int]      # own/on/off: variants.distance to retail
    shape: dict[str, int]     # on/off: distance of the shapes
    ours: str                 # on, off, same (the IRO changes nothing), mixed
    retail: str               # on, off, ? (no clear difference)

    @property
    def disagree(self) -> bool:
        return self.retail != "?" and self.ours in ("on", "off") and self.ours != self.retail


def nearer(on: int, off: int) -> str:
    """The nearer build, if it matches or is nearer by 3 instructions and by a fifth."""
    lo, hi = min(on, off), max(on, off)
    if lo == hi or (lo and (hi - lo < 3 or lo > 0.8 * hi)):
        return "?"
    return "on" if on < off else "off"


def judge(shapes: dict[str, int], exact: dict[str, int]) -> str:
    """Retail's state. An exact match decides, then the shape, then the exact distance."""
    if 0 in (exact["on"], exact["off"]):
        return nearer(exact["on"], exact["off"])
    if min(shapes.values()) == 0 and max(shapes.values()) < 3:
        return nearer(exact["on"], exact["off"])
    state = nearer(shapes["on"], shapes["off"])
    return state if state != "?" else nearer(exact["on"], exact["off"])


def measure(unit: dict, argv: list[str], prefix: str | None = None) -> list[Row]:
    with tempfile.TemporaryDirectory(prefix="iro_forced_") as d:
        objs = {m: {f.name: f for f in variants.list_code_functions(compile_as(argv, m, Path(d) / m))}
                for m in ("own", "on", "off")}
    rows = []
    for r in variants.list_code_functions(REPO / unit["target_path"]):
        fns = {m: o.get(r.name) for m, o in objs.items()}
        if None in fns.values() or (prefix is not None and not r.name.startswith(prefix)):
            continue
        dist = {m: variants.distance(r, f) for m, f in fns.items()}
        if prefix is None and dist["own"] == 0:
            continue
        code = {m: variants.tokens(f) for m, f in fns.items()}
        ours = ("same" if code["on"] == code["off"] == code["own"] else "on" if code["own"] == code["on"]
                else "off" if code["own"] == code["off"] else "mixed")
        want = shape(r)
        sh = {m: gap(want, shape(fns[m])) for m in ("on", "off")}
        rows.append(Row(unit["name"].removeprefix("main/"), r.name, len(r.code) // 4, dist, sh, ours,
                        judge(sh, dist)))
    return rows


def show(r: Row) -> str:
    return (f"  {'!!' if r.disagree else '  '} ours={r.ours:5} retail={r.retail:3} shape on/off {r.shape['on']:4}/{r.shape['off']:<4} "
            f"exact own/on/off {r.dist['own']}/{r.dist['on']}/{r.dist['off']} of {r.size}  {r.name}")


def cmd_unit(a) -> int:
    unit = probe._resolve_unit(a.unit)
    cmds = compile_commands([unit])
    if unit["base_path"] not in cmds:
        raise SystemExit(f"iro_forced: no MWCC compile for {a.unit}")
    for r in measure(unit, cmds[unit["base_path"]], a.symbol):
        print(show(r))
    return 0


def cmd_scan(a) -> int:
    import json
    units = []
    for u in json.loads((REPO / "objdiff.json").read_text())["units"]:
        meta = u.get("metadata") or {}
        if (not meta.get("complete") and u.get("base_path") and u.get("target_path")
                and any(u["name"].startswith(f"main/{p.rstrip('/')}/") for p in a.paths)):
            units.append(u)
    cmds = compile_commands(units)

    def one(u: dict):
        try:
            return u, measure(u, cmds[u["base_path"]]), None
        except (KeyError, RuntimeError, ValueError) as e:
            return u, [], f"{type(e).__name__}: {e}"

    total = clear = bad = 0
    with ThreadPoolExecutor(a.jobs) as pool:
        for u, rows, err in pool.map(one, units):
            total += len(rows)
            clear += sum(r.retail != "?" for r in rows)
            bad += sum(r.disagree for r in rows)
            shown = rows if a.all else [r for r in rows if r.disagree]
            if err or shown:
                print(u["name"].removeprefix("main/") + (f"  FAILED {err}" if err else ""), flush=True)
            for r in shown:
                print(show(r), flush=True)
    print(f"{len(units)} unit(s), {total} open function(s): {clear} with a clear retail state, {bad} disagree")
    return 0


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("unit", help="one unit")
    p.add_argument("unit")
    p.add_argument("-s", "--symbol", help="symbol prefix; also shows matched functions")
    p.set_defaults(run=cmd_unit)
    p = sub.add_parser("scan", help="open functions of many units")
    p.add_argument("paths", nargs="+", help="unit name prefixes, e.g. kyoshin monolib/src/scn")
    p.add_argument("-j", "--jobs", type=int, default=3)
    p.add_argument("--all", action="store_true", help="list every open function, not only disagreements")
    p.set_defaults(run=cmd_scan)
    a = ap.parse_args(argv)
    return a.run(a)


if __name__ == "__main__":
    raise SystemExit(main())
