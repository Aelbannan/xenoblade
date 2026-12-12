"""Mechanical wave steps for a cheap orchestrator (see .agents/skills/xb-orchestrator).

Each command either succeeds or exits non-zero with one ``ERROR:`` line per problem, so the
orchestrator only has to follow exit codes:

    wave launch W [--ds-max 2] [--dry-run]   # start workers; idempotent; hy4 all at once, ds throttled
    wave manage W [--timeout S]              # wait loop: backfill ds, answer permissions, time out stuck tasks
    wave check-plan W                        # validate the planner's targets.tsv / hints / plan.md
    wave check-review W                      # validate the reviewer's review.tsv
    wave decide W                            # record decisions, move held patches, write W.multi, prep Wr

Exit codes: 0 ok; 1 validation errors; 3 ``manage`` timed out with tasks still pending.
"""
from __future__ import annotations

import hashlib
import json
import os
import re
import shutil
import signal
import subprocess
import tempfile
import time
from pathlib import Path

from tools.coop.land import compare as cmp
from tools.coop.land import shapes, wave

PASEO = "/Applications/Paseo.app/Contents/Resources/bin/paseo"
OMP = shutil.which("omp") or "/Users/ahmed/.local/bin/omp"
WORKSPACE = "wks_5ac8e57131b986e1"
ORCH = Path("/tmp/xb/orch")
TASK_TIMEOUT = 2 * 3600
DECISIONS = ("land", "hold", "drop", "retry-ds")
COMMANDS = ("launch", "manage", "check-plan", "check-review", "decide", "shapes", "check-counter", "gate-alarm")
COLS = ("task", "model", "unit", "symbol", "pct", "structural", "size", "src")


def _wd(w: str) -> Path:
    return wave.WAVES / w


def _paseo(*args: str) -> subprocess.CompletedProcess:
    return subprocess.run([PASEO, *args], capture_output=True, text=True)


def _pid_alive(pid: int) -> bool:
    try:
        wpid, _ = os.waitpid(pid, os.WNOHANG)
        if wpid == pid:
            return False
    except ChildProcessError:
        pass
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False


def _stop_pid(pid: int) -> None:
    try:
        os.killpg(pid, signal.SIGTERM)
    except OSError:
        try:
            os.kill(pid, signal.SIGTERM)
        except OSError:
            pass


def _spawn_omp(model_id: str, prompt_text: str, log_path: Path) -> int:
    log_path.parent.mkdir(parents=True, exist_ok=True)
    with log_path.open("wb") as lf:
        proc = subprocess.Popen(
            [OMP, "-p", "--model", model_id, "--thinking", "high", "--no-title",
             "--cwd", str(wave.ROOT), prompt_text],
            stdout=lf,
            stderr=subprocess.STDOUT,
            stdin=subprocess.DEVNULL,
            start_new_session=True,
        )
    return proc.pid


def _has_result(w: str, task: str) -> bool:
    return (_wd(w) / f"{task}.result").is_file()


# --------------------------------------------------------------------------- launch
def _agents_file(w: str) -> Path:
    return _wd(w) / "agents.json"


def _agents(w: str) -> dict[str, dict]:
    f = _agents_file(w)
    return json.loads(f.read_text()) if f.is_file() else {}


def launch(w: str, ds_max: int = 2, dry_run: bool = False, runner=_paseo, harness: str = "auto") -> list[str]:
    """Start every uncapped (muse/hy4) task not yet launched and up to ``ds_max`` concurrent ds tasks."""
    agents = _agents(w)
    started = []
    ds_running = sum(1 for t, a in agents.items() if a["model"] == "ds" and not _has_result(w, t))
    for t in wave._targets(w):
        task = t["task"]
        if task in agents or _has_result(w, task):
            continue
        if t["model"] == "ds":
            if ds_running >= ds_max:
                continue
            ds_running += 1
        prompt = _wd(w) / f"{task}.prompt"
        if not prompt.is_file():
            raise SystemExit(f"ERROR: {prompt} missing (run `wave prep {w}` first)")
        title = f"{task} {t['symbol']}"[:60]
        model_id = wave.MODELS.get(t["model"], t["model"])
        use_harness = harness
        if use_harness == "auto":
            use_harness = "omp" if (runner is _paseo and t["model"] == "muse") else "paseo"
        if dry_run:
            started.append(f"{task}\t{model_id}\t({use_harness} dry run)")
            continue
        if use_harness == "omp":
            log_path = _wd(w) / f"{task}.omp.log"
            pid = _spawn_omp(model_id, prompt.read_text(), log_path)
            aid = f"pid:{pid}"
            agents[task] = {
                "id": aid,
                "pid": pid,
                "harness": "omp",
                "model": t["model"],
                "started": time.time(),
                "log": str(log_path),
            }
            _agents_file(w).write_text(json.dumps(agents, indent=1))
            started.append(f"{task}\t{model_id}\t{aid}")
            continue
        r = runner("run", "--no-wait", "-q", "--provider", "pi", "--model", model_id, "--thinking", "high",
                   "--workspace", WORKSPACE, "--title", title, "--label", f"wave={w}", prompt.read_text())
        aid = (r.stdout.strip().splitlines() or [""])[-1].strip()
        if r.returncode != 0 or not aid:
            raise SystemExit(f"ERROR: launch {task} failed: {(r.stderr or r.stdout).strip()[:200]}")
        agents[task] = {"id": aid, "harness": "paseo", "model": t["model"], "started": time.time()}
        _agents_file(w).write_text(json.dumps(agents, indent=1))
        started.append(f"{task}\t{model_id}\t{aid}")
    return started


# --------------------------------------------------------------------------- permissions
_ALLOWED_ROOTS = (str(wave.ROOT), "/tmp/xb")
_DENY = [
    (re.compile(r"(^|[\s;&|(])git(\s|$)"), "git"),
    (re.compile(r"\brm\s+-[a-zA-Z]*r[a-zA-Z]*f|\brm\s+-[a-zA-Z]*f[a-zA-Z]*r"), "rm -rf"),
    (re.compile(r"tools\.coop\.land\s+(check|apply|adopt)\b|XB_LAND_OWNER"), "land gate (orchestrator only)"),
    (re.compile(r"faithful\b.*--init"), "faithful --init"),
    (re.compile(r"\.hexdiff\.lock"), "hexdiff lock"),
    (re.compile(r"\.ctx\.c\b"), ".ctx.c"),
]
_PATH = re.compile(r"(?<![\w.])(?:~|/)[^\s'\"`;|&<>()]*")


def _strings(o) -> list[str]:
    if isinstance(o, str):
        return [o]
    if isinstance(o, dict):
        return [s for v in o.values() for s in _strings(v)]
    if isinstance(o, list):
        return [s for v in o for s in _strings(v)]
    return []


def classify_permission(req: dict) -> tuple[str, str]:
    """('allow'|'deny', reason) for one pending permission request (format-agnostic)."""
    body = req.get("request", req)
    text = "\n".join(_strings({k: v for k, v in body.items() if k not in ("agentId", "agent", "id")}))
    if not text.strip():
        return "deny", "unreadable request"
    for pat, why in _DENY:
        if pat.search(text):
            return "deny", why
    for p in _PATH.findall(text):
        if p in ("/", "~") or p.startswith("~") or ".." in p.split("/"):
            return "deny", f"path {p}"
        if p.startswith("/dev/null"):
            continue
        if not any(p == r or p.startswith(r + "/") for r in _ALLOWED_ROOTS):
            return "deny", f"outside repo: {p}"
    return "allow", "in repo"


def _req_ids(req: dict) -> tuple[str | None, str | None]:
    agent = req.get("agentId") or req.get("agent_id") or req.get("agent")
    if isinstance(agent, dict):
        agent = agent.get("id")
    rid = req.get("requestId") or req.get("request_id") or req.get("id")
    if isinstance(req.get("request"), dict):
        rid = req["request"].get("id") or rid
    return agent, rid


def handle_permissions(w: str, runner=_paseo) -> list[str]:
    r = runner("permit", "ls", "--json")
    try:
        pending = json.loads(r.stdout or "[]")
    except json.JSONDecodeError:
        return [f"WARN permit ls unreadable: {r.stdout[:120]!r}"]
    mine = {a["id"] for a in _agents(w).values()}
    log = []
    for req in pending if isinstance(pending, list) else []:
        agent, rid = _req_ids(req)
        if not agent or not rid:
            log.append(f"WARN unparseable permission request: {json.dumps(req)[:160]}")
            continue
        if not any(agent == m or m.startswith(agent) or agent.startswith(m) for m in mine):
            continue  # another wave's / the user's agent: not ours to answer
        verdict, why = classify_permission(req)
        runner("permit", verdict, agent, rid)
        log.append(f"{verdict} {agent[:8]} {rid}: {why}")
    if log:
        with (_wd(w) / "permissions.log").open("a") as f:
            f.write("".join(f"{time.strftime('%FT%T')} {l}\n" for l in log))
    return log


# --------------------------------------------------------------------------- manage
def manage(w: str, timeout: int = 1200, poll: int = 30, ds_max: int = 2, runner=_paseo, harness: str = "auto") -> int:
    end = time.time() + timeout
    tasks = [t["task"] for t in wave._targets(w)]
    while True:
        for line in launch(w, ds_max, runner=runner, harness=harness):
            print("launched", line)
        agents = _agents(w)
        has_paseo = any(a.get("harness", "paseo") == "paseo" and not _has_result(w, t) for t, a in agents.items())
        if has_paseo:
            for line in handle_permissions(w, runner):
                print("permission", line)
        for task, a in agents.items():
            if _has_result(w, task):
                continue
            if a.get("harness") == "omp" and "pid" in a and not _pid_alive(int(a["pid"])):
                log_p = a.get("log", "")
                (_wd(w) / f"{task}.result").write_text(
                    f"BLOCKED {task}: omp worker exited without writing .result (see {log_p})\n"
                )
                print("exited", task)
                continue
            if time.time() - a["started"] > TASK_TIMEOUT:
                if a.get("harness") == "omp" and "pid" in a:
                    _stop_pid(int(a["pid"]))
                else:
                    runner("stop", a["id"])
                (_wd(w) / f"{task}.result").write_text(f"BLOCKED {task}: timeout (stopped after 2h)\n")
                print("timeout", task)
        pending = [t for t in tasks if not _has_result(w, t)]
        if not pending:
            print(f"ALL DONE {len(tasks)} tasks")
            return 0
        if time.time() >= end:
            print(f"PENDING {len(pending)}: {' '.join(pending)}")
            return 3
        time.sleep(poll)


# --------------------------------------------------------------------------- checks
def _rows(path: Path, ncols: int) -> list[list[str]]:
    return [l.split("\t") for l in path.read_text().splitlines() if l.strip()] if path.is_file() else []


def check_plan(w: str, max_ds: int = 6) -> list[str]:
    d = _wd(w)
    errs = []
    sel = {r[0]: r for r in _rows(d / "targets.sel.tsv", 8)}
    rows = _rows(d / "targets.tsv", 8)
    if not sel:
        errs.append("targets.sel.tsv missing (run `wave select` again)")
    plan_meta_p = d / wave.PLAN_META
    is_cleanup = False
    if plan_meta_p.is_file():
        try:
            is_cleanup = json.loads(plan_meta_p.read_text()).get("plan_kind") == "cleanup"
        except (OSError, json.JSONDecodeError):
            pass
    min_rows = 1 if (plan_meta_p.is_file() and (is_cleanup or 0 < len(sel) < 10)) else 10
    max_rows = 100 if is_cleanup else 24
    if not min_rows <= len(rows) <= max_rows:
        errs.append(f"targets.tsv has {len(rows)} rows (want {min_rows}-{max_rows})")
    seen = set()
    for r in rows:
        if len(r) != 8:
            errs.append(f"row {r[:1]}: {len(r)} columns (want 8)")
            continue
        task = r[0]
        if task in seen:
            errs.append(f"{task}: duplicate row")
        seen.add(task)
        if task not in sel:
            errs.append(f"{task}: not in the selection")
        elif [r[i] for i in (2, 3, 7)] != [sel[task][i] for i in (2, 3, 7)]:
            errs.append(f"{task}: unit/symbol/src changed from the selection")
        if r[1] not in wave.MODELS:
            errs.append(f"{task}: model {r[1]!r} (want one of {sorted(wave.MODELS)})")
    if sum(1 for r in rows if len(r) == 8 and r[1] == "ds") > max_ds:
        errs.append(f"more than {max_ds} ds rows")
    for h in (d / "hints").glob("*.md") if (d / "hints").is_dir() else []:
        if h.stem not in seen:
            errs.append(f"hint {h.name} has no target row")
        elif len(h.read_text().strip().splitlines()) > 6:
            errs.append(f"hint {h.name} longer than 6 lines")
    if not (d / "plan.md").is_file():
        errs.append("plan.md missing")
    return errs


def _patch_files(patch_text: str) -> list[str]:
    files: list[str] = []
    lines = patch_text.splitlines()
    for i, line in enumerate(lines):
        if line.startswith("+++") and len(line.split()) > 1:
            f = line.split()[1]
            if f == "/dev/null" and i > 0 and lines[i - 1].startswith("---") and len(lines[i - 1].split()) > 1:
                f = lines[i - 1].split()[1]
            if f != "/dev/null" and f not in files:
                files.append(f)
    return files


def _simulate_land_overrides(
    d: Path,
    land_tasks: list[str],
    all_renames: dict[str, str],
) -> dict[str, str | None]:
    """Build in-memory post-patch / post-rename file overrides for ``check_review``."""
    overrides: dict[str, str | None] = {}
    with tempfile.TemporaryDirectory() as td:
        tmp_root = Path(td)
        for task in land_tasks:
            patch_p = wave.PLANS / f"{task}.patch"
            if not patch_p.is_file():
                continue
            patch_text = patch_p.read_text(encoding="utf-8", errors="replace")
            touched = _patch_files(patch_text)
            if "@@ " in patch_text and touched:
                for rel in touched:
                    dst = tmp_root / rel
                    dst.parent.mkdir(parents=True, exist_ok=True)
                    if rel in overrides:
                        if overrides[rel] is not None:
                            dst.write_text(overrides[rel], encoding="utf-8")
                    elif (wave.ROOT / rel).is_file():
                        shutil.copyfile(wave.ROOT / rel, dst)
                res = subprocess.run(
                    ["patch", "-p0", "--no-backup-if-mismatch", "-i", str(patch_p.resolve())],
                    cwd=tmp_root,
                    capture_output=True,
                    text=True,
                )
                if res.returncode == 0:
                    for rel in touched:
                        dst = tmp_root / rel
                        overrides[rel] = dst.read_text(encoding="utf-8", errors="replace") if dst.is_file() else None
                    continue
            # Fallback when the patch has no hunks (or dry-apply failed): use archived final/ if present.
            final_dir = d / task / "final"
            if final_dir.is_dir():
                for f in sorted(final_dir.rglob("*")):
                    if f.is_file():
                        rel = f.relative_to(final_dir).as_posix()
                        overrides[rel] = f.read_text(encoding="utf-8", errors="replace")
    if all_renames:
        for reg in ("us", "eu", "jp"):
            rel = f"config/{reg}/symbols.txt"
            sp = wave.ROOT / rel
            if not sp.is_file():
                continue
            txt = overrides.get(rel)
            if txt is None:
                txt = sp.read_text(encoding="utf-8", errors="replace")
            for old, new in all_renames.items():
                if old == new:
                    continue
                pat = re.compile(r"^" + re.escape(old) + r" = ", re.M)
                if pat.search(txt):
                    txt = pat.sub(lambda _m, _nw=new: _nw + " = ", txt, count=1)
            overrides[rel] = txt
    return overrides


def check_review(w: str) -> list[str]:
    d = _wd(w)
    errs = []
    tasks = [t["task"] for t in wave._targets(w)]
    rows = _rows(d / "review.tsv", 3)
    got: dict[str, list[str]] = {}
    land_tasks: list[str] = []
    land_renames: dict[str, dict[str, str]] = {}
    for r in rows:
        if len(r) < 3 or not r[2].strip():
            errs.append(f"row {r[:1]}: want TASK<TAB>DECISION<TAB>REASON")
            continue
        if r[0] in got:
            errs.append(f"{r[0]}: duplicate row")
        got[r[0]] = r
        if r[0] not in tasks:
            errs.append(f"{r[0]}: not a task of {w}")
        allowed = DECISIONS[:3] if w.endswith("r") else DECISIONS
        if r[1] not in allowed:
            errs.append(f"{r[0]}: decision {r[1]!r} (want one of {allowed})")
        if r[1] == "land":
            land_tasks.append(r[0])
        if r[1] == "land" and not (wave.PLANS / f"{r[0]}.patch").is_file():
            errs.append(f"{r[0]}: land but no {wave.PLANS}/{r[0]}.patch")
        if r[1] == "land" and (wave.PLANS / f"{r[0]}.renames").is_file():
            try:
                ren_items = wave.read_renames(wave.PLANS / f"{r[0]}.renames")
            except ValueError as exc:
                errs.append(f"{r[0]}: invalid {wave.PLANS}/{r[0]}.renames: {exc}")
            else:
                if ren_items:
                    land_renames[r[0]] = dict(item.split("=", 1) for item in ren_items)
        if r[1] == "hold":
            slug = shapes.tag(r[2])
            if not slug:
                errs.append(f"{r[0]}: hold reason must start with [shape:<slug>]")
            elif slug not in shapes.registry() and not (d / "shapes" / f"{slug}.md").is_file():
                errs.append(f"{r[0]}: new shape {slug!r} needs shapes/{slug}.md (line 1 description, then example)")
        if r[1] == "retry-ds" and not (d / "hints" / f"{r[0]}.md").is_file():
            errs.append(f"{r[0]}: retry-ds without hints/{r[0]}.md")
    if land_renames:
        all_renames: dict[str, str] = {}
        for rmap in land_renames.values():
            all_renames.update(rmap)
        overrides = _simulate_land_overrides(d, land_tasks, all_renames)
        for task, rmap in land_renames.items():
            stale = cmp.find_stale_rename_refs(rmap, wave.ROOT, overrides=overrides)
            for old, files in sorted(stale.items()):
                shown = ", ".join(files[:10]) + (f" (+{len(files) - 10} more)" if len(files) > 10 else "")
                errs.append(f"{task}: stale-xref-rename {old} -> {rmap[old]} still referenced in {shown}")
    errs += [f"{t}: no review row" for t in tasks if t not in got]
    return errs


# --------------------------------------------------------------------------- decide
def decide(w: str) -> dict:
    errs = check_review(w)
    if errs:
        raise SystemExit("\n".join(f"ERROR: {e}" for e in errs))
    d = _wd(w)
    rows = _rows(d / "review.tsv", 3)
    targets = {t["task"]: t for t in wave._targets(w)}
    lands, retries, counts = [], [], {k: 0 for k in DECISIONS}
    reg = shapes.registry()
    for f in sorted((d / "shapes").glob("*.md")) if (d / "shapes").is_dir() else []:
        if f.stem not in reg:
            reg[f.stem] = {**shapes.read_new_shape(f), "added": w}
    shapes.save_registry(reg)
    shas_f = d / "patch_shas.json"
    shas = json.loads(shas_f.read_text()) if shas_f.is_file() else {}
    edited = []
    for task, dec, reason, *_ in rows:
        cur = next((p for p in (wave.PLANS / f"{task}.patch", wave.PLANS / "held" / f"{task}.patch") if p.is_file()), None)
        if cur and task in shas and hashlib.sha1(cur.read_bytes()).hexdigest() != shas[task]:
            edited.append(task)
            reason += " (patch edited by reviewer)"
        counts[dec] += 1
        if dec in ("land", "hold"):
            shapes.archive("landed" if dec == "land" else "held", w, task, d / task)
        wave.record(w, task, "hold" if dec == "retry-ds" else dec, reason)
        if dec == "land":
            lands.append(task)
        else:
            for ext in (".patch", ".renames"):
                p = wave.PLANS / f"{task}{ext}"
                if p.is_file():
                    (wave.PLANS / "held").mkdir(parents=True, exist_ok=True)
                    shutil.move(str(p), str(wave.PLANS / "held" / p.name))
            if dec == "retry-ds":
                retries.append(task)
    ORCH.mkdir(parents=True, exist_ok=True)
    multi = ORCH / f"{w}.multi"
    if lands:
        wave.queue(w, lands, str(multi))
    else:
        multi.write_text("")
    out = {"counts": counts, "multi": str(multi), "lands": lands, "retry_wave": None, "edited": edited,
           "symbols": {t: targets[t]["symbol"] for t in targets}}
    if retries:
        rw = f"{w}r"
        rd = _wd(rw)
        (rd / "hints").mkdir(parents=True, exist_ok=True)
        body = "".join("\t".join(["ds" if c == "model" else str(targets[t][c]) for c in COLS]) + "\n"
                       for t in retries)
        (rd / "targets.tsv").write_text(body)
        (rd / "targets.sel.tsv").write_text(body)
        for t in retries:
            shutil.copyfile(d / "hints" / f"{t}.md", rd / "hints" / f"{t}.md")
        if (d / wave.PLAN_META).is_file():
            shutil.copyfile(d / wave.PLAN_META, rd / wave.PLAN_META)
        out["retry_wave"] = rw
    return out


# --------------------------------------------------------------------------- gate alarm
FOLLOWUPS = wave.ROOT / "docs" / "orchestrator_followups.md"
_REVERT = re.compile(r"^REVERTED (\S+): (.*)$")
_BAN = re.compile(r"\bban:(\w+) \+\d+")


def gate_alarm(log_path: Path, max_rejects: int = 2) -> dict[str, list[str]]:
    """{ban key: [tasks]} for counters that rejected more than ``max_rejects`` reviewer-approved plans.

    Every plan in an apply queue was already approved by the wave reviewer, so a counter rejecting
    many of them is either too broad (a curated counter's false positives) or a sign of lax review.
    """
    per: dict[str, list[str]] = {}
    for line in log_path.read_text(errors="replace").splitlines() if log_path.is_file() else []:
        m = _REVERT.match(line.strip())
        if not m:
            continue
        for key in sorted(set(_BAN.findall(m.group(2)))):
            per.setdefault(key, []).append(m.group(1))
    return {k: v for k, v in per.items() if len(v) > max_rejects}


def record_alarm(w: str, alarms: dict[str, list[str]], followups: Path | None = None) -> None:
    f = followups or FOLLOWUPS
    text = f.read_text() if f.is_file() else ""
    if "## Gate alarms" not in text:
        text = text.rstrip("\n") + "\n\n## Gate alarms (counter rejected > 2 reviewer-approved plans in one wave)\n"
    text += "".join(f"- {w}: ban:{k} rejected {len(t)} plans ({', '.join(t)}): counter too broad, "
                    "or review too lax? Check the reverted patches before the next promotion.\n"
                    for k, t in sorted(alarms.items()))
    f.write_text(text)


# --------------------------------------------------------------------------- CLI
def add_parsers(sub) -> None:
    s = sub.add_parser("launch"); s.add_argument("wave"); s.add_argument("--ds-max", type=int, default=2)
    s.add_argument("--harness", choices=("auto", "omp", "paseo"), default="auto")
    s.add_argument("--dry-run", action="store_true")
    s = sub.add_parser("manage"); s.add_argument("wave"); s.add_argument("--timeout", type=int, default=1200)
    s.add_argument("--ds-max", type=int, default=2)
    s.add_argument("--harness", choices=("auto", "omp", "paseo"), default="auto")
    s = sub.add_parser("check-plan"); s.add_argument("wave")
    s = sub.add_parser("check-review"); s.add_argument("wave")
    s = sub.add_parser("decide"); s.add_argument("wave")
    s = sub.add_parser("shapes"); s.add_argument("--promote", action="store_true"); s.add_argument("--show")
    s = sub.add_parser("check-counter"); s.add_argument("slug", nargs="+")
    s = sub.add_parser("gate-alarm"); s.add_argument("wave"); s.add_argument("--log", required=True)
    s.add_argument("--max", type=int, default=2)


def run(a) -> int:
    w = getattr(a, "wave", None)
    if w and a.cmd != "check-plan" and not ((_wd(w) / "targets.tsv").is_file() or (_wd(w) / "targets.sel.tsv").is_file()):
        print(f"ERROR: {_wd(w) / 'targets.tsv'} missing (wrong wave name, or `wave select` not run)")
        return 1
    if a.cmd == "launch":
        for line in launch(a.wave, a.ds_max, a.dry_run, harness=a.harness):
            print(line)
        return 0
    if a.cmd == "manage":
        return manage(a.wave, a.timeout, ds_max=a.ds_max, harness=a.harness)
    if a.cmd in ("check-plan", "check-review"):
        errs = (check_plan if a.cmd == "check-plan" else check_review)(a.wave)
        for e in errs:
            print("ERROR:", e)
        print(f"{a.cmd} {a.wave}: " + ("OK" if not errs else f"{len(errs)} error(s)"))
        return 1 if errs else 0
    if a.cmd == "decide":
        r = decide(a.wave)
        c = r["counts"]
        print(f"decide {a.wave}: land {c['land']} hold {c['hold']} drop {c['drop']} retry-ds {c['retry-ds']}")
        print(f"queue: {r['multi']} ({len(r['lands'])} plans)")
        for t in r["lands"]:
            print(f"land\t{t}\t{r['symbols'][t]}" + ("\t(patch edited by reviewer)" if t in r["edited"] else ""))
        for t in r["edited"]:
            if t not in r["lands"]:
                print(f"edited\t{t}\t{r['symbols'][t]}\t(patch edited by reviewer, not landing)")
        if r["retry_wave"]:
            print(f"retry wave: {r['retry_wave']} (run prep / launch / manage / collect on it)")
        return 0
    if a.cmd == "shapes":
        reg, tal = shapes.registry(), shapes.tally()
        if a.show:
            e = reg.get(a.show, {})
            print(f"{a.show}: {e.get('desc', '(not in registry)')}\ncounter: {e.get('counter')}\nexample:\n{e.get('example', '')}")
            for kind in ("held", "landed"):
                tasks = tal.get(a.show, {}).get("tasks", []) if kind == "held" else None
                for p in shapes.examples(kind, tasks):
                    print(f"{kind}\t{p}")
            return 0
        for slug, t in sorted(tal.items(), key=lambda kv: -kv[1]["count"]):
            st = shapes.status(slug, t, reg)
            if a.promote and st != "promote":
                continue
            print(f"{'PROMOTE' if st == 'promote' else st}\t{slug}\t{t['count']} holds\t{len(t['waves'])} waves"
                  f"\t{(reg.get(slug) or {}).get('desc', '?')}")
        return 0
    if a.cmd == "check-counter":
        errs = [e for s in a.slug for e in shapes.check_counter(s)]
        for e in errs:
            print("ERROR:", e)
        print("check-counter: " + ("OK" if not errs else f"{len(errs)} error(s)"))
        return 1 if errs else 0
    if a.cmd == "gate-alarm":
        alarms = gate_alarm(Path(a.log), a.max)
        for k, t in sorted(alarms.items()):
            print(f"ALARM ban:{k} rejected {len(t)} reviewer-approved plans: {' '.join(t)}")
        if alarms:
            record_alarm(a.wave, alarms)
            print(f"recorded in {FOLLOWUPS.relative_to(wave.ROOT)}")
        else:
            print("gate-alarm: OK")
        return 0
    return 2
