#!/usr/bin/env python3
"""Check a worktree the way the land gate will, before handing over a patch.

An edit to a shared header can break units nobody was looking at. This builds the
worktree, measures every unit whose object changed and compares the result with the
same worktree before the edit, using the land gate's own code. It also runs the
text-order, jump-table and vtable-slot gates. It never writes to the ledger.

    .venv/bin/python3 tools/coop/precheck.py baseline      # once, before editing
    .venv/bin/python3 tools/coop/precheck.py list          # units the current edits can reach (no build)
    .venv/bin/python3 tools/coop/precheck.py               # build, measure, compare
    ... --rename old=new ...  --allow "UNIT kind:KEY N -- reason"      # as for land check

``baseline`` refuses a tree with edited sources: its result would hide what the edits
broke. It reuses the last baseline of any worktree for units that are built and measured the same way.
Builds take turns with all other worktrees (/tmp/xb/full-build.lock).

Exit status: 0 PASS, 1 REJECT, 2 cannot check. PASS is not a landing: the lander still runs the gate.
"""
from __future__ import annotations

import argparse
import contextlib
import fcntl
import hashlib
import json
import os
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT))

from tools.coop.land import compare as cmp, ledger, runner, snapshot  # noqa: E402

FULL_BUILD_LOCK = Path("/tmp/xb/full-build.lock")
MEASURE_LOCK = FULL_BUILD_LOCK.with_name("measure.lock")
SEED = Path("/tmp/xb/precheck-seed.json")
BASELINE = ROOT / "build" / "precheck_baseline.json"
GATES = ("text-order-gate", "jump-table-gate", "vtable-slot-gate")
# Not compiled into one unit: they can change how any unit is built, split or paired.
GLOBAL_INPUTS = ("configure.py", "config/")


def git(*args: str) -> str:
    return subprocess.run(["git", *args], cwd=ROOT, capture_output=True, text=True, check=True).stdout


def edited_files() -> list[str]:
    """Gated files that differ from HEAD, new files included."""
    names = git("diff", "--name-only", "HEAD").splitlines() + \
        git("ls-files", "--others", "--exclude-standard").splitlines()
    return sorted(n for n in set(names) if ledger.is_gated(n))


def parse_deps(text: str, root: Path = ROOT) -> dict[str, set[str]]:
    """``ninja -t deps`` output -> {target: files}, both relative to *root*."""
    prefix = str(root) + "/"
    out: dict[str, set[str]] = {}
    cur: set[str] = set()
    for line in text.splitlines():
        if line.startswith("    "):
            cur.add(line.strip().removeprefix(prefix))
        elif ": #deps" in line:
            cur = out.setdefault(line.split(": #deps")[0].removeprefix(prefix), set())
    return out


def reached(files: set[str], deps: dict[str, set[str]]) -> set[str]:
    """Targets that depend on *files*, also through another target (a precompiled header)."""
    hit: set[str] = set()
    front = set(files)
    while front:
        new = {t for t, ds in deps.items() if t not in hit and ds & front}
        hit |= new
        front = new
    return hit


def cmd_list(_a) -> int:
    files = edited_files()
    if not files:
        print("no edited source files")
        return 0
    text = subprocess.run([str(ROOT / "ninja"), "-t", "deps"], cwd=ROOT, capture_output=True, text=True).stdout
    deps = parse_deps(text)
    if not deps:
        print("no dependency data: build this worktree first", file=sys.stderr)
        return 2
    objs = json.loads((ROOT / "objdiff.json").read_text())["units"]
    by_obj = {u["base_path"].removeprefix(str(ROOT) + "/"): u["name"].removeprefix("main/")
              for u in objs if u.get("base_path")}
    total: set[str] = set()
    for f in files:
        if f.startswith(GLOBAL_INPUTS):
            print(f"{f}: any unit")
            continue
        names = {by_obj[t] for t in reached({f}, deps) if t in by_obj}
        total |= names
        print(f"{f}: {len(names)} unit(s)" + ("" if names else " (new file, or not included by any built unit)"))
    print(f"\n{len(total)} unit(s) in all:")
    for n in sorted(total):
        print(f"  {n}")
    return 0


def main_tree() -> Path:
    return Path(git("rev-parse", "--path-format=absolute", "--git-common-dir").strip()).parent


def measured_with(root: Path = ROOT, region: str = "us") -> dict:
    """What a unit's result depends on besides its objects: ``shared`` (tools, layout and
    project settings, for all units) and ``units`` (its own objdiff.json entry)."""
    # Paths into the tree are the only difference another checkout may have.
    doc = json.loads((root / "objdiff.json").read_text().replace(str(root) + "/", ""))
    units = {u["name"]: hashlib.sha1(json.dumps(u, sort_keys=True).encode()).hexdigest() for u in doc.pop("units")}
    shared = [snapshot._files_key(region, ("coop.json",), root),
              snapshot._files_key(region, snapshot._TOOL_GLOBAL_INPUTS, root),
              snapshot._layout_digest(region, root), json.dumps(doc, sort_keys=True)]
    return {"shared": hashlib.sha1("\n".join(shared).encode()).hexdigest(), "units": units,
            "global": snapshot._global_key(region, root=root)}


def rekey(cache: dict, old: str, new: str, units: set[str]) -> dict:
    """The entries of *cache* measured under global key *old* for *units*, moved to *new*.
    The rest of each key (object, retail object, symbols) is kept, so it is still checked."""
    def move(entries: dict) -> dict:
        return {u: [new + e[0][len(old):], *e[1:]] for u, e in entries.items()
                if u in units and e and e[0] and e[0].startswith(old + ":")}

    out = move({u: e for u, e in cache.items() if u != "__data__"})
    out["__data__"] = move(cache.get("__data__", {}))
    return out


def seed_from(seed: dict, here: dict) -> dict | None:
    """The part of a saved cache that is valid under *here*, or None."""
    if seed["with"]["shared"] != here["shared"]:
        return None
    same = {u for u, d in here["units"].items() if seed["with"]["units"].get(u) == d}
    return rekey(seed["cache"], seed["with"]["global"], here["global"], same)


def load_seed() -> int:
    """Start from the last baseline of any worktree instead of measuring 1,200 units again."""
    if snapshot.FN_CACHE.exists() or not SEED.is_file():
        return 0
    cache = seed_from(json.loads(SEED.read_text()), measured_with())
    if cache is None:
        return 0
    snapshot._save_fn_cache(cache, snapshot.FN_CACHE)
    return len(cache) - 1


def save_seed() -> None:
    SEED.parent.mkdir(parents=True, exist_ok=True)
    tmp = SEED.with_name(f".{SEED.name}.{os.getpid()}")
    tmp.write_text(json.dumps({"with": measured_with(), "cache": snapshot._load_fn_cache()}))
    os.replace(tmp, SEED)


@contextlib.contextmanager
def machine_lock(path: Path, what: str):
    """Hold a lock shared by every worktree on this machine."""
    path.parent.mkdir(parents=True, exist_ok=True)
    with open(path, "a+") as fh:
        try:
            fcntl.flock(fh, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            print(f"waiting for another {what} ...", file=sys.stderr, flush=True)
            fcntl.flock(fh, fcntl.LOCK_EX)
        yield


def measure(jobs: int) -> dict:
    with machine_lock(FULL_BUILD_LOCK, "full build"):
        built, link = runner.locked_build(link=True, root=ROOT)
        # The jump-table gate reads which functions match from the report.
        subprocess.run([str(ROOT / "ninja"), "-k", "0", "build/us/report.json"], cwd=ROOT, capture_output=True, check=False)
    # Several measurements at once only slow each other down.
    with machine_lock(MEASURE_LOCK, "measurement"):
        snap = snapshot.take(jobs=jobs, build_ok=built.returncode == 0, root=ROOT)
    if link is not None:
        snap["link"] = link
    if built.returncode:
        snap["build_log"] = "\n".join(l for l in built.stdout.splitlines() if l.startswith("FAILED"))[:2000]
        print("\n".join(built.stdout.splitlines()[-25:]), file=sys.stderr)
    snap["root"] = str(ROOT)
    return snap


def run_gate(name: str) -> tuple[str, bool, str]:
    p = subprocess.run([sys.executable, str(ROOT / "tools/coop/run.py"), name], cwd=ROOT,
                       capture_output=True, text=True, check=False)
    return name, p.returncode == 0, (p.stdout + p.stderr).strip()


def cmd_baseline(a) -> int:
    dirty = edited_files()
    if dirty:
        print("precheck: take the baseline before editing. Edited files: " + ", ".join(dirty[:10]), file=sys.stderr)
        return 2
    print(f"{load_seed()} unit(s) reused from an earlier baseline", flush=True)
    snap = measure(a.jobs)
    if not snap["build_ok"]:
        print("precheck: the unedited tree does not build; no baseline saved", file=sys.stderr)
        return 2
    snap["head"] = git("rev-parse", "HEAD").strip()
    snap["gates"] = {n: ok for n, ok, _ in map(run_gate, GATES)}
    snapshot.save(snap, BASELINE)
    save_seed()
    failing = [n for n, ok in snap["gates"].items() if not ok]
    print(f"baseline: {len(snap['units'])} units at {snap['head'][:9]}"
          + (f"; already failing: {', '.join(failing)}" if failing else ""))
    return 0


def cmd_check(a) -> int:
    if not BASELINE.is_file():
        print("precheck: no baseline. Run 'precheck.py baseline' in an unedited worktree first.", file=sys.stderr)
        return 2
    base = snapshot.load(BASELINE)
    head = git("rev-parse", "HEAD").strip()
    if base.get("head") != head:
        print(f"precheck: the baseline is for {base.get('head', '?')[:9]}, but HEAD is {head[:9]}. "
              "Take a new one.", file=sys.stderr)
        return 2
    if ROOT.resolve() == main_tree().resolve():
        print("note: this is the main tree. Other sessions' edits are judged too.", file=sys.stderr)
    files = edited_files()
    print(f"{len(files)} edited file(s): {', '.join(files[:12])}{' ...' if len(files) > 12 else ''}", flush=True)
    after = measure(a.jobs)
    renames = dict(x.split("=", 1) for x in a.rename or [])
    v = cmp.compare(base, after, renames, [cmp.Allowance.parse(x) for x in a.allow or []],
                    stale_refs=cmp.find_stale_rename_refs(renames, ROOT) if renames else None)
    print(cmp.format_verdict(v).replace("LAND GATE", "PRECHECK", 1))
    ok = v.ok
    with ThreadPoolExecutor(max_workers=len(GATES)) as ex:
        for name, passed, log in ex.map(run_gate, GATES):
            known = not passed and not base.get("gates", {}).get(name, True)
            print(f"{'PASS' if passed else 'KNOWN' if known else 'FAIL'}  {name}")
            if not passed and not known:
                ok = False
                print("\n".join("    " + l for l in log.splitlines()[-15:]))
    print("PASS" if ok else "REJECT")
    return 0 if ok else 1


def main(argv: list[str] | None = None) -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", nargs="?", choices=("check", "baseline", "list"), default="check")
    ap.add_argument("--rename", nargs="*", metavar="OLD=NEW")
    ap.add_argument("--allow", action="append")
    ap.add_argument("-j", "--jobs", type=int, default=4, help="parallel unit measurements (default 4)")
    a = ap.parse_args(argv)
    return {"check": cmd_check, "baseline": cmd_baseline, "list": cmd_list}[a.command](a)


if __name__ == "__main__":
    raise SystemExit(main())
