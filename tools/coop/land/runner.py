"""Queue runner: apply plans in conflict-free groups, judge each group with the
whole-tree land gate, bisect failing groups down to single plans.

Queue line: ``TASK<TAB>RENAMES<TAB>FLAGS[<TAB>PRESTEP[<TAB>ALLOW]]``

* RENAMES  space-separated ``old=new`` (applied with rename_syms.py)
* FLAGS    ``;``-separated ``SYM@0xADDR|flags`` (rename_syms.py --flags)
* PRESTEP  path to a bash script declaring ``# TOUCHES: files...``
* ALLOW    ``;``-separated allowances ``unit hard:<category> +N -- reason``

The patch is ``<plans>/<TASK>.patch`` (-p0).  Nothing in a plan's .md is
trusted: only the measured snapshots decide.
"""
from __future__ import annotations

import fcntl
import os
import re
import shutil
import subprocess
import sys
import time
from dataclasses import dataclass, field
from pathlib import Path

from tools.coop.land import compare as cmp
from tools.coop.land import isolated, ledger, snapshot

ROOT = Path(__file__).resolve().parents[3]
PY = sys.executable
BUILD_LOCK = ROOT / "build" / "us" / ".hexdiff.lock"
APPLIER_LOCK = ledger.STATE / "applier.lock"
SYMF = ("config/us/symbols.txt", "config/eu/symbols.txt", "config/jp/symbols.txt", "tools/coop/targets.json")
ADDR_RE = re.compile(r"0x([0-9A-Fa-f]{8})|(?:lbl|fn|func)_(?:eu_|jp_)?([0-9A-Fa-f]{8})(?![0-9A-Fa-f])")
_LOG = None


def log(*a) -> None:
    line = " ".join(str(x) for x in a)
    print(line, flush=True)
    if _LOG:
        with open(_LOG, "a") as fh:
            fh.write(line + "\n")


@dataclass
class Plan:
    task: str
    renames: list[str] = field(default_factory=list)
    flags: list[str] = field(default_factory=list)
    prestep: str = ""
    allow: list[cmp.Allowance] = field(default_factory=list)
    patch: str = ""
    files: set[str] = field(default_factory=set)
    syms: set[str] = field(default_factory=set)

    def conflict_keys(self) -> set[str]:
        return {"F:" + f for f in self.files if f not in SYMF} | {"S:" + s for s in self.syms}

    def rename_map(self) -> dict[str, str]:
        return dict(r.split("=", 1) for r in self.renames if "=" in r)


def sym_keys(renames, flags, extra=()) -> set[str]:
    keys: set[str] = set()

    def add(tok: str) -> None:
        tok = tok.strip()
        if not tok:
            return
        keys.add(tok)
        for m in ADDR_RE.finditer(tok):
            keys.add("0x" + (m.group(1) or m.group(2)).upper())
    for r in renames:
        for side in r.split("=", 1):
            add(side)
    for fl in flags:
        sym = fl.split("|", 1)[0].strip()
        add(sym)
        if "@0x" in sym:
            add(sym.rsplit("@0x", 1)[0])
    for e in extra:
        add(e)
    # bare per-unit pool names (@stringBase0, @9587) only conflict via address
    return {k for k in keys if not (k.startswith("@") and "@0x" not in k)}


def parse_queue(text: str, plans_dir: str) -> list[Plan]:
    plans = []
    for ln, line in enumerate(text.splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.rstrip("\n").split("\t")
        if len(parts) < 3:
            raise SystemExit(f"queue line {ln}: need TASK<TAB>RENAMES<TAB>FLAGS[<TAB>PRESTEP[<TAB>ALLOW]]")
        parts += [""] * (5 - len(parts))
        task, ren, fl, pre, al = (p.strip() for p in parts[:5])
        rens = ren.split()
        for r in rens:
            old, sep, new = r.partition("=")
            if not sep or not old or not new:
                raise SystemExit(f"queue line {ln} ({task}): malformed RENAMES entry {r!r}")
        fls = [x for x in fl.split(";") if x.strip()]
        for x in fls:
            if "|" not in x:
                raise SystemExit(f"queue line {ln} ({task}): malformed FLAGS entry {x!r}")
        if pre.lower() in ("none", "-", "n/a"):
            pre = ""
        allows = [cmp.Allowance.parse(x) for x in al.split(";") if x.strip()]
        plans.append(Plan(task, rens, fls, pre, allows, patch=os.path.join(plans_dir, task + ".patch")))
    return plans


def prestep_decl(path: str) -> tuple[list[str], list[str]]:
    touches, syms = [], []
    for line in Path(path).read_text().splitlines():
        m = re.match(r"\s*#\s*TOUCHES:\s*(.*)", line)
        if m:
            touches += m.group(1).split()
        m = re.match(r"\s*#\s*SYMS:\s*(.*)", line)
        if m:
            syms += m.group(1).split()
    return touches, syms


def resolve(plan: Plan, patch_text: str | None = None) -> Plan:
    txt = patch_text if patch_text is not None else Path(plan.patch).read_text()
    lines = txt.splitlines()
    pfiles: list[str] = []
    for i, l in enumerate(lines):
        if l.startswith("+++") and len(l.split()) > 1:
            f = l.split()[1]
            if f == "/dev/null" and i > 0 and lines[i - 1].startswith("---") and len(lines[i - 1].split()) > 1:
                f = lines[i - 1].split()[1]
            if f != "/dev/null":
                pfiles.append(f)
    pre_files, extra = prestep_decl(plan.prestep) if plan.prestep else ([], [])
    plan.files = set(pfiles) | set(pre_files)
    plan.syms = sym_keys(plan.renames, plan.flags, extra)
    return plan


def group_plans(plans: list[Plan], n: int) -> list[list[Plan]]:
    groups: list[tuple[list[Plan], set[str]]] = []
    for p in plans:
        k = p.conflict_keys()
        for g in groups:
            if len(g[0]) < n and not (g[1] & k):
                g[0].append(p)
                g[1].update(k)
                break
        else:
            groups.append(([p], set(k)))
    return [g[0] for g in groups]


def bisect_apply(group, try_group, on_ok, on_fail_single) -> None:
    ok, reason = try_group(group)
    if ok:
        on_ok(group)
        return
    if len(group) == 1:
        on_fail_single(group[0], reason)
        return
    mid = len(group) // 2
    bisect_apply(group[:mid], try_group, on_ok, on_fail_single)
    bisect_apply(group[mid:], try_group, on_ok, on_fail_single)


def run(cmd, cwd: Path = ROOT, **k) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, **k)


def locked_build(link: bool = False, root: Path = ROOT) -> tuple[subprocess.CompletedProcess, dict | None]:
    """Full object build + progress (and optionally the final link) under the
    tree's build lock.  Returns (build result, link_gate result or None)."""
    lock_path = root / "build" / "us" / ".hexdiff.lock"
    lock_path.parent.mkdir(parents=True, exist_ok=True)
    with open(lock_path, "a+") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        try:
            ninja = str(root / "ninja")
            b = run([ninja, "-k", "0", "all_source", "progress"], cwd=root)
            res = None
            if link:
                from tools.coop import link_gate
                res, _log, _rc = link_gate.run_link("us", ninja=ninja, root=root)
            return b, res
        finally:
            fcntl.flock(lk, fcntl.LOCK_UN)


def measure(jobs: int, root: Path = ROOT) -> tuple[dict, dict[str, str]]:
    """Build, hash the gated tree, snapshot.  Hashes are taken before measuring
    so a concurrent edit is never recorded as having passed."""
    import time
    t0 = time.monotonic()
    b, link = locked_build(link=True, root=root)
    print(f"[time] build+link {time.monotonic() - t0:.0f}s", file=sys.stderr, flush=True)
    hashes = ledger.tree_hashes(root=root)
    snap = snapshot.take(jobs=jobs, build_ok=b.returncode == 0, root=root)
    if link is not None:
        snap["link"] = link
    snap["tree"] = ledger.tree_id(hashes)
    snap["tree_state"] = isolated.tree_state_id(root)
    snap["root"] = str(root.resolve())
    if b.returncode:
        snap["build_log"] = "\n".join(l for l in b.stdout.splitlines() if l.startswith("FAILED"))[:2000]
    return snap, hashes


class Repo:
    def __init__(
        self,
        jobs: int,
        cache: Path,
        *,
        work_root: Path = ROOT,
        main_root: Path = ROOT,
        isolated_mode: bool = False,
        ledger_path: Path = ledger.LEDGER,
        blobs_dir: Path | None = None,
        last_tree_path: Path | None = None,
        snapdir: Path | None = None,
        publish_cache: Path | None = None,
    ):
        self.jobs = jobs
        self.cache = cache
        self.work_root = work_root
        self.main_root = main_root
        self.isolated_mode = isolated_mode
        self.ledger_path = ledger_path
        self.blobs_dir = blobs_dir
        self.last_tree_path = last_tree_path
        self.publish_cache = publish_cache
        self.base: dict | None = None
        self._snap: dict[str, str | None] | None = None
        self.snapdir = snapdir if snapdir is not None else ledger.STATE / ("restore_isolated" if isolated_mode else "restore")

    def _cache_matches(self, snap: dict, tid: str, state_id: str, keys: list[str]) -> bool:
        if snap.get("tree") != tid or snap.get("ban_keys") != keys:
            return False
        if "tree_state" in snap and snap.get("tree_state") != state_id:
            return False
        if self.isolated_mode:
            # Isolated mode must never reuse a baseline measured in another tree
            # (e.g. main's last_snapshot.json) or with different non-gated files.
            if snap.get("root") != str(self.work_root.resolve()):
                return False
            if snap.get("tree_state") != state_id:
                return False
        return True

    def baseline(self) -> dict:
        tid = ledger.tree_id(ledger.tree_hashes(root=self.work_root))
        state_id = isolated.tree_state_id(self.work_root)
        keys = list(snapshot.bans.KEYS)
        if self.base is not None and self._cache_matches(self.base, tid, state_id, keys):
            return self.base
        if self.cache.is_file():
            c = snapshot.load(self.cache)
            # a baseline taken with another ban-counter set, tree, or non-gated
            # file state is stale and must be re-measured in work_root
            if self._cache_matches(c, tid, state_id, keys):
                self.base = c
                return c
        log("   measuring baseline (whole tree)")
        self.base, _ = measure(self.jobs, root=self.work_root)
        self.base.setdefault("tree_state", state_id)
        self.base.setdefault("root", str(self.work_root.resolve()))
        snapshot.save(self.base, self.cache)
        return self.base

    def save_files(self, files) -> dict[str, str | None]:
        if self.snapdir.exists():
            shutil.rmtree(self.snapdir)
        self.snapdir.mkdir(parents=True)
        snap: dict[str, str | None] = {}
        for i, f in enumerate(sorted(files)):
            src = self.work_root / f
            if src.exists():
                dst = self.snapdir / f"{i:04d}_{f.replace('/', '__')}"
                shutil.copyfile(src, dst)
                snap[f] = str(dst)
            else:
                snap[f] = None
        self._snap = snap
        return snap

    def restore(self, snap: dict[str, str | None]) -> None:
        for f, s in snap.items():
            p = self.work_root / f
            if s is None:
                if p.exists():
                    p.unlink()
            else:
                data = Path(s).read_bytes()
                if p.is_file() and p.read_bytes() == data:
                    continue
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(data)

    def try_group(self, group: list[Plan]):
        self._snap = None
        try:
            return self._try_group(group)
        except SystemExit:
            raise
        except BaseException as e:
            if self._snap is not None:
                self.restore(self._snap)
            raise SystemExit(f"ABORT: exception {e!r} in {[p.task for p in group]} (files restored)")

    def _try_group(self, group: list[Plan]):
        log(f"=== TRY group of {len(group)}: {' '.join(p.task for p in group)}")
        base = self.baseline()
        if not base.get("build_ok", True):
            raise SystemExit("ABORT: baseline tree does not build; fix the tree first")
        plan_files = {f for p in group for f in p.files}
        uses_symf = any(p.renames or p.flags for p in group)
        owned_check = plan_files | (set(SYMF) if uses_symf else set())
        owned = plan_files | set(SYMF)
        pre_hashes: dict[str, str | None] = {}
        if self.isolated_mode:
            pre_hashes = isolated.snapshot_hashes(owned, self.work_root)
            ledger_seen = ledger.load(self.ledger_path)
            pre_conf = isolated.find_main_conflicts(
                owned_check, self.main_root, ledger_seen, pre_hashes=pre_hashes
            )
            if pre_conf:
                return False, f"CONFLICT: {', '.join(pre_conf)}"
        else:
            foreign = [
                f for f in ledger.unledgered(ledger.tree_hashes(root=self.work_root), ledger=self.ledger_path)
                if f not in owned
            ]
            if foreign:
                # Someone else's in-flight edit: measuring now would judge (and
                # ledger) it as part of this group.  Drain/harvest first.
                raise SystemExit(
                    f"ABORT: dirty tree, {len(foreign)} unledgered file(s) outside this group: "
                    f"{foreign[:8]} (re-run with --isolated to gate in .scratch/landtree)"
                )
        snap = self.save_files(owned)
        for p in group:
            patch_path = str(Path(p.patch).resolve())
            r = run(["patch", "-p0", "--dry-run", "-i", patch_path], cwd=self.work_root)
            if r.returncode:
                log(f"   DRYRUN FAIL {p.task}", r.stdout.strip()[:300])
                self.restore(snap)
                return False, f"dry-run failed {p.task}"
        for p in group:
            patch_path = str(Path(p.patch).resolve())
            r = run(["patch", "-p0", "--no-backup-if-mismatch", "-i", patch_path], cwd=self.work_root)
            if r.returncode:
                self.restore(snap)
                return False, f"patch failed {p.task}"
            if p.prestep:
                pre_path = str(Path(p.prestep).resolve())
                r = run(["bash", pre_path], cwd=self.work_root)
                log(f"   prestep {p.task}: rc={r.returncode}", r.stderr.strip()[:200])
                if r.returncode:
                    self.restore(snap)
                    return False, f"prestep failed {p.task}"
            rename_script = self.main_root / "tools/coop/faithful/rename_syms.py"
            if not rename_script.is_file():
                rename_script = ROOT / "tools/coop/faithful/rename_syms.py"
            if p.renames:
                rr = run(
                    [PY, str(rename_script), *p.renames],
                    cwd=self.work_root,
                )
                msg = (rr.stdout.strip() or rr.stderr.strip()).replace("\n", " | ")[:200]
                log(f"   renames {p.task}:", msg)
                if rr.returncode:
                    self.restore(snap)
                    return False, f"renames failed {p.task}"
            for fl in p.flags:
                sym, flags = fl.split("|", 1)
                rf = run(
                    [PY, str(rename_script), "--flags", sym.strip(), flags.strip()],
                    cwd=self.work_root,
                )
                if rf.returncode:
                    self.restore(snap)
                    return False, f"flags failed {p.task}"
        renames: dict[str, str] = {}
        for p in group:
            renames.update(p.rename_map())
        if renames:
            stale = cmp.find_stale_rename_refs(renames, self.work_root)
            if stale:
                for old, files in sorted(stale.items()):
                    shown = ", ".join(files[:10]) + (f" (+{len(files) - 10} more)" if len(files) > 10 else "")
                    log(f"   STALE XREF RENAME {old} -> {renames[old]}: {shown}")
                self.restore(snap)
                return False, "; ".join(
                    f"stale-xref-rename:{old} ({', '.join(files[:5])})"
                    for old, files in sorted(stale.items())[:6]
                )
        touches_cfg = any(f == "configure.py" or f.startswith("config/") for p in group for f in p.files)
        cfg_cmd = isolated.configure_cmd(self.main_root, PY) if self.isolated_mode else [PY, "configure.py"]
        if touches_cfg:
            r = run(cfg_cmd, cwd=self.work_root)
            if r.returncode:
                self.restore(snap)
                run(cfg_cmd, cwd=self.work_root)
                return False, "configure.py failed"
        after, hashes = measure(self.jobs, root=self.work_root)
        verdict = cmp.compare(base, after, renames, [a for p in group for a in p.allow])
        log(cmp.format_verdict(verdict))
        if not verdict.ok:
            self.restore(snap)
            if touches_cfg:
                run(cfg_cmd, cwd=self.work_root)
            # hard violations keep their category ("hard:U:ban:x +1") so `wave gate-alarm` can count counters
            return False, "; ".join(f"{v.kind}:{v.unit}" + (f":{v.detail}" if v.kind == "hard" else "")
                                    for v in verdict.violations[:6])
        if self.isolated_mode:
            changed_symf = {
                f for f in SYMF if isolated.file_blob_sha(self.work_root / f) != pre_hashes.get(f)
            }
            copy_files = plan_files | changed_symf
            ledger_seen = ledger.load(self.ledger_path)
            conflicts = isolated.copy_back(
                copy_files, pre_hashes, self.work_root, self.main_root, ledger_seen, symf=SYMF,
                blobs_dir=self.blobs_dir,
            )
            if conflicts:
                self.restore(snap)
                if touches_cfg:
                    run(cfg_cmd, cwd=self.work_root)
                return False, f"CONFLICT: {', '.join(conflicts)}"
        n = ledger.record(
            hashes,
            task=",".join(p.task for p in group),
            # used allowances go in the reason, as `land check` writes them, so the
            # checkpoint report-compare can honour ledgered `lost:` allowances
            reason="; ".join(f"{x.unit} {x.kind}:{x.key} +{x.amount} -- {x.reason}" for x in verdict.used_allowances),
            ledger=self.ledger_path,
            root=self.work_root,
            blobs_dir=self.blobs_dir,
        )
        if self.last_tree_path is not None:
            ledger.save_last_tree(hashes, path=self.last_tree_path)
        elif self.ledger_path == ledger.LEDGER:
            ledger.save_last_tree(hashes)
        log(f"   ledger: +{n} file state(s)")
        after.setdefault("tree_state", isolated.tree_state_id(self.work_root))
        after.setdefault("root", str(self.work_root.resolve()))
        self.base = after
        snapshot.save(after, self.cache)
        if self.publish_cache is not None and self.publish_cache != self.cache:
            snapshot.save(after, self.publish_cache)
        return True, None


def main(argv=None) -> int:
    import argparse
    global _LOG
    ap = argparse.ArgumentParser(prog="land apply")
    ap.add_argument("queue")
    ap.add_argument("--plans", default="/tmp/xb/plans")
    ap.add_argument("--group", type=int, default=8)
    ap.add_argument("--jobs", type=int, default=None)
    ap.add_argument("--log")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument(
        "--isolated",
        action="store_true",
        help="gate plans in an isolated mirror (.scratch/landtree) while agents edit the main tree",
    )
    ap.add_argument(
        "--landtree",
        default=str(isolated.DEFAULT_LANDTREE),
        help="isolated mirror path (used with --isolated)",
    )
    a = ap.parse_args(argv)
    _LOG = a.log
    plans = parse_queue(Path(a.queue).read_text(), a.plans)
    missing = [p.task for p in plans if not os.path.exists(p.patch)]
    if missing:
        raise SystemExit(f"missing patches: {missing}")
    for p in plans:
        resolve(p)

    if not a.isolated:
        groups = group_plans(plans, a.group)
        for i, g in enumerate(groups):
            log(f"GROUP {i} ({len(g)}): " + " ".join(p.task for p in g))
        if a.dry_run:
            for p in plans:
                r = run(["patch", "-p0", "--dry-run", "-i", p.patch])
                log(f"   dry-run {p.task}: {'ok' if r.returncode == 0 else 'FAIL'}")
            log(f"DRY RUN: {len(plans)} plans in {len(groups)} groups")
            return 0
        APPLIER_LOCK.parent.mkdir(parents=True, exist_ok=True)
        with open(APPLIER_LOCK, "a+") as lk:
            fcntl.flock(lk, fcntl.LOCK_EX)
            try:
                repo = Repo(a.jobs, ledger.STATE / "last_snapshot.json")
                ok: list[str] = []
                rev: list[str] = []
                for g in groups:
                    bisect_apply(g, repo.try_group,
                                 lambda gg: [ok.append(p.task) or log(f"APPLIED OK {p.task}") for p in gg],
                                 lambda p, r: (rev.append(p.task), log(f"REVERTED {p.task}: {r}")))
                log(f"BATCH DONE ok={len(ok)} reverted={len(rev)} {time.strftime('%H:%M')}")
                return 0
            finally:
                fcntl.flock(lk, fcntl.LOCK_UN)

    # Isolated mode: hold APPLIER_LOCK around landtree sync and gating.
    APPLIER_LOCK.parent.mkdir(parents=True, exist_ok=True)
    with open(APPLIER_LOCK, "a+") as lk:
        fcntl.flock(lk, fcntl.LOCK_EX)
        try:
            land_root = Path(a.landtree).resolve()
            sync_rep = isolated.sync_landtree(ROOT, land_root)
            log(
                f"ISOLATED sync {land_root}: written={len(sync_rep.written)} removed={len(sync_rep.removed)} "
                f"dirty_synced={len(sync_rep.dirty_synced)} dirty_skipped_new={len(sync_rep.dirty_skipped_new)}"
            )
            ledger_seen = ledger.load(ledger.LEDGER)
            ok = []
            rev = []
            conf: list[str] = []
            runnable: list[Plan] = []
            for p in plans:
                p_owned = set(p.files) | (set(SYMF) if (p.renames or p.flags) else set())
                land_hashes = isolated.snapshot_hashes(p_owned, land_root)
                cfiles = isolated.find_main_conflicts(p_owned, ROOT, ledger_seen, pre_hashes=land_hashes)
                if cfiles:
                    conf.append(p.task)
                    log(f"CONFLICT {p.task}: {', '.join(cfiles)}")
                else:
                    runnable.append(p)
            groups = group_plans(runnable, a.group)
            for i, g in enumerate(groups):
                log(f"GROUP {i} ({len(g)}): " + " ".join(p.task for p in g))
            if a.dry_run:
                for p in runnable:
                    r = run(["patch", "-p0", "--dry-run", "-i", str(Path(p.patch).resolve())], cwd=land_root)
                    log(f"   dry-run {p.task}: {'ok' if r.returncode == 0 else 'FAIL'}")
                log(f"DRY RUN (isolated): {len(runnable)} runnable, {len(conf)} conflicts in {len(groups)} groups")
                return 0
            if sync_rep.needs_configure:
                log(f"ISOLATED running configure.py in {land_root}")
                rc = run(isolated.configure_cmd(ROOT, PY), cwd=land_root)
                if rc.returncode:
                    raise SystemExit(f"ABORT: configure.py failed in {land_root}: {(rc.stderr or rc.stdout)[-500:]}")
                if not (land_root / "objdiff.json").is_file():
                    log(f"ISOLATED bootstrapping split + objdiff.json in {land_root}")
                    rb = run([str(land_root / "ninja"), "objdiff.json"], cwd=land_root)
                    if rb.returncode:
                        raise SystemExit(
                            f"ABORT: ninja objdiff.json failed in {land_root}: {(rb.stderr or rb.stdout)[-500:]}"
                        )
            repo = Repo(
                a.jobs,
                isolated.baseline_cache_path(land_root),
                work_root=land_root,
                main_root=ROOT,
                isolated_mode=True,
                ledger_path=ledger.LEDGER,
                blobs_dir=ledger.BLOBS,
                last_tree_path=ledger.LAST_TREE,
                publish_cache=ledger.STATE / "last_snapshot.json",
            )

            def _on_fail(p: Plan, reason: str | None) -> None:
                if reason and reason.startswith("CONFLICT:"):
                    conf.append(p.task)
                    log(f"CONFLICT {p.task}: {reason.removeprefix('CONFLICT:').strip()}")
                else:
                    rev.append(p.task)
                    log(f"REVERTED {p.task}: {reason}")

            for g in groups:
                bisect_apply(
                    g,
                    repo.try_group,
                    lambda gg: [ok.append(p.task) or log(f"APPLIED OK {p.task}") for p in gg],
                    _on_fail,
                )
            log(f"BATCH DONE ok={len(ok)} reverted={len(rev)} conflicts={len(conf)} {time.strftime('%H:%M')}")
            return 0
        finally:
            fcntl.flock(lk, fcntl.LOCK_UN)
